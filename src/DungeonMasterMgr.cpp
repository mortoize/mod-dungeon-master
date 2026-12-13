/*
 * mod-dungeon-master — DungeonMasterMgr.cpp
 * Central session manager: creature pools, spawning, scaling, rewards, update loop.
 */

#include "DungeonMasterMgr.h"
#include "DMAccess.h"
#include "CellImpl.h"
#include "Chat.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "DBCStores.h"
#include "DMBossSpawnQuery.h"
#include "DMConfig.h"
#include "DMEncounterAI.h"
#include "DMExpeditionRuntime.h"
#include "DMGearAssessment.h"
#include "DMPitEnvironment.h"
#include "DMPursuitRuntime.h"
#include "DMRewardService.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "Item.h"
#include "Log.h"
#include "LootMgr.h"
#include "Mail.h"
#include "Map.h"
#include "MapMgr.h"
#include "ModelIgnoreFlags.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "PublicEncounterHazards.h"
#include "Random.h"
#include "RoguelikeMgr.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>
#include <set>

namespace DungeonMaster
{

// RNG helpers (thread-local for safety)
static thread_local std::mt19937 tRng{ std::random_device{}() };

template<typename T>
static T RandInt(T lo, T hi) { return std::uniform_int_distribution<T>(lo, hi)(tRng); }

static float RandFloat(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(tRng); }

template<typename T>
static T DrawContent(Session const* session, T low, T high)
{
    return session
        ? low + T(session->ContentRandom.Next(uint32(high - low + 1))) : RandInt<T>(low, high);
}

template<typename T>
static T DrawLoot(Session const* session, T low, T high)
{
    return session
        ? low + T(session->LootRandom.Next(uint32(high - low + 1))) : RandInt<T>(low, high);
}

namespace
{
class ScopedLootRandom
{
public:
    ScopedLootRandom(Session const* session, uint64 event) : _session(session)
    {
        if (_session)
        {
            _saved = _session->LootRandom;
            _session->LootRandom = Expedition::RandomStream(_session->Seed, event);
        }
    }
    ~ScopedLootRandom()
    {
        if (_session)
            _session->LootRandom = _saved;
    }
private:
    Session const* _session;
    Expedition::RandomStream _saved;
};
}

// Every generated combat role shares the run-owned acquisition and safe-route controller.
class DungeonMasterCreatureAI : public CreatureAI
{
public:
    explicit DungeonMasterCreatureAI(Creature* creature) : CreatureAI(creature), _pursuit(creature) { }

    void Reset() override
    {
        CreatureAI* expected = this;
        Creature* actor = NormalizeGeneratedCombatActor(me);
        if (!actor || actor->AI() != expected)
            return;

        sDungeonMasterMgr->FinishActorPull(actor);
        _pursuit.Reset(actor);
    }

    void MoveInLineOfSight(Unit*) override
    {
        if (me->IsAlive() && !me->HasReactState(REACT_PASSIVE))
            if (Unit* target = _pursuit.Acquire(me))
                AttackStart(target);
    }

    void AttackStart(Unit* target) override
    {
        if (!_pursuit.AllowsTarget(me, target, false))
            return;

        Creature* actor = me;
        Map* map = actor->GetMap();
        ObjectGuid guid = actor->GetGUID();
        CreatureAI* expected = this;
        if (!actor->Attack(target, true))
            return;

        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        _pursuit.Update(actor, actor->GetVictim(), false);
    }

    void JustEngagedWith(Unit*) override
    {
        Creature* actor = me;
        Map* map = actor->GetMap();
        ObjectGuid guid = actor->GetGUID();
        CreatureAI* expected = this;
        bool prepared = sDungeonMasterMgr->PrepareActorPull(actor);
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        if (!prepared)
            EnterEvadeMode(EVADE_REASON_OTHER);
    }

    void UpdateAI(uint32) override
    {
        Creature* actor = me;
        Map* map = actor->GetMap();
        ObjectGuid guid = actor->GetGUID();
        CreatureAI* expected = this;
        bool victim = UpdateVictim();
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        if (!victim)
        {
            MoveInLineOfSight(nullptr);
            return;
        }
        auto action = _pursuit.Update(actor, actor->GetVictim(), false);
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        if (action == PursuitAction::ResetNoPath || action == PursuitAction::LostRun)
        {
            EnterEvadeMode(action == PursuitAction::ResetNoPath ? EVADE_REASON_NO_PATH : EVADE_REASON_OTHER);
            return;
        }
        if (action == PursuitAction::Melee)
            DoMeleeAttackIfReady();
    }

    void EvadeTimerExpired() override
    {
        // Native template flags must not teleport generated trash through a closed gate.
        me->SetCannotReachTarget();
    }

    void EnterEvadeMode(EvadeReason why = EVADE_REASON_OTHER) override
    {
        Creature* actor = me;
        Map* map = actor->GetMap();
        ObjectGuid guid = actor->GetGUID();
        CreatureAI* expected = this;
        actor->SetCannotReachTarget();
        if (!_EnterEvadeMode(why) || map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        Reset();
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        sScriptMgr->OnUnitEnterEvadeMode(actor, why);
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        _pursuit.ReturnHome(actor, why);
    }

    void JustReachedHome() override { _pursuit.ReachedHome(me); }

    void JustDied(Unit* killer) override
    {
        sDungeonMasterMgr->FinishActorPull(me);
        _pursuit.Reset(me);
        CreatureAI::JustDied(killer);
        // The post-death hook fills loot after the core finishes clearing the old loot state.
        sDungeonMasterMgr->OnCreatureDeathHook(me);
    }

private:
    GeneratedPursuit _pursuit;
};

// ---------------------------------------------------------------------------


// Session helper implementations (declared in DMTypes.h)
uint32 Session::GetAlivePlayerCount() const
{
    uint32 n = 0;
    for (const auto& pd : Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (p && p->IsAlive() && Expedition::SameInstance(MapId, InstanceId, p->GetMapId(), p->GetInstanceId()))
            ++n;
    }
    return n;
}

bool Session::IsPartyWiped()    const { return GetAlivePlayerCount() == 0; }

bool Session::IsGroupInCombat() const
{
    for (const auto& pd : Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (p && p->IsAlive() && p->IsInCombat() && Expedition::SameInstance(
            MapId, InstanceId, p->GetMapId(), p->GetInstanceId()))
            return true;
    }
    return false;
}

// Singleton
DungeonMasterMgr::DungeonMasterMgr()  = default;
DungeonMasterMgr::~DungeonMasterMgr() = default;

DungeonMasterMgr* DungeonMasterMgr::Instance()
{
    static DungeonMasterMgr inst;
    return &inst;
}

// Initialization
void DungeonMasterMgr::Initialize()
{
    LOG_INFO("module", "DungeonMaster: Initializing...");
    if (RewardServiceReady())
        if (QueryResult result = CharacterDatabase.Query("SELECT guid,expires_at FROM dm_cooldowns WHERE expires_at>UNIX_TIMESTAMP()"))
            do
            {
                _cooldowns[ObjectGuid::Create<HighGuid::Player>((*result)[0].Get<uint32>())] = (*result)[1].Get<uint64>();
            } while (result->NextRow());

    LoadFromDB();
    LOG_INFO("module", "DungeonMaster: Ready — {} creature types, {} bosses, {} dungeon bosses, {} reward items, {} loot items.",
        _creaturesByType.size(), _bossCreatures.size(), _dungeonBossPool.size(), _rewardItems.size(), _lootPool.size());
}

void DungeonMasterMgr::LoadFromDB()
{
    LoadCreaturePools();
    LoadDungeonBossPool();
    LoadClassLevelStats();
    LoadRewardItems();
    LoadLootPool();
    LoadAllPlayerStats();
}

// Load creature pools from world DB, split into trash (rank 0) and boss (rank 1/2/4)
void DungeonMasterMgr::LoadCreaturePools()
{
    _creaturesByType.clear();
    _bossCreatures.clear();

    // Type for theming, rank for boss/trash split, ScriptName='' to avoid scripted mobs
    QueryResult result = WorldDatabase.Query(
        "SELECT ct.entry, ct.type, ct.minlevel, ct.maxlevel, ct.`rank` "
        "FROM creature_template ct "
        "LEFT JOIN creature_template_movement ctm ON ct.entry = ctm.CreatureId "
        "WHERE ct.type > 0 AND ct.type <= 10 AND ct.type != 8 "       // combat types, skip Critter
        "AND ct.minlevel > 0 AND ct.maxlevel <= 83 "
        "AND ct.`rank` != 3 "                                          // not World Boss
        "AND (ctm.Ground IS NULL OR ctm.Ground != 0) "                // no water-only creatures
        "AND ct.VehicleId = 0 "                                        // not a vehicle/chair/cannon
        "AND ct.ScriptName = '' "                                      // no C++ scripts (they override our scaling)
        "AND ct.npcflag = 0 "                                          // no vendors/quest givers/gossip NPCs
        "AND (ct.unit_flags & 2) = 0 "                                 // no NON_ATTACKABLE
        "AND (ct.subname = '' OR ct.subname IS NULL) "                 // no guild/title text under name
        "AND ct.name NOT LIKE '%[UNUSED]%' "
        "AND ct.name NOT LIKE '%[PH]%' "
        "AND ct.name NOT LIKE '%Test %' "
        "AND ct.name NOT LIKE '%Test_%' "
        "AND ct.name NOT LIKE '%DVREF%' "
        "AND ct.name NOT LIKE '%[DNT]%' "
        "AND ct.name NOT LIKE '%Trigger%' "
        "AND ct.name NOT LIKE '%Invisible%' "
        "AND ct.name NOT LIKE '%Dummy%' "
        "AND ct.name NOT LIKE '%(%' "                                  // skip (1), (2) variant entries
        "AND ct.name NOT LIKE '%Debug%' "
        "AND ct.name NOT LIKE '%Template%' "
        "AND ct.name NOT LIKE '%Copy of%' "
        "AND ct.name NOT LIKE '% - DNT' "
        "AND ct.name NOT LIKE '%Placeholder%' "
        "AND ct.name NOT LIKE '%Visual%' "
        "AND ct.name NOT LIKE '%Server%' "
        "AND ct.name NOT LIKE '%Quest%' "                              // quest scripted mobs
        "AND ct.name NOT LIKE '%zzOLD%' "
        // Exclude creatures whose display model has no geometry. A
        // creature_model_info row with BoundingRadius or CombatReach of 0 renders
        // as nothing client-side: the mob is targetable and fights back, but is
        // invisible. Roughly 2,100 otherwise-eligible entries in a stock 3.3.5a
        // world DB are affected, so an entry blacklist does not scale. An entry is
        // dropped if ANY of its models is degenerate, since the client picks among
        // them at spawn time.
        "AND ct.entry NOT IN ("
        "SELECT ctm2.CreatureID FROM creature_template_model ctm2 "
        "LEFT JOIN creature_model_info cmi2 ON cmi2.DisplayID = ctm2.CreatureDisplayID "
        "WHERE ctm2.CreatureDisplayID = 0 OR cmi2.DisplayID IS NULL "
        "OR cmi2.BoundingRadius <= 0 OR cmi2.CombatReach <= 0) "
        "ORDER BY ct.type, ct.minlevel");

    if (!result)
    {
        LOG_ERROR("module", "DungeonMaster: creature_template query returned NO results — check your world DB!");
        return;
    }

    uint32 trashCount = 0, bossCount = 0;
    if (result)
    {
        do
        {
            Field* f = result->Fetch();
            CreaturePoolEntry e;
            e.Entry    = f[0].Get<uint32>();
            e.Type     = f[1].Get<uint32>();
            e.MinLevel = f[2].Get<uint8>();
            e.MaxLevel = f[3].Get<uint8>();
            if (!HasUsableGeneratedModel(e.Entry))
                continue;

            uint8 rank = f[4].Get<uint8>();

            if (rank == 1 || rank == 2 || rank == 4)        // elite / rare-elite → boss pool
            {
                _bossCreatures[e.Type].push_back(e);
                ++bossCount;
            }
            else                                              // normal (rank 0) → trash pool
            {
                _creaturesByType[e.Type].push_back(e);
                ++trashCount;
            }
        } while (result->NextRow());
    }

    LOG_INFO("module", "DungeonMaster: Loaded {} trash creatures, {} potential bosses.",
        trashCount, bossCount);


    static const char* typeNames[] = {
        "None", "Beast", "Dragonkin", "Demon", "Elemental",
        "Giant", "Undead", "Humanoid", "Critter", "Mechanical", "NotSpecified"
    };
    for (const auto& [type, vec] : _creaturesByType)
    {
        const char* name = (type <= 10) ? typeNames[type] : "Unknown";
        LOG_INFO("module", "DungeonMaster:   Trash type {} ({}): {} entries",
            type, name, vec.size());
    }
    for (const auto& [type, vec] : _bossCreatures)
    {
        const char* name = (type <= 10) ? typeNames[type] : "Unknown";
        LOG_INFO("module", "DungeonMaster:   Boss  type {} ({}): {} entries",
            type, name, vec.size());
    }
}

// Load real dungeon bosses (scripted elites from all dungeon maps)
void DungeonMasterMgr::LoadDungeonBossPool()
{
    _dungeonBossPool.clear();
    _raidBossPool.clear();
    _raidTrashPool.clear();

    std::set<uint32> dungeonEntries;
    std::set<uint32> raidEntries;
    std::set<uint32> raidMaps;
    for (auto const& [mapId, entry] : Expedition::BossSourceRoster())
    {
        auto sourceMap = sMapStore.LookupEntry(mapId);
        if (!sourceMap || !sourceMap->IsDungeon())
            continue;
        if (sourceMap->IsRaid())
            raidMaps.insert(mapId);

        auto prototype = sObjectMgr->GetCreatureTemplate(entry);
        if (!prototype || !prototype->minlevel || !HasUsableGeneratedModel(entry))
            continue;

        auto& seen = sourceMap->IsRaid() ? raidEntries : dungeonEntries;
        if (!seen.insert(entry).second)
            continue;

        CreaturePoolEntry creature{entry, prototype->type, prototype->minlevel, prototype->maxlevel};
        auto& pool = sourceMap->IsRaid() ? _raidBossPool : _dungeonBossPool;
        pool[creature.Type].push_back(creature);
    }

    std::string raidMapList;
    for (uint32 mapId : raidMaps)
    {
        if (!raidMapList.empty())
            raidMapList += ',';
        raidMapList += std::to_string(mapId);
    }
    if (!raidMapList.empty())
        if (QueryResult trash = WorldDatabase.Query(
            "SELECT DISTINCT ct.entry,ct.type,ct.minlevel,ct.maxlevel FROM creature_template ct "
            "JOIN creature c ON c.id=ct.entry WHERE c.map IN ({}) AND ct.rank IN (0,1) "
            "AND ct.type BETWEEN 1 AND 9 AND ct.type<>8 AND ct.npcflag=0 AND ct.VehicleId=0 "
            "AND (ct.flags_extra&128)=0 AND (ct.unit_flags&33554434)=0 "
            "AND ct.name NOT LIKE '%Trigger%' AND ct.name NOT LIKE '%Dummy%' "
            "AND ct.name NOT LIKE '%Invisible%' ORDER BY ct.entry", raidMapList))
        {
            do
            {
                Field* field = trash->Fetch();
                CreaturePoolEntry entry{field[0].Get<uint32>(), field[1].Get<uint32>(),
                    field[2].Get<uint8>(), field[3].Get<uint8>()};
                if (HasUsableGeneratedModel(entry.Entry))
                    _raidTrashPool[entry.Type].push_back(entry);
            } while (trash->NextRow());
        }

    LOG_INFO("module", "DungeonMaster: source catalog loaded dungeonBosses={} raidBosses={} raidMaps={} destinationWhitelistDoesNotFilterSources=1",
        dungeonEntries.size(), raidEntries.size(), raidMaps.size());

    static const char* typeNames[] = {
        "None", "Beast", "Dragonkin", "Demon", "Elemental",
        "Giant", "Undead", "Humanoid", "Critter", "Mechanical", "NotSpecified"
    };
    for (const auto& [type, vec] : _dungeonBossPool)
    {
        const char* name = (type <= 10) ? typeNames[type] : "Unknown";
        LOG_INFO("module", "DungeonMaster:   Dungeon boss type {} ({}): {} entries",
            type, name, vec.size());
    }
}

// Cache creature_classlevelstats for force-scaling
void DungeonMasterMgr::LoadClassLevelStats()
{
    _classLevelStats.clear();

    uint32 count = 0;
    for (uint8 unitClass : {1, 2, 4, 8})
        for (uint8 level = 1; level <= 83; ++level)
        {
            auto native = sObjectMgr->GetCreatureBaseStats(level, unitClass);
            if (!native || native->BaseHealth[0] <= 1 || native->BaseDamage[0] <= 0)
                continue;

            ClassLevelStatEntry entry;
            for (uint8 expansion = 0; expansion < 3; ++expansion)
            {
                entry.ExpansionHealth[expansion] = native->BaseHealth[expansion];
                entry.ExpansionDamage[expansion] = native->BaseDamage[expansion];
            }
            entry.BaseHP = native->BaseHealth[0];
            entry.BaseDamage = native->BaseDamage[0];
            entry.BaseArmor = uint32(native->BaseArmor);
            entry.AttackPower = native->AttackPower;
            _classLevelStats[{unitClass, level}] = entry;
            ++count;
        }
    LOG_INFO("module", "DungeonMaster: {} target-level class stat entries cached.", count);
}

// Look up cached base stats
const ClassLevelStatEntry* DungeonMasterMgr::GetBaseStatsForLevel(
    uint8 unitClass, uint8 level) const
{
    auto it = _classLevelStats.find({unitClass, level});
    if (it != _classLevelStats.end())
        return &it->second;

    // Fallback: try Warrior (class 1) at this level
    it = _classLevelStats.find({1, level});
    if (it != _classLevelStats.end())
        return &it->second;

    return nullptr;
}

// Cache equippable reward items (green/blue/purple)
void DungeonMasterMgr::LoadRewardItems()
{
    _rewardItems.clear();

    QueryResult result = WorldDatabase.Query(
        "SELECT entry, RequiredLevel, Quality, InventoryType, class, subclass, "
        "AllowableClass, ItemLevel "
        "FROM item_template "
        "WHERE Quality >= 2 AND Quality <= 4 "
        "AND RequiredLevel > 0 AND RequiredLevel <= 80 "
        "AND InventoryType > 0 AND InventoryType <= 26 "
        "AND InventoryType NOT IN (18, 19, 24) "
        "AND class IN (2, 4) AND (Flags & 0x8) = 0 "
        "AND AllowableClass != 0 "
        "AND RequiredReputationFaction = 0 "
        "AND RequiredHonorRank = 0 "
        "AND name NOT LIKE '%Test%' "
        "AND name NOT LIKE '%Deprecated%' "
        "AND name NOT LIKE '%[PH]%' "
        "AND name NOT LIKE '%OLD%' "
        "AND name NOT LIKE '%Monster -%' "
        "AND name NOT LIKE '%zzOLD%' "
        "ORDER BY RequiredLevel, Quality");

    if (result)
    {
        do
        {
            Field* f = result->Fetch();
            RewardItem ri;
            ri.Entry         = f[0].Get<uint32>();
            ri.MinLevel      = f[1].Get<uint8>();
            ri.MaxLevel      = ri.MinLevel + 5;
            ri.Quality       = f[2].Get<uint8>();
            ri.InventoryType = f[3].Get<uint32>();
            ri.Class         = f[4].Get<uint32>();
            ri.SubClass      = f[5].Get<uint32>();
            ri.AllowableClass = f[6].Get<int32>();
            ri.ItemLevel     = f[7].Get<uint16>();
            _rewardItems.push_back(ri);
        } while (result->NextRow());
    }

    LOG_INFO("module", "DungeonMaster: {} reward items cached.", _rewardItems.size());
}

// Cache items for mob loot drops
void DungeonMasterMgr::LoadLootPool()
{
    _lootPool.clear();

    // Grey junk, white consumables, green/blue/purple equipment
    QueryResult result = WorldDatabase.Query(
        "SELECT entry, RequiredLevel, Quality, class, subclass, AllowableClass, ItemLevel "
        "FROM item_template "
        "WHERE Quality <= 4 "
        "AND ItemLevel <= 300 "
        "AND SellPrice > 0 "
        "AND class IN (0, 2, 4, 7, 15) "
        "AND (Flags & 0x8) = 0 "
        "AND AllowableClass != 0 "
        "AND RequiredReputationFaction = 0 "
        "AND RequiredHonorRank = 0 "
        "AND (RequiredLevel > 0 OR class NOT IN (2, 4)) "               // equipment must have a required level
        "AND name NOT LIKE '%Test%' "
        "AND name NOT LIKE '%Deprecated%' "
        "AND name NOT LIKE '%[PH]%' "
        "AND name NOT LIKE '%OLD%' "
        "AND name NOT LIKE '%Monster -%' "
        "AND name NOT LIKE '%zzOLD%' "
        "AND name NOT LIKE '%Debug%' "
        "ORDER BY RequiredLevel, Quality");

    if (result)
    {
        do
        {
            Field* f = result->Fetch();
            LootPoolItem li;
            li.Entry          = f[0].Get<uint32>();
            li.MinLevel       = f[1].Get<uint8>();
            li.Quality        = f[2].Get<uint8>();
            li.ItemClass      = f[3].Get<uint8>();
            li.SubClass       = f[4].Get<uint8>();
            li.AllowableClass = f[5].Get<int32>();
            li.ItemLevel      = f[6].Get<uint16>();
            _lootPool.push_back(li);
        } while (result->NextRow());
    }


    uint32 counts[5] = {};
    for (const auto& li : _lootPool)
        if (li.Quality <= 4) ++counts[li.Quality];

    LOG_INFO("module", "DungeonMaster: {} mob loot items cached "
        "(grey={}, white={}, green={}, blue={}, epic={}).",
        _lootPool.size(), counts[0], counts[1], counts[2], counts[3], counts[4]);
}

// Compute group average level
uint8 DungeonMasterMgr::ComputeEffectiveLevel(Player* leader) const
{
    if (!leader)
        return 1;

    Group* group = leader->GetGroup();
    if (!group)
        return leader->GetLevel();

    uint32 totalLevel = 0;
    uint32 count      = 0;

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* m = ref->GetSource();
        if (m && m->IsInWorld())
        {
            totalLevel += m->GetLevel();
            ++count;
        }
    }

    return count > 0
        ? static_cast<uint8>(totalLevel / count)
        : leader->GetLevel();
}

CreatureAI* CreateGeneratedTrashAI(Creature* creature)
{
    return new DungeonMasterCreatureAI(creature);
}

// SESSION LIFECYCLE

Session* DungeonMasterMgr::CreateSession(Player* leader, uint32 difficultyId,
                                          uint32 themeId, uint32 mapId,
                                          bool scaleToParty, DifficultyTier const* difficultySnapshot,
                                          Theme const* themeSnapshot, Expedition::RunRules const* rulesSnapshot,
                                          Expedition::Profile const* profileSnapshot)
{
    if (!RewardServiceReady() || !Access::HasCoverage(leader))
        return nullptr;

    DifficultyTier const* diff = difficultySnapshot ? difficultySnapshot : sDMConfig->GetDifficulty(difficultyId);
    Theme const* theme = themeSnapshot ? themeSnapshot : sDMConfig->GetTheme(themeId);
    const DungeonInfo*    dg    = sDMConfig->GetDungeon(mapId);
    if (!diff || !theme || (!dg && !Expedition::FindMapProfile(mapId)))
        return nullptr;

    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);

    // Check capacity under the lock to avoid race conditions
    if (!CanCreateNewSession())
        return nullptr;

    uint8 admissionMinimum = rulesSnapshot ? rulesSnapshot->AdmissionMinimum : GetExpeditionSettings().Rules.AdmissionMinimum;
    if (!sDMConfig->IsEnabled() || !leader || leader->GetLevel() < admissionMinimum)
        return nullptr;

    Session s;
    s.Rules = rulesSnapshot ? *rulesSnapshot : GetExpeditionSettings().Rules;
    s.Rules.LegacyMobDensity = diff->MobCountMultiplier;
    s.MechanicCatalog = AvailableEncounterMechanics();
    s.EncounterRules = GetExpeditionSettings().EncounterRules;
    s.GeometryRules = GetExpeditionSettings().GeometryRules;
    Group* sourceGroup = leader->GetGroup();
    s.OriginalGroupGuid = sourceGroup ? sourceGroup->GetGUID() : ObjectGuid::Empty;
    if (sourceGroup)
        s.OriginalGroupDifficulty = uint8(sourceGroup->GetDifficulty(sourceGroup->isRaidGroup()));
    Expedition::Mode runMode = Expedition::ModeForGroup(sourceGroup && sourceGroup->isRaidGroup(),
        sourceGroup ? uint8(sourceGroup->GetRaidDifficulty()) : 0);

    s.RunProfile = profileSnapshot ? *profileSnapshot : GetExpeditionProfile(runMode, Expedition::Tier::Normal);
    s.RunProfile.Scaling = s.Rules.Scaling;
    if (!profileSnapshot)
    {
        s.RunProfile.HealthMultiplier = diff->HealthMultiplier;
        s.RunProfile.DamageMultiplier = diff->DamageMultiplier;
    }
    if (!rulesSnapshot)
        s.Rules.Emblems = GetExpeditionSettings().Emblems[uint32(s.RunProfile.RunMode)][0];
    s.Rules.LegacyRewardMultiplier = diff->RewardMultiplier;
    s.SelectedTheme = *theme;
    s.Seed = (uint64(rand32()) << 32) | rand32();
    s.RunId = s.Seed ? s.Seed : 1;
    s.ContentRandom = Expedition::RandomStream(s.Seed, 0x434f4e54454e54ULL);
    s.LootRandom = Expedition::RandomStream(s.Seed, 0x4c4f4f54ULL);
    s.SessionId    = _nextSessionId++;
    s.LeaderGuid   = leader->GetGUID();
    s.State        = SessionState::Preparing;
    s.DifficultyId = difficultyId;
    s.ThemeId      = themeId;
    s.MapId        = mapId;
    s.ScaleToParty = scaleToParty;
    s.StartTime    = GameTime::GetGameTime().count();

    s.TimeLimit = s.Rules.TimeLimitSeconds;


    // Every player-facing DM mode follows the enrolled players. Source tier ranges
    // remain appearance filters; they must never select the combat target level.
    s.ScaleToParty = true;
    s.EffectiveLevel = ComputeEffectiveLevel(leader);
    s.LevelBandMin = s.EffectiveLevel;
    s.LevelBandMax = s.EffectiveLevel;

    PlayerSessionData ld;
    ld.PlayerGuid  = leader->GetGUID();
    ld.StartingLevel = leader->GetLevel();
    ld.IsBot = IsDungeonMasterBot(leader);
    ld.ReturnMapId = leader->GetMapId();
    ld.ReturnPosition = { leader->GetPositionX(), leader->GetPositionY(),
                          leader->GetPositionZ(), leader->GetOrientation() };
    s.Players.push_back(ld);


    if (Group* g = leader->GetGroup())
    {
        for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
        {
            Player* m = ref->GetSource();
            if (m && m != leader && m->IsInWorld())
            {
                PlayerSessionData md;
                if (m->GetLevel() < s.Rules.AdmissionMinimum)
                    return nullptr;

                md.PlayerGuid  = m->GetGUID();
                md.StartingLevel = m->GetLevel();
                md.IsBot = IsDungeonMasterBot(m);
                md.ReturnMapId = m->GetMapId();
                md.ReturnPosition = { m->GetPositionX(), m->GetPositionY(),
                                      m->GetPositionZ(), m->GetOrientation() };
                s.Players.push_back(md);
            }
        }
    }

    if (Group* group = leader->GetGroup(); group && (group->GetMembersCount() != s.Players.size()
        || group->GetLeaderGUID() != leader->GetGUID()))
        return nullptr;

    for (auto const& participant : s.Players)
        if (_playerToSession.count(participant.PlayerGuid))
            return nullptr;

    std::sort(s.Players.begin(), s.Players.end(), [](auto const& left, auto const& right)
        { return left.PlayerGuid < right.PlayerGuid; });
    std::vector<Expedition::Member> members;
    for (auto const& participant : s.Players)
        if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid))
            members.push_back({player->GetLevel(), player->GetAverageItemLevelForDF()});

    s.RunSnapshot = Expedition::Summarize(members);
    std::string scalingError;
    if (!RefreshScalingContext(s, true, scalingError))
        return nullptr;

    s.LootLimits = Expedition::ResolveAdaptiveLootBand(s.RunProfile, s.EffectiveLevel, s.RunSnapshot.AverageReadiness);
    _activeSessions[s.SessionId] = s;
    for (const auto& pd : s.Players)
        _playerToSession[pd.PlayerGuid] = s.SessionId;

    LOG_INFO("module", "DungeonMaster: Session {} — leader {}, party {}, template tier {}, preliminary band {}-{}, scale={}",
        s.SessionId, leader->GetName(), s.Players.size(),
        diff->Name, s.LevelBandMin, s.LevelBandMax, "party");

    return &_activeSessions[s.SessionId];
}

Session* DungeonMasterMgr::GetSession(uint32 id)
{
    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
    auto it = _activeSessions.find(id);
    return it != _activeSessions.end() ? &it->second : nullptr;
}

Session* DungeonMasterMgr::GetSessionByInstance(uint32 instId)
{
    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
    auto it = _instanceToSession.find(instId);
    if (it != _instanceToSession.end())
    {
        auto sit = _activeSessions.find(it->second);
        return sit != _activeSessions.end() ? &sit->second : nullptr;
    }
    return nullptr;
}

Session* DungeonMasterMgr::GetSessionByPlayer(ObjectGuid guid)
{
    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
    auto it = _playerToSession.find(guid);
    if (it != _playerToSession.end())
    {
        auto sit = _activeSessions.find(it->second);
        return sit != _activeSessions.end() ? &sit->second : nullptr;
    }
    return nullptr;
}

// StartDungeon / TeleportPartyIn / TeleportPartyOut

bool DungeonMasterMgr::StartDungeon(Session* session, std::string* failure)
{
    auto reject = [&](char const* step, std::string const& message, std::string const& details = "")
    {
        if (failure)
            *failure = message;

        LOG_ERROR("module", "DungeonMaster: preparation rejected session={} run={} step={} map={} instance={}: {} {}",
            session ? session->SessionId : 0, session ? session->RunId : 0, step,
            session ? session->MapId : 0, session ? session->InstanceId : 0, message, details);
        return false;
    };
    if (!session)
        return reject("session", "The expedition session is no longer available.");
    if (!Access::HasCoverage(*session))
        return reject("access", "An online original participant with DM access is required.");

    if (!session->Rules.Valid)
        return reject("rules", "The expedition's configuration is unavailable.");
    if (!RewardServiceReady())
        return reject("reward-service", "Persistent challenge rewards are unavailable. Please try again later.");

    std::string scalingError;
    if (!RefreshScalingContext(*session, true, scalingError))
        return reject("scaling", scalingError);

    std::string admissionFailure = Expedition::EntryFailure(session->RunProfile, session->RunSnapshot);
    if (!admissionFailure.empty())
        return reject("admission", admissionFailure);

    std::string phaseFailure = Expedition::ValidateEncounterSettings(session->EncounterRules);
    if (!phaseFailure.empty())
        return reject("phases", "The expedition's encounter rules are unavailable.", phaseFailure);
    if (session->MechanicCatalog.empty())
        return reject("mechanics", "No validated boss ability package is available.");

    auto profile = Expedition::FindMapProfile(session->MapId);
    auto layout = profile ? (session->LayoutId ? Expedition::FindMapLayout(*profile, session->LayoutId)
        : Expedition::ChooseMapLayout(*profile, session->Seed)) : nullptr;
    if (!profile || profile->Status != Expedition::MapSupport::Adapted || !layout)
        return reject("layout", "The selected location has no supported connected route.");

    std::string mapFailure = Expedition::ValidateMapLayout(*profile, *layout);
    if (!mapFailure.empty() || layout->EntranceSource.empty())
        return reject("route", "The selected route could not be validated.", mapFailure);

    if (session->Encounters.empty())
    {
        uint32 count = std::min<uint32>(session->Rules.LegacyBossCount, layout->Encounters.size());
        session->Encounters = Expedition::SelectEncounterAnchors(*layout, session->Seed, count, count);
        session->LayoutId = layout->Id;
    }
    if (session->Encounters.empty())
        return reject("encounters", "The selected route has no valid encounter roster.");

    LOG_INFO("module", "DungeonMaster: preparing session={} run={} map={} mode={} tier={} effectiveLevel={} requiredBosses={}",
        session->SessionId, session->RunId, session->MapId, Expedition::ModeName(session->RunProfile.RunMode),
        Expedition::TierName(session->RunProfile.Difficulty), session->EffectiveLevel, session->Encounters.size());
    session->EntrancePos.Relocate(layout->EntranceX, layout->EntranceY, layout->EntranceZ, layout->EntranceO);
    std::string error;
    if (!ReservePrivateInstance(*session, error))
        return reject("reservation", error);

    // The reserved marker intercepts native AI before any private-map grid loads.
    Player* owner = ObjectAccessor::FindPlayer(session->LeaderGuid);
    Map* created = owner ? sMapMgr->CreateMap(session->MapId, owner) : nullptr;
    InstanceMap* map = created ? created->ToInstanceMap() : nullptr;
    if (!map || !Expedition::SameInstance(session->MapId, session->InstanceId,
        map->GetId(), map->GetInstanceId()))
        return reject("private-map", "The private instance could not be prepared.",
            Acore::StringFormat("createdMap={} createdInstance={} ownerPresent={}",
                created ? created->GetId() : 0, created ? created->GetInstanceId() : 0, owner ? 1 : 0));

    map->LoadGrid(session->EntrancePos.GetPositionX(), session->EntrancePos.GetPositionY());
    float measuredFloor = INVALID_HEIGHT;
    auto entranceFloor = Expedition::ProbeNearbyFloor(session->EntrancePos.GetPositionZ(), 5, [&](float origin)
    {
        measuredFloor = map->GetHeight(session->EntrancePos.GetPositionX(), session->EntrancePos.GetPositionY(), origin);
        return measuredFloor;
    });
    if (!entranceFloor || *entranceFloor <= INVALID_HEIGHT)
        return reject("entrance-floor", "The entrance has no verified safe floor.",
            Acore::StringFormat("position={},{},{} floor={} collisionTree={}",
                session->EntrancePos.GetPositionX(), session->EntrancePos.GetPositionY(),
                session->EntrancePos.GetPositionZ(), measuredFloor,
                map->GetMapCollisionData().GetStaticTreeSharedPtr() ? 1 : 0));

    session->EntrancePos.m_positionZ = *entranceFloor;
    PopulateDungeon(session, map);
    if (session->State == SessionState::Failed || session->TotalBosses != session->Encounters.size())
        return reject("population", "The complete encounter roster could not be prepared.",
            Acore::StringFormat("planned={} required={} actors={}", session->TotalBosses,
                session->Encounters.size(), session->SpawnedCreatures.size()));

    // Prove required arenas individually, then reuse the frozen geometry at activation.
    for (auto& actor : session->SpawnedCreatures)
        if (actor.IsBoss)
        {
            if (!SpawnPlannedActor(*session, actor, map) || !actor.GeometryPrepared)
                return reject("boss-preflight", "A required guardian could not safely fit its arena. Please try another expedition.",
                    Acore::StringFormat("encounter={} entry={} level={} position={},{},{}", actor.EncounterId, actor.Entry, actor.Level,
                        actor.SpawnPosition.GetPositionX(), actor.SpawnPosition.GetPositionY(), actor.SpawnPosition.GetPositionZ()));

            actor.Life = Expedition::ActorLife::Unloaded;
            CleanupActorProbe(*session, actor, map);
        }
    session->PreflightComplete = true;
    JournalRun(*session);
    for (auto const& actor : session->SpawnedCreatures)
        if (actor.IsBoss)
            JournalActorPlan(*session, actor, actor.PreparedDescription);

    return true;
}

bool DungeonMasterMgr::TeleportPartyIn(Session* session)
{
    if (!session || !session->PreflightComplete || !Access::HasCoverage(*session))
        return false;
    std::string scalingError;
    if (!RefreshScalingContext(*session, true, scalingError))
        return false;

    const DungeonInfo* dg = sDMConfig->GetDungeon(session->MapId);
    auto profile = Expedition::FindMapProfile(session->MapId);
    if (!dg && !profile)
        return false;

    Position ent = session->EntrancePos;
    uint32 ok = 0;

    for (auto& pd : session->Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (!p) continue;

        if (!pd.ReturnCaptured)
        {
            pd.ReturnMapId = p->GetMapId();
            pd.ReturnPosition = p->GetPosition();
            pd.ReturnCaptured = true;
        }

        // Resurrect dead players so they can teleport (roguelike floor transitions, etc.)
        if (!p->IsAlive())
        {
            p->RemoveFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW);
            p->ResurrectPlayer(1.0f);
            p->SpawnCorpseBones();
        }

        if (p->TeleportTo(session->MapId, ent.GetPositionX(), ent.GetPositionY(),
                          ent.GetPositionZ(), ent.GetOrientation()))
        {
            ++ok;
            LOG_INFO("module", "DungeonMaster: TeleportTo queued for {} → map {} ({:.1f}, {:.1f}, {:.1f})",
                p->GetName(), session->MapId, ent.GetPositionX(), ent.GetPositionY(), ent.GetPositionZ());
            char buf[256];
            snprintf(buf, sizeof(buf),
                "|cFF00FF00[Dungeon Master]|r Welcome to |cFFFFFFFF%s|r! "
                "Defeat the boss to claim your reward.",
                dg ? dg->Name.c_str() : profile->Name.c_str());
            ChatHandler(p->GetSession()).SendSysMessage(buf);

            if (session->RoguelikeRunId != 0 && sRoguelikeMgr->HasActiveAffixes(session->RoguelikeRunId))
            {
                std::string affixNames = sRoguelikeMgr->GetActiveAffixNames(session->RoguelikeRunId);
                char affixBuf[512];
                snprintf(affixBuf, sizeof(affixBuf),
                    "|cFF00FFFF[Roguelike]|r Active affixes: %s", affixNames.c_str());
                ChatHandler(p->GetSession()).SendSysMessage(affixBuf);
            }
        }
        else
        {
            LOG_ERROR("module", "DungeonMaster: TeleportTo FAILED for {} → map {} ({:.1f}, {:.1f}, {:.1f})",
                p->GetName(), session->MapId, ent.GetPositionX(), ent.GetPositionY(), ent.GetPositionZ());
            ChatHandler(p->GetSession()).SendSysMessage(
                "|cFFFF0000[Dungeon Master]|r Teleport failed! You may lack access to this dungeon.");
        }
    }

    if (ok > 0 && (!session->ExpeditionRun || ok == session->Players.size()))
    {
        session->State = SessionState::InProgress;
        // InstanceId is set when a player actually arrives on the map
        // (via the allmap script or the Update tick populate logic).
        return true;
    }
    return false;
}

void DungeonMasterMgr::TeleportPartyOut(Session* session)
{
    if (!session) return;
    for (const auto& pd : session->Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (!p || !p->IsInWorld()) continue;
        if (!p->IsBeingTeleported()
            && !Expedition::SameInstance(session->MapId, session->InstanceId,
                p->GetMapId(), p->GetInstanceId()))
            continue;
        p->RemoveFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW);
        if (!p->IsAlive()) { p->ResurrectPlayer(1.0f); p->SpawnCorpseBones(); }
        p->TeleportTo(pd.ReturnMapId, pd.ReturnPosition.GetPositionX(),
                      pd.ReturnPosition.GetPositionY(), pd.ReturnPosition.GetPositionZ(),
                      pd.ReturnPosition.GetOrientation());
    }
}

// Dungeon entrance lookup from areatrigger_teleport
Position DungeonMasterMgr::GetDungeonEntrance(uint32 mapId)
{
    char q[256];
    snprintf(q, sizeof(q),
        "SELECT target_position_x, target_position_y, target_position_z, target_orientation "
        "FROM areatrigger_teleport WHERE target_map = %u LIMIT 1", mapId);
    if (QueryResult r = WorldDatabase.Query(q))
    {
        Field* f = r->Fetch();
        return { f[0].Get<float>(), f[1].Get<float>(), f[2].Get<float>(), f[3].Get<float>() };
    }
    LOG_WARN("module", "DungeonMaster: No areatrigger_teleport for map {}", mapId);
    return { 0, 0, 0, 0 };
}

// Spawn-point collection
std::vector<SpawnPoint> DungeonMasterMgr::GetSpawnPointsForMap(uint32 mapId, uint32 bossCandidates)
{
    std::vector<SpawnPoint> pts;

    char q[1024];
    snprintf(q, sizeof(q),
        "SELECT c.position_x,c.position_y,c.position_z,c.orientation FROM creature c "
        "JOIN creature_template ct ON ct.entry=c.id WHERE c.map=%u AND ct.type<>8 "
        "AND ct.npcflag=0 AND ct.VehicleId=0 AND (ct.flags_extra&128)=0 "
        "AND (ct.unit_flags&33554434)=0 AND c.phaseMask=1 ORDER BY c.guid", mapId);
    QueryResult result = WorldDatabase.Query(q);
    if (!result) return pts;

    Position ent = GetDungeonEntrance(mapId);
    float ex = ent.GetPositionX(), ey = ent.GetPositionY(), ez = ent.GetPositionZ();

    do
    {
        Field* f = result->Fetch();
        float x = f[0].Get<float>(), y = f[1].Get<float>(),
              z = f[2].Get<float>(), o = f[3].Get<float>();

        SpawnPoint sp;
        sp.Pos.Relocate(x, y, z, o);
        float dx = x - ex, dy = y - ey, dz = z - ez;
        sp.DistanceFromEntrance = std::sqrt(dx*dx + dy*dy + dz*dz);
        pts.push_back(sp);
    } while (result->NextRow());

    // Sort near → far
    std::sort(pts.begin(), pts.end(),
        [](const SpawnPoint& a, const SpawnPoint& b)
        { return a.DistanceFromEntrance < b.DistanceFromEntrance; });

    // Find boss positions from creature data
    bool bossFound = false;

    std::string bossQuery = BuildBossSpawnPointQuery(mapId);
    QueryResult bossResult = WorldDatabase.Query(bossQuery.c_str());

    if (bossResult)
    {
        // Collect all boss candidates, pick the farthest from entrance
        struct BossCandidate {
            float x, y, z, o;
            float dist;
            uint64 mechanicsMask;
            uint32 entry;
        };
        std::vector<BossCandidate> bosses;

        do
        {
            Field* f = bossResult->Fetch();
            BossCandidate bc;
            bc.x = f[0].Get<float>();
            bc.y = f[1].Get<float>();
            bc.z = f[2].Get<float>();
            bc.o = f[3].Get<float>();
            bc.mechanicsMask = f[4].Get<uint64>();
            bc.entry = f[6].Get<uint32>();

            float dx = bc.x - ex, dy = bc.y - ey, dz = bc.z - ez;
            bc.dist = std::sqrt(dx*dx + dy*dy + dz*dz);
            bosses.push_back(bc);
        } while (bossResult->NextRow());

        if (!bosses.empty())
        {
            // The "last boss" is the farthest boss-type creature from the entrance.
            std::sort(bosses.begin(), bosses.end(),
                [](const BossCandidate& a, const BossCandidate& b)
                { return a.dist > b.dist; });

            const BossCandidate& lastBoss = bosses[0];

            LOG_INFO("module", "DungeonMaster: Map {} — found {} boss candidate(s). "
                "Last boss spawn entry {} at ({:.1f}, {:.1f}, {:.1f}), MechanicsMask={}, dist={:.1f}",
                mapId, bosses.size(), lastBoss.entry,
                lastBoss.x, lastBoss.y, lastBoss.z,
                lastBoss.mechanicsMask, lastBoss.dist);

            // Create boss spawn point(s) at the actual boss location(s).
            uint32 bc = bossCandidates ? bossCandidates : sDMConfig->GetBossCount();
            for (uint32 i = 0; i < bc && i < bosses.size(); ++i)
            {
                SpawnPoint bsp;
                bsp.Pos.Relocate(bosses[i].x, bosses[i].y, bosses[i].z, bosses[i].o);
                bsp.DistanceFromEntrance = bosses[i].dist;
                bsp.IsBossPosition = true;
                pts.push_back(bsp);
            }
            bossFound = true;
        }
    }

    // Fallback: if no actual boss found in DB, use farthest spawn point(s)
    if (!bossFound)
    {
        LOG_WARN("module", "DungeonMaster: Map {} — no boss creatures found in DB, "
            "falling back to farthest spawn points.", mapId);

        // Re-sort since we may have added boss points
        std::sort(pts.begin(), pts.end(),
            [](const SpawnPoint& a, const SpawnPoint& b)
            { return a.DistanceFromEntrance < b.DistanceFromEntrance; });

        uint32 bc = bossCandidates ? bossCandidates : sDMConfig->GetBossCount();
        for (uint32 i = 0; i < bc && i < pts.size(); ++i)
            pts[pts.size() - 1 - i].IsBossPosition = true;
    }

    std::vector<SpawnPoint> unique;
    for (auto const& point : pts)
    {
        auto existing = std::find_if(unique.begin(), unique.end(), [&](SpawnPoint const& other)
        {
            return point.Pos.GetExactDist(other.Pos) < 3.0f;
        });
        if (existing == unique.end())
            unique.push_back(point);
        else if (point.IsBossPosition)
            *existing = point;
    }
    return unique;
}

// Instance population
void DungeonMasterMgr::ClearDungeonCreatures(InstanceMap* map)
{
    if (!map)
        return;

    uint32 instanceId = map->GetInstanceId();
    std::set<ObjectGuid> candidates;
    if (auto tracked = _instanceCreatureGuids.find(instanceId); tracked != _instanceCreatureGuids.end())
    {
        candidates.insert(tracked->second.begin(), tracked->second.end());
        tracked->second.clear();
    }
    for (auto const& pair : map->GetCreatureBySpawnIdStore())
        if (pair.second && pair.second->IsInWorld())
            candidates.insert(pair.second->GetGUID());

    uint32 removed = 0;
    for (ObjectGuid guid : candidates)
    {
        Creature* creature = map->GetCreature(guid);
        if (!creature || !creature->IsInWorld() || creature->IsPet() || creature->IsGuardian()
            || creature->IsTotem() || creature->GetEntry() == sDMConfig->GetNpcEntry()
            || Expedition::IsEnvironmentHelper(map->GetId(), creature->GetEntry())
            || creature->GetCharmerOrOwnerPlayerOrPlayerItself()
            || (creature->IsSummon() && creature->ToTempSummon()->GetSummonerGUID().IsPlayer()))
            continue;

        creature->SetRespawnTime(7 * DAY);
        creature->DespawnOrUnsummon();
        ++removed;
    }
    LOG_INFO("module", "DungeonMaster: Cleared {} creatures from map {} (inst {})",
        removed, map->GetId(), instanceId);
}

// Populate dungeon with themed creatures and bosses
void DungeonMasterMgr::PopulateDungeon(Session* session, InstanceMap* map)
{
    if (!session || !map || !Expedition::SameInstance(session->MapId, session->InstanceId,
            map->GetId(), map->GetInstanceId()) || !session->SpawnedCreatures.empty())
        return;

    Theme const* theme = &session->SelectedTheme;
    if (!theme)
        return;

    ClearDungeonCreatures(map);


    session->SpawnPoints = GetSpawnPointsForMap(session->MapId);
    for (auto& point : session->SpawnPoints)
        point.IsBossPosition = false;

    if (IsExpeditionInstance(session->InstanceId))
    {
        if (session->Encounters.empty())
        {
            session->State = SessionState::Failed;
            return;
        }
        // Profile arenas include event-only bosses and future gate sections. A closed gate at
        // preparation time is not evidence that the route beyond it should be deleted.
        for (auto const& encounter : session->Encounters)
        {
            SpawnPoint point;
            point.Pos.Relocate(encounter.X, encounter.Y, encounter.Z, encounter.O);
            point.IsBossPosition = true;
            point.EncounterId = encounter.EncounterId;
            session->SpawnPoints.push_back(point);
        }
    }
    else
    {
        uint32 count = std::min<uint32>(sDMConfig->GetBossCount(), session->SpawnPoints.size());
        for (uint32 i = 0; i < count; ++i)
            session->SpawnPoints[session->SpawnPoints.size() - i - 1].IsBossPosition = true;
    }

    bool rareAvailable = session->ContentRandom.Next(100) < session->Rules.RareChance;
    bool rarePlanned = false;
    auto plan = [&](SpawnPoint const& point, bool boss, uint32 encounter)
    {
        Expedition::RandomStream bossRandom(session->Seed, 0x424f5353454e5452ULL ^ encounter);
        uint32 entry = boss ? SelectDungeonBoss(theme, session, &bossRandom) : SelectCreatureForTheme(theme, false, session);
        if (!entry)
        {
            Theme any;
            any.CreatureTypes.push_back(uint32(-1));
            entry = boss ? SelectDungeonBoss(&any, session, &bossRandom) : SelectCreatureForTheme(&any, false, session);
        }
        if (!entry || !HasUsableGeneratedModel(entry))
            return false;

        SpawnedCreature actor;
        actor.Entry = entry;
        actor.EncounterId = encounter;
        actor.IsBoss = boss;
        actor.IsElite = boss || session->ContentRandom.Next(100) < session->Rules.EliteChance;
        actor.IsRare = !boss && rareAvailable && !rarePlanned
            && session->SpawnedCreatures.size() >= session->SpawnPoints.size() / 2;
        rarePlanned = rarePlanned || actor.IsRare;
        actor.Life = Expedition::ActorLife::Planned;
        actor.SpawnPosition = point.Pos;
        actor.Level = session->EffectiveLevel;
        actor.Identity = {session->RunId, session->MapId, session->InstanceId,
            uint32(session->SpawnedCreatures.size() + 1), encounter,
            boss ? Expedition::ActorRole::Boss : actor.IsRare ? Expedition::ActorRole::Rare : Expedition::ActorRole::Trash};
        if (!ConfigureActorBudget(*session, actor))
            return false;
        session->SpawnedCreatures.push_back(actor);
        if (!boss && session->Rules.RecentEntryLimit)
        {
            session->RecentCreatureEntries.push_back(entry);
            if (session->RecentCreatureEntries.size() > session->Rules.RecentEntryLimit)
                session->RecentCreatureEntries.erase(session->RecentCreatureEntries.begin());
        }
        if (boss)
            ++session->TotalBosses;
        else
            ++session->TotalMobs;

        return true;
    };
    uint32 encounter = 0;
    for (auto const& point : session->SpawnPoints)
    {
        if (!point.IsBossPosition && session->ExpeditionRun)
        {
            auto profile = Expedition::FindMapProfile(session->MapId);
            float ownDistance = std::numeric_limits<float>::max(), otherDistance = ownDistance;
            if (profile && profile->Layouts.size() > 1)
            {
                for (auto const& layout : profile->Layouts)
                    for (auto const& anchor : layout.Encounters)
                    {
                        float distance = point.Pos.GetExactDist(Position(anchor.X, anchor.Y, anchor.Z, anchor.O));
                        if (layout.Id == session->LayoutId)
                            ownDistance = std::min(ownDistance, distance);
                        else
                            otherDistance = std::min(otherDistance, distance);
                    }
                if (ownDistance > otherDistance)
                    continue;
            }
        }
        if (!point.IsBossPosition && session->ExpeditionRun
            && std::any_of(session->Encounters.begin(), session->Encounters.end(), [&](auto const& arena)
                { return point.Pos.GetExactDist(Position(arena.X, arena.Y, arena.Z, arena.O)) < 8; }))
            continue;

        if (session->SpawnedCreatures.size() >= 6000)
        {
            session->State = SessionState::Failed;
            break;
        }
        if (!point.IsBossPosition && !session->ExpeditionRun)
        {
            float density = session->Rules.LegacyMobDensity;
            if (density < 1 && session->ContentRandom.Next(10000) >= uint32(density * 10000))
                continue;
        }
        if (!plan(point, point.IsBossPosition, point.IsBossPosition
            ? IsExpeditionInstance(session->InstanceId) ? point.EncounterId : ++encounter : 0) && point.IsBossPosition)
        {
            session->State = SessionState::Failed;
            break;
        }
        if (!point.IsBossPosition && !session->ExpeditionRun)
        {
            float density = session->Rules.LegacyMobDensity;
            uint32 additional = density > 1 ? uint32(density) - 1 : 0;
            if (density > 1 && session->ContentRandom.Next(10000) < uint32((density - std::floor(density)) * 10000))
                ++additional;

            for (uint32 copy = 0; copy < additional && session->SpawnedCreatures.size() < 6000; ++copy)
            {
                SpawnPoint extra = point;
                extra.Pos.m_positionX += std::cos(float(copy) * float(M_PI) / 2) * 1.5f;
                extra.Pos.m_positionY += std::sin(float(copy) * float(M_PI) / 2) * 1.5f;
                plan(extra, false, 0);
            }
        }
    }
    if (!session->TotalBosses)
        session->State = SessionState::Failed;

    if (sDMConfig->IsDebugEnabled())
        LOG_INFO("module", "DungeonMaster diagnostic: run={} seed={} layout={} planned={} bosses={} activeBudget={}",
            session->RunId, session->Seed, session->LayoutId, session->SpawnedCreatures.size(),
            session->TotalBosses, session->Rules.MaximumMobs);

    if (session->PreflightComplete)
    {
        JournalRun(*session);
        ActivatePlannedActors(*session, map);
    }
    if (session->ExpeditionRun)
        if (Creature* guide = map->SummonCreature(sDMConfig->GetNpcEntry(), session->EntrancePos))
        {
            guide->SetFaction(35);
            guide->SetReactState(REACT_PASSIVE);
            _instanceCreatureGuids[session->InstanceId].push_back(guide->GetGUID());
        }
}

bool DungeonMasterMgr::ConfigureActorBudget(Session const& session, SpawnedCreature& actor) const
{
    auto prototype = sObjectMgr->GetCreatureTemplate(actor.Entry);
    if (!prototype || !HasUsableGeneratedModel(actor.Entry) || !std::isfinite(prototype->DamageModifier)
        || prototype->DamageModifier <= 0)
        return false;

    float hp = actor.IsBoss ? session.Rules.BossHealthMultiplier
        : actor.IsRare ? session.Rules.RareHealthMultiplier : actor.IsElite ? session.Rules.EliteHealthMultiplier : 1;
    float damage = actor.IsBoss ? session.Rules.BossDamageMultiplier
        : actor.IsRare ? session.Rules.RareDamageMultiplier : actor.IsElite ? session.Rules.EliteDamageMultiplier : 1;
    if (actor.IsBoss)
    {
        hp *= Expedition::GroupBossLevelFactor(session.RunProfile, session.RunSnapshot, true);
        damage *= Expedition::GroupBossLevelFactor(session.RunProfile, session.RunSnapshot, false);
    }
    float armor = session.Rules.Scaling.BaseArmorMultiplier;
    if (session.RoguelikeRunId)
    {
        float hpAffix = 1, damageAffix = 1, eliteAffix = 1;
        sRoguelikeMgr->GetAffixMultipliers(session.RoguelikeRunId, actor.IsBoss, actor.IsElite,
            hpAffix, damageAffix, eliteAffix);
        hp *= hpAffix;
        damage *= damageAffix;
        armor *= sRoguelikeMgr->GetTierArmorMultiplier(session.RoguelikeRunId);
    }
    actor.Level = Expedition::GeneratedActorLevel(session.EffectiveLevel, session.RunSnapshot.MaximumLevel,
        session.RunProfile.Difficulty, actor.IsBoss, session.Rules.Scaling);
    auto baseAt = [&](uint8 level)
    {
        auto stats = GetBaseStatsForLevel(session.Rules.Scaling.CanonicalUnitClass, level);
        return stats ? Expedition::TargetLevelBaseStats(level, stats->ExpansionHealth, stats->ExpansionDamage,
            float(stats->AttackPower), stats->BaseArmor, session.Rules.Scaling.ExpansionTransitionLevels)
            : Expedition::ActorBaseStats{};
    };
    auto base = actor.Level > 83 ? Expedition::ExtendBossBaseStats(actor.Level, baseAt(80), baseAt(83))
        : baseAt(actor.Level);

    if (!base.Available)
        return false;

    auto budget = Expedition::BuildActorBudget(actor.Level, base, CalculateHealthMultiplier(&session) * hp,
        CalculateDamageMultiplier(&session) * damage, armor);
    if (!budget.Valid)
        return false;

    actor.MaximumHealth = budget.Health;
    actor.DamageMinimum = budget.DamageMinimum;
    actor.DamageMaximum = budget.DamageMaximum;
    actor.Armor = budget.Armor;
    return true;
}

void DungeonMasterMgr::CleanupActorProbe(Session const& session, SpawnedCreature& actor, InstanceMap* map)
{
    ObjectGuid guid = actor.Guid;
    if (!guid)
        return;

    PublicEncounter::RemoveCaster(session.MapId, session.InstanceId, guid.GetRawValue());
    ForgetOwnedCreature(guid, session.InstanceId);
    auto& tracked = _instanceCreatureGuids[session.InstanceId];
    tracked.erase(std::remove(tracked.begin(), tracked.end(), guid), tracked.end());
    if (Creature* creature = map->GetCreature(guid))
    {
        creature->SetReactState(REACT_PASSIVE);
        creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        creature->SetLootRewardDisabled(true);
        creature->SetVisible(false);
        creature->CombatStop(true);
        if (creature->AI())
            creature->AI()->Reset();

        if (Creature* current = map->GetCreature(guid))
        {
            current->SetReactState(REACT_PASSIVE);
            current->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            current->SetLootRewardDisabled(true);
            current->SetVisible(false);
            current->DespawnOrUnsummon();
        }
    }
    actor.Guid.Clear();
}

bool DungeonMasterMgr::SpawnPlannedActor(Session& session, SpawnedCreature& actor, InstanceMap* map)
{
    SpawnedCreature const original = actor;
    if (!actor.IsBoss || actor.GeometryPrepared)
    {
        bool prepared = TrySpawnPlannedActor(session, actor, map);
        if (!prepared)
        {
            CleanupActorProbe(session, actor, map);
            actor = original; // A frozen wipe/out-in blueprint never rolls another entry or geometry.
            actor.Guid.Clear();
        }
        return prepared;
    }
    auto order = Expedition::BossTemplateOrder(DungeonBossCandidates(&session.SelectedTheme, &session),
        actor.Entry, session.Seed, actor.EncounterId);
    uint32 selected = Expedition::FirstPreparedBossTemplate(order, [&](uint32 entry)
    {
        actor = original;
        actor.Entry = entry;
        if (ConfigureActorBudget(session, actor) && TrySpawnPlannedActor(session, actor, map))
            return true;

        CleanupActorProbe(session, actor, map);
        return false;
    });
    if (!selected)
    {
        LOG_ERROR("module", "DungeonMaster: no safe guardian template run={} encounter={} initialEntry={} candidates={}",
            session.RunId, original.EncounterId, original.Entry, order.size());
        actor = original;
        actor.Guid.Clear();
        return false;
    }
    if (selected != original.Entry)
        LOG_INFO("module", "DungeonMaster: guardian fallback selected run={} encounter={} initialEntry={} finalEntry={} level={} candidates={}",
            session.RunId, actor.EncounterId, original.Entry, selected, actor.Level, order.size());

    return true;
}

bool DungeonMasterMgr::TrySpawnPlannedActor(Session& session, SpawnedCreature& actor, InstanceMap* map)
{
    if (!Expedition::Owns(actor.Identity, session.RunId, map->GetId(), map->GetInstanceId())
        || actor.Life == Expedition::ActorLife::DeadConfirmed || actor.Life == Expedition::ActorLife::Cleanup)
        return false;

    map->LoadGrid(actor.SpawnPosition.GetPositionX(), actor.SpawnPosition.GetPositionY());
    Creature* creature = map->SummonCreature(actor.Entry, actor.SpawnPosition);
    if (!creature)
        return false;

    ObjectGuid guid = creature->GetGUID();
    uint32 sessionId = session.SessionId;
    uint64 runId = session.RunId;
    actor.Guid = guid;
    if (!HasUsableGeneratedModel(creature->GetCreatureTemplate()->Entry))
    {
        creature->DespawnOrUnsummon();
        return false;
    }
    creature = NormalizeGeneratedCombatActor(creature);
    Session* currentSession = GetSession(sessionId);
    if (!creature || currentSession != &session || currentSession->RunId != runId)
        return false;
    creature->RemoveAllAuras();
    currentSession = GetSession(sessionId);
    creature = map->GetCreature(guid);
    if (!creature || currentSession != &session || currentSession->RunId != runId)
        return false;

    bool fitted = actor.GeometryPrepared && actor.PreparedVisual.DisplayId;
    if (fitted)
    {
        RegisterOwnedCreature(guid, actor.Level, actor.MaximumHealth, session.InstanceId);
        SetOwnedVisual(guid, session.InstanceId, actor.PreparedVisual);
        creature->SetNativeDisplayId(actor.PreparedVisual.DisplayId);
        creature->SetDisplayId(actor.PreparedVisual.DisplayId);
        creature->SetObjectScale(actor.PreparedVisual.MaximumScale);
        creature->SetFloatValue(UNIT_FIELD_COMBATREACH, actor.PreparedVisual.MaximumReach);
        if (float radius = actor.PreparedVisual.BoundingRadius(creature->GetDisplayId(), creature->GetObjectScale()); radius > 0)
            creature->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, radius);
    }
    Position const original = actor.SpawnPosition;
    std::vector<std::pair<float, float>> offsets{{0, 0}};
    uint32 directions = actor.IsBoss ? 8 : 4;
    for (uint32 direction = 0; direction < directions; ++direction)
    {
        float angle = float(direction) * float(M_PI) * 2 / float(directions);
        float distance = actor.IsBoss ? 2.5f : 2.0f;
        offsets.emplace_back(std::cos(angle) * distance, std::sin(angle) * distance);
    }
    if (actor.IsBoss)
        for (uint32 direction = 0; direction < 4; ++direction)
        {
            float angle = float(direction) * float(M_PI) / 2;
            offsets.emplace_back(std::cos(angle) * 5, std::sin(angle) * 5);
        }

    auto sameRoomPosition = [&](float dx, float dy, Position& candidate)
    {
        candidate = original;
        candidate.m_positionX += dx;
        candidate.m_positionY += dy;
        map->LoadGrid(candidate.GetPositionX(), candidate.GetPositionY());
        auto floor = Expedition::ProbeNearbyFloor(original.GetPositionZ(), 2, [&](float origin)
        {
            return map->GetHeight(candidate.GetPositionX(), candidate.GetPositionY(), origin);
        });
        if (!floor || *floor <= INVALID_HEIGHT)
            return false;

        candidate.m_positionZ = *floor;
        if (dx == 0 && dy == 0)
            return true;

        // Relocations stay on the same connected floor and may not cross walls,
        // closed native doors or a nearby but vertically separate platform.
        for (float altitude : {1.0f, 2.0f})
            if (!map->isInLineOfSight(original.GetPositionX(), original.GetPositionY(), original.GetPositionZ() + altitude,
                candidate.GetPositionX(), candidate.GetPositionY(), candidate.GetPositionZ() + altitude,
                creature->GetPhaseMask(), LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                return false;

        float distance = std::hypot(dx, dy);
        uint32 steps = uint32(std::ceil(distance / .75f));
        float previousFloor = original.GetPositionZ();
        for (uint32 step = 1; step <= steps; ++step)
        {
            float progress = float(step) / float(steps);
            float x = original.GetPositionX() + dx * progress;
            float y = original.GetPositionY() + dy * progress;
            auto ground = Expedition::ProbeNearbyFloor(original.GetPositionZ(), 2, [&](float origin)
            {
                return map->GetHeight(x, y, origin);
            });
            if (!ground || *ground <= INVALID_HEIGHT || std::abs(*ground - previousFloor) > .75f)
                return false;

            previousFloor = *ground;
        }
        return true;
    };
    std::string fitFailure;
    // Prefer a usable same-room fighting circle before accepting a stationary
    // tight-room guardian. Detection/engagement ranges are never reduced here.
    for (float minimumRadius : {2.5f, .5f})
    {
        if (fitted)
            break;
        if (!actor.IsBoss && minimumRadius > .5f)
            continue;

        for (auto const& [dx, dy] : offsets)
        {
            if (fitted)
                break;

            Position candidate;
            if (!sameRoomPosition(dx, dy, candidate))
                continue;

            creature->NearTeleportTo(candidate.GetPositionX(), candidate.GetPositionY(),
                candidate.GetPositionZ(), candidate.GetOrientation());
            creature = map->GetCreature(guid);
            if (!creature)
                return false;

            creature->SetLevel(actor.Level);
            std::set<uint32> triedDisplays;
            uint64 visualSeed = actor.IsBoss ? (uint64(actor.EncounterId) << 32) ^ 0x424f535356495355ULL
                : uint64(actor.Identity.Actor) << 32;
            for (uint32 variant = 0; variant < 4 && !fitted; ++variant)
            {
                if (!ChooseGeneratedDisplay(creature, session, visualSeed, variant)
                    || !triedDisplays.insert(creature->GetDisplayId()).second)
                    break;

                fitted = FitGeneratedCreature(creature, actor.IsBoss, minimumRadius, &fitFailure);
            }
        }
    }
    if (!fitted)
    {
        if (actor.IsBoss)
            LOG_INFO("module", "DungeonMaster: candidate geometry unsuitable run={} encounter={} entry={} level={} display={}: {}",
                session.RunId, actor.EncounterId, actor.Entry, actor.Level, creature->GetDisplayId(), fitFailure);

        creature->DespawnOrUnsummon();
        return false;
    }
    actor.SpawnPosition = creature->GetPosition();
    actor.GeometryPrepared = GetOwnedVisual(guid, session.InstanceId, actor.PreparedVisual);
    if (!actor.GeometryPrepared)
    {
        creature->DespawnOrUnsummon();
        return false;
    }
    if (actor.IsBoss && session.State == SessionState::Preparing)
        LOG_INFO("module", "DungeonMaster: guardian prepared run={} encounter={} entry={} level={} display={} position={},{},{} scale={} movementRadius={}",
            session.RunId, actor.EncounterId, actor.Entry, actor.Level, creature->GetDisplayId(),
            actor.SpawnPosition.GetPositionX(), actor.SpawnPosition.GetPositionY(), actor.SpawnPosition.GetPositionZ(),
            actor.PreparedVisual.MaximumScale, actor.PreparedVisual.MovementRadius);

    creature->SetHomePosition(actor.SpawnPosition);
    creature->SetLevel(actor.Level);
    SetGeneratedVitalStats(creature, actor.MaximumHealth, actor.Armor);
    SetGeneratedWeaponDamage(creature, actor.DamageMinimum, actor.DamageMaximum);
    for (uint8 school = SPELL_SCHOOL_HOLY; school < MAX_SPELL_SCHOOL; ++school)
        creature->SetResistance(SpellSchools(school), 0);

    for (uint32 mechanic = 1; mechanic < MAX_MECHANIC; ++mechanic)
        creature->ApplySpellImmune(0, IMMUNITY_MECHANIC, mechanic, false);

    if (actor.IsBoss)
    {
        creature->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        creature->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK_DEST, true);
        creature->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CHARM, true);
        creature->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_POSSESS, true);
    }
    creature->SetWanderDistance(0);
    creature->SetDefaultMovementType(IDLE_MOTION_TYPE);
    creature->SetCorpseDelay(600);
    if (actor.IsBoss && !ValidateGeneratedEncounterPlan(creature, session))
    {
        ForgetOwnedCreature(guid, session.InstanceId);
        creature->DespawnOrUnsummon();
        return false;
    }
    RegisterOwnedCreature(guid, actor.Level, actor.MaximumHealth, session.InstanceId);
    actor.Life = Expedition::ActorLife::Alive;
    _instanceCreatureGuids[session.InstanceId].push_back(guid);
    creature->AIM_Initialize(actor.IsBoss && IsExpeditionInstance(session.InstanceId)
        ? CreateGeneratedBossAI(creature, session) : new DungeonMasterCreatureAI(creature));
    creature = map->GetCreature(guid);
    if (!creature)
    {
        actor.Life = Expedition::ActorLife::Unloaded;
        return false;
    }
    actor.PreparedDescription = Acore::StringFormat("position={}:{}:{};display={};scale={};reach={};leash={};{}",
        actor.SpawnPosition.GetPositionX(), actor.SpawnPosition.GetPositionY(), actor.SpawnPosition.GetPositionZ(),
        creature->GetDisplayId(), creature->GetObjectScale(), creature->GetCombatReach(), actor.PreparedVisual.MovementRadius,
        actor.IsBoss ? DescribePhasedEncounter(creature) : "generated trash");
    if (session.PreflightComplete)
        JournalActorPlan(session, actor, actor.PreparedDescription);
    creature->setActive(true);
    creature->UpdateObjectVisibility(true);
    return true;
}

void DungeonMasterMgr::ActivatePlannedActors(Session& session, InstanceMap* map)
{
    uint32 active = 0;
    uint32 pendingBosses = uint32(std::count_if(session.SpawnedCreatures.begin(), session.SpawnedCreatures.end(), [](auto const& actor)
    {
        return actor.IsBoss && !actor.IsDead && actor.Life != Expedition::ActorLife::DeadConfirmed
            && actor.Life != Expedition::ActorLife::Cleanup && actor.Life != Expedition::ActorLife::Despawned;
    }));
    for (auto& actor : session.SpawnedCreatures)
        if (Creature* creature = actor.Guid ? map->GetCreature(actor.Guid) : nullptr; creature && creature->IsAlive())
        {
            bool near = false;
            for (auto const& participant : session.Players)
                if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid); player
                    && Expedition::SameInstance(session.MapId, session.InstanceId, player->GetMapId(), player->GetInstanceId())
                    && player->GetDistance(creature) < 200)
                    near = true;

            if (!near && !creature->IsInCombat() && creature->GetHealth() == creature->GetMaxHealth())
            {
                actor.Life = Expedition::ActorLife::Unloaded;
                ForgetOwnedCreature(actor.Guid, session.InstanceId);
                creature->AI()->Reset();
                creature = map->GetCreature(actor.Guid);
                if (creature)
                    creature->DespawnOrUnsummon();

                actor.Guid.Clear();
            }
            else
            {
                ++active;
                if (actor.IsBoss && pendingBosses)
                    --pendingBosses;
            }
        }

    for (bool bossesFirst : {true, false})
    {
        for (auto& actor : session.SpawnedCreatures)
        {
            if (actor.IsBoss != bossesFirst || !Expedition::ActorActivationAllowed(actor.IsBoss,
                session.Rules.MaximumMobs, active, pendingBosses))
                continue;

            if (actor.Life != Expedition::ActorLife::Planned && actor.Life != Expedition::ActorLife::Unloaded)
                continue;

            if (GameTime::GetGameTime().count() < actor.NextActivationAttempt)
                continue;

            bool nearby = false;
            for (auto const& participant : session.Players)
                if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid); player && participant.ReturnAllowed
                    && Expedition::SameInstance(session.MapId, session.InstanceId, player->GetMapId(), player->GetInstanceId())
                    && player->GetPosition().GetExactDist(actor.SpawnPosition) < 120)
                    nearby = true;

            if (!nearby)
                continue;

            if (actor.IsBoss && IsExpeditionInstance(session.InstanceId) && !CanActivateGeneratedEncounter(map, actor.EncounterId))
                continue;

            if (SpawnPlannedActor(session, actor, map))
            {
                ++active;
                if (actor.IsBoss && pendingBosses)
                    --pendingBosses;
            }
            else if (actor.IsBoss)
            {
                // Never silently complete a shortened raid after failing a required arena.
                session.State = SessionState::Failed;
                session.EndTime = GameTime::GetGameTime().count();
                LOG_ERROR("module", "DungeonMaster: run {} cannot activate required encounter {}", session.RunId,
                    actor.EncounterId);
                return;
            }
            else
            {
                actor.NextActivationAttempt = GameTime::GetGameTime().count() + 15;
                if (++actor.ActivationFailures >= 3)
                {
                    actor.Life = Expedition::ActorLife::Despawned;
                    LOG_WARN("module", "DungeonMaster: run {} omitted non-rewarded unsafe trash actor {} entry {}",
                        session.RunId, actor.Identity.Actor, actor.Entry);
                }
            }
        }
    }
}

// Select a creature matching the theme
uint32 DungeonMasterMgr::SelectCreatureForTheme(Theme const* theme, bool isBoss, Session const* session,
    Expedition::RandomStream* random)
{
    if (!theme) return 0;


    std::set<uint32> types;
    bool anyType = false;
    for (uint32 t : theme->CreatureTypes)
    {
        if (t == uint32(-1)) anyType = true;
        else types.insert(t);
    }

    auto typeMatch = [&](uint32 cType) -> bool
    {
        return anyType || types.count(cType);
    };

    auto const& trashPool = session && session->ExpeditionRun
        && session->RunProfile.RunMode != Expedition::Mode::Party ? _raidTrashPool : _creaturesByType;
    std::vector<uint32> candidates;

    if (isBoss)
    {
        // --- Try themed elites first ---
        for (const auto& [type, vec] : _bossCreatures)
        {
            if (!typeMatch(type)) continue;
            for (const auto& e : vec)
                candidates.push_back(e.Entry);
        }

        // --- Fallback: promote themed trash to boss (stats will be scaled up) ---
        if (candidates.empty())
        {
            for (auto const& [type, vec] : trashPool)
            {
                if (!typeMatch(type)) continue;
                for (const auto& e : vec)
                    candidates.push_back(e.Entry);
            }
        }
    }
    else
    {
        // --- Themed trash ---
        for (auto const& [type, vec] : trashPool)
        {
            if (!typeMatch(type)) continue;
            for (const auto& e : vec)
                candidates.push_back(e.Entry);
        }
    }

    // Fallback: any type
    if (candidates.empty() && !anyType)
    {
        LOG_WARN("module", "DungeonMaster: No '{}' creatures found — falling back to any type.",
            theme->Name);

        if (isBoss)
        {
            for (const auto& [type, vec] : _bossCreatures)
                for (const auto& e : vec)
                    candidates.push_back(e.Entry);
        }

        if (candidates.empty())
        {
            for (auto const& [type, vec] : trashPool)
                for (const auto& e : vec)
                    candidates.push_back(e.Entry);
        }
    }

    // Avoid repeating recently selected trash entries when alternatives exist.
    if (!isBoss && session && session->Rules.RecentEntryLimit > 0
        && !session->RecentCreatureEntries.empty())
    {
        std::vector<uint32> filtered;
        filtered.reserve(candidates.size());
        for (uint32 entry : candidates)
            if (std::find(session->RecentCreatureEntries.begin(), session->RecentCreatureEntries.end(), entry)
                == session->RecentCreatureEntries.end())
                filtered.push_back(entry);
        if (!filtered.empty())
            candidates.swap(filtered);
    }

    if (!candidates.empty())
    {
        LOG_DEBUG("module", "DungeonMaster: {} candidates for theme '{}' (boss={})",
            candidates.size(), theme->Name, isBoss);
        std::sort(candidates.begin(), candidates.end());
        return candidates[random ? random->Next(uint32(candidates.size())) : session
            ? session->ContentRandom.Next(uint32(candidates.size())) : RandInt<size_t>(0, candidates.size() - 1)];
    }

    LOG_ERROR("module", "DungeonMaster: ZERO candidates for theme '{}' (boss={})",
        theme->Name, isBoss);
    return 0;
}


std::vector<uint32> DungeonMasterMgr::DungeonBossCandidates(Theme const* theme, Session const* session) const
{
    if (!theme)
        return {};

    bool anyType = std::find(theme->CreatureTypes.begin(), theme->CreatureTypes.end(), uint32(-1))
        != theme->CreatureTypes.end();
    auto matches = [&](uint32 type)
    {
        return anyType || std::find(theme->CreatureTypes.begin(), theme->CreatureTypes.end(), type)
            != theme->CreatureTypes.end();
    };
    std::vector<uint32> candidates;
    auto collect = [&](auto const& pool, bool themed)
    {
        for (auto const& [type, entries] : pool)
            if (!themed || matches(type))
                for (auto const& entry : entries)
                    candidates.push_back(entry.Entry);
    };
    bool raid = session && session->ExpeditionRun && session->RunProfile.RunMode != Expedition::Mode::Party;
    auto const& pool = raid ? _raidBossPool : _dungeonBossPool;
    collect(pool, true);
    if (candidates.empty())
        collect(pool, false);

    if (candidates.empty() && !raid)
    {
        collect(_bossCreatures, true);
        if (candidates.empty())
            collect(_creaturesByType, true);
        if (candidates.empty())
            collect(_bossCreatures, false);
        if (candidates.empty())
            collect(_creaturesByType, false);
    }
    std::sort(candidates.begin(), candidates.end());
    candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());
    return candidates;
}

uint32 DungeonMasterMgr::SelectDungeonBoss(Theme const* theme, Session const* session, Expedition::RandomStream* random)
{
    auto candidates = DungeonBossCandidates(theme, session);
    if (candidates.empty())
        return 0;

    return candidates[random ? random->Next(uint32(candidates.size())) : session
        ? session->ContentRandom.Next(uint32(candidates.size())) : RandInt<size_t>(0, candidates.size() - 1)];
}

// Death handling
void DungeonMasterMgr::HandleCreatureDeath(Creature* creature, Session* session)
{
    std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
    if (!creature || !session || !session->IsActive() || creature->IsAlive()
        || !Expedition::SameInstance(session->MapId, session->InstanceId,
            creature->GetMapId(), creature->GetInstanceId()))
        return;

    for (auto& actor : session->SpawnedCreatures)
    {
        if (actor.Guid != creature->GetGUID())
            continue;

        if (!Expedition::Owns(actor.Identity, session->RunId, creature->GetMapId(), creature->GetInstanceId())
            || !Expedition::Rewardable(actor.Identity.Role))
            return;

        if (actor.Life != Expedition::ActorLife::DeadConfirmed
            && !Expedition::ConfirmActorDeath(actor.Life, true, true))
            return;

        actor.IsDead = true;
        if (!actor.LootFilled)
        {
            actor.LootFilled = true;
            FillCreatureLoot(creature, session, actor.IsBoss);
        }
        if (actor.KillCredited)
            return;

        actor.KillCredited = true;
        if (actor.IsBoss)
        {
            ++session->BossesKilled;
            ++session->PendingRewardEvents;
            BeginEncounterRewards(*session, actor.EncounterId, actor.Identity.Actor, actor.Entry);
            SetGeneratedEncounterState(creature, actor.EncounterId, Expedition::EncounterStatus::Done);

            EarnEncounterRewards(*session, creature, actor.EncounterId, false);
            HandleBossDeath(session);
        }
        else
            ++session->MobsKilled;

        for (auto& participant : session->Players)
            if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid);
                player && participant.ReturnAllowed && Expedition::SameInstance(session->MapId, session->InstanceId,
                    player->GetMapId(), player->GetInstanceId()) && player->IsAtGroupRewardDistance(creature))
            {
                if (actor.IsBoss)
                    ++participant.BossesKilled;
                else
                    ++participant.MobsKilled;
            }

        if (session->TotalBosses && session->BossesKilled == session->TotalBosses)
        {
            // Eligibility and economic claims are captured at the final kill, before the exit countdown.
            EarnEncounterRewards(*session, creature, 0, true);
            session->State = SessionState::Completed;
            session->EndTime = GameTime::GetGameTime().count();
            JournalRunResult(*session);
            for (auto const& participant : session->Players)
                if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid))
                    ChatHandler(player->GetSession()).SendSysMessage(
                        "[Dungeon Master] Final boss defeated. Saving encounter and reward entitlements...");
        }
        if (actor.IsBoss)
            CommitEncounterRewards(session->TotalBosses && session->BossesKilled == session->TotalBosses);

        return;
    }
}

void DungeonMasterMgr::ConfirmEncounterRewards(uint64 runId, uint32 sessionId, uint32 encounter, bool completion)
{
    std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
    Session* session = GetSession(sessionId);
    if (!session || session->RunId != runId || !session->ConfirmedRewardEvents.insert(encounter).second)
        return;

    if (session->PendingRewardEvents)
        --session->PendingRewardEvents;

    if (completion)
        session->CompletionIntentCommitted = true;

    if (!session->CompletionConfirmed && Expedition::CanAdvanceFloor(session->IsComplete(),
        session->CompletionIntentCommitted, session->PendingRewardEvents))
    {
        session->CompletionConfirmed = true;
        session->CompletionConfirmedAt = GameTime::GetGameTime().count();
        if (session->RoguelikeRunId)
            sRoguelikeMgr->RecordCompletedFloor(session->RoguelikeRunId, *session);

        if (session->Rules.AnnounceCompletion)
            for (auto const& participant : session->Players)
                if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid))
                    ChatHandler(player->GetSession()).PSendSysMessage(
                        "[Dungeon Master] Expedition complete. Reward entitlements saved; eligible rewards will arrive by mail. Exit is scheduled in {} seconds; pending loot rolls may delay it.",
                        session->RoguelikeRunId ? session->Rules.RogueTransitionDelaySeconds : session->Rules.CompletionDelaySeconds);
    }
    else
        for (auto const& participant : session->Players)
            if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid))
                ChatHandler(player->GetSession()).SendSysMessage(
                    "[Dungeon Master] Encounter saved. Eligible reward entitlements are safely recorded.");

    if (!session->PendingRewardEvents && session->EndAfterRewards)
    {
        bool success = session->EndAfterRewardsSuccess;
        session->EndAfterRewards = false;
        EndSession(sessionId, success);
    }
}

void DungeonMasterMgr::OnOriginalGroupMemberRemoved(ObjectGuid group, ObjectGuid member)
{
    std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
    for (auto& [id, session] : _activeSessions)
        if (session.OriginalGroupGuid == group)
            if (auto* participant = session.GetPlayerData(member))
                participant->ReturnAllowed = false;
}
void DungeonMasterMgr::OnOriginalGroupLeaderChanged(ObjectGuid group, ObjectGuid leader)
{
    std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
    for (auto& [id, session] : _activeSessions)
        if (session.OriginalGroupGuid == group)
            if (auto* participant = session.GetPlayerData(leader); participant && participant->ReturnAllowed)
            {
                session.LeaderGuid = leader;
                if (session.RoguelikeRunId)
                    sRoguelikeMgr->OnFloorLeaderChanged(session.RoguelikeRunId, session.SessionId, leader);
            }
}

void DungeonMasterMgr::HandleBossDeath(Session* session)
{
    if (!session)
        return;

    for (auto const& participant : session->Players)
        if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid); player && player->GetSession())
            ChatHandler(player->GetSession()).PSendSysMessage("[Dungeon Master] Boss defeated: {}/{}. Saving encounter rewards...",
                session->BossesKilled, session->TotalBosses);
}

void DungeonMasterMgr::OnCreatureDeathHook(Creature*)
{
    // JustDied is inside Unit::Kill. Native death cleanup can still clear loot afterward.
    // The later OnUnitDeath hook owns the authoritative credit and generated corpse loot.
}

void DungeonMasterMgr::EarnEncounterRewards(Session& session, Creature* creature, uint32 encounter, bool completion)
{
    for (auto& participant : session.Players)
    {
        Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid);
        if (!participant.ReturnAllowed || !player || !Expedition::SameInstance(session.MapId, session.InstanceId,
                player->GetMapId(), player->GetInstanceId()) || !player->IsAtGroupRewardDistance(creature))
            continue;

        ScopedLootRandom rewardRandom(&session, 0x434f4d504c455445ULL ^ participant.PlayerGuid.GetRawValue()
            ^ (uint64(encounter) << 32));
        uint32 event = completion ? 0 : encounter;
        uint32 emblems = Expedition::EmblemCount(session.Rules.Emblems, session.EffectiveLevel,
            player->GetLevel(), participant.IsBot, completion);
        EarnReward(session, event, participant.PlayerGuid, RewardKind::Emblem,
            session.Rules.Emblems.Item, emblems, 0, session.Rules.Emblems.DailyCap);
        if (!completion)
            continue;

        participant.CompletionEligible = true;
        if (participant.IsBot)
            continue;
        uint8 rewardLevel = std::min(session.EffectiveLevel, player->GetLevel());
        if (session.RoguelikeRunId)
        {
            std::array<std::vector<uint32>, 3> choices;
            for (uint8 quality = 2; quality <= 4; ++quality)
                for (uint32 candidate = 0; candidate < 8; ++candidate)
                    if (uint32 entry = SelectRewardItem(rewardLevel, quality, player->getClass(), &session, player))
                        choices[quality - 2].push_back(entry);

            sRoguelikeMgr->RecordCompletedFloorRecipient(session.RoguelikeRunId,
                participant.PlayerGuid, rewardLevel, std::move(choices));
        }
        uint32 item = 0;
        uint8 desiredQuality = 4;
        if (!session.ExpeditionRun)
            desiredQuality = DrawLoot<uint32>(&session, 1, 100) <= session.Rules.CompletionEpicChance ? 4
                : DrawLoot<uint32>(&session, 1, 100) <= session.Rules.CompletionRareChance ? 3 : 2;

        if (DrawLoot<uint32>(&session, 1, 100) <= session.Rules.ItemChance)
            for (uint8 quality = desiredQuality; quality >= 2; --quality)
                if ((item = SelectRewardItem(rewardLevel, quality, player->getClass(), &session, player)))
                    break;

        EarnReward(session, 0, participant.PlayerGuid, RewardKind::CompletionEquipment, item, item ? 1 : 0);
        // GoldCap is the complete run's global budget, shared by corpse gold and personal completion.
        uint32 budget = session.RunProfile.GoldCap / 2;
        if (!session.ExpeditionRun)
        {
            double configured = (double(session.Rules.GoldBase) + double(session.MobsKilled) * session.Rules.GoldPerMob
                + double(session.BossesKilled) * session.Rules.GoldPerBoss) * session.Rules.LegacyRewardMultiplier;
            budget = uint32(std::clamp<double>(configured, 0, budget));
        }
        uint32 gold = budget / std::max<uint32>(1, session.RunSnapshot.Participants);
        EarnReward(session, 0, participant.PlayerGuid, RewardKind::CompletionGold, 0, 0, gold);
    }
}

void DungeonMasterMgr::HandlePlayerDeath(Player* player, Session* session)
{
    if (!player || !session) return;

    if (PlayerSessionData* pd = session->GetPlayerData(player->GetGUID()))
        ++pd->Deaths;

    if (session->Rules.RespawnAtStart)
    {
        player->SetFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW);
        player->RemoveFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_RELEASE_TIMER);
    }

    if (session->IsPartyWiped())
    {
        ++session->Wipes;

        if (session->ExpeditionRun && (!session->Rules.MaximumWipes || session->Wipes < session->Rules.MaximumWipes))
        {
            if (Map* map = sMapMgr->FindMap(session->MapId, session->InstanceId))
                for (auto const& actor : session->SpawnedCreatures)
                    if (Creature* creature = map->GetCreature(actor.Guid); creature && creature->IsAlive())
                        creature->AI()->EnterEvadeMode(CreatureAI::EVADE_REASON_OTHER);

            if (session->Rules.RespawnAtStart)
            for (auto const& data : session->Players)
                if (Player* member = ObjectAccessor::FindPlayer(data.PlayerGuid); member
                    && Expedition::SameInstance(session->MapId, session->InstanceId,
                        member->GetMapId(), member->GetInstanceId()))
                {
                    member->RemoveFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW);
                    member->ResurrectPlayer(1.0f);
                    member->SpawnCorpseBones();
                    member->TeleportTo(session->MapId, session->EntrancePos.GetPositionX(),
                        session->EntrancePos.GetPositionY(), session->EntrancePos.GetPositionZ(),
                        session->EntrancePos.GetOrientation());
                }
            return;
        }

        // --- Roguelike: delegate wipe handling to RoguelikeMgr ---
        if (session->RoguelikeRunId != 0)
        {
            session->State   = SessionState::Failed;
            session->EndTime = GameTime::GetGameTime().count();
            sRoguelikeMgr->OnPartyWipe(session->RoguelikeRunId);
            return;
        }

        session->State   = SessionState::Failed;
        session->EndTime = GameTime::GetGameTime().count();

        for (auto const& psd : session->Players)
        {
            Player* p = ObjectAccessor::FindPlayer(psd.PlayerGuid);
            if (!p) continue;
            p->RemoveFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW);
            if (!p->IsAlive()) { p->ResurrectPlayer(1.0f); p->SpawnCorpseBones(); }
            if (p->GetSession())
                ChatHandler(p->GetSession()).SendSysMessage(
                    "|cFFFF0000[Dungeon Master]|r Total party wipe! Challenge failed.");
            p->TeleportTo(psd.ReturnMapId, psd.ReturnPosition.GetPositionX(),
                psd.ReturnPosition.GetPositionY(), psd.ReturnPosition.GetPositionZ(),
                psd.ReturnPosition.GetOrientation());
        }
    }
    else
    {
        if (player->GetSession())
            ChatHandler(player->GetSession()).SendSysMessage(
                "|cFFFFFF00[Dungeon Master]|r You have fallen! "
                "You will be revived when your group leaves combat.");
    }
}

// Rewards
void DungeonMasterMgr::DistributeRoguelikeRewards(uint32 tier, uint64 rewardRunId, uint32 goldRemaining,
    std::vector<RoguelikePlayerData> const& participants)
{
    Session reward;
    reward.RunId = rewardRunId;
    reward.Seed = rewardRunId;
    uint32 recipients = uint32(std::count_if(participants.begin(), participants.end(),
        [](auto const& participant) { return participant.EarnedCompletion && !participant.IsBot; }));
    uint32 goldPerRecipient = goldRemaining / std::max<uint32>(1, recipients);
    for (auto const& participant : participants)
    {
        if (!participant.EarnedCompletion || participant.IsBot)
            continue;

        uint32 personalTier = std::min(tier, participant.LastCompletedTier);
        auto budget = Expedition::LegacyEndRewards(personalTier, participant.RewardLevel);
        Expedition::RandomStream random(rewardRunId, participant.PlayerGuid.GetCounter());
        uint32 slot = 0x80000000u;
        auto equipment = [&](uint8 quality)
        {
            while (quality > 2 && participant.RewardChoices[quality - 2].empty())
                --quality;

            auto const& choices = participant.RewardChoices[quality - 2];
            if (!choices.empty())
                EarnReward(reward, slot++, participant.PlayerGuid, RewardKind::RoguelikeEquipment,
                    choices[random.Next(uint32(choices.size()))], 1);
        };
        for (uint32 i = 0; i < budget.EpicItems; ++i)
            equipment(4);

        if (random.Next(100) < budget.BonusEpicChance)
            equipment(4);

        for (uint32 i = 0; i < budget.RareItems; ++i)
            equipment(3);

        for (uint32 i = 0; i < budget.UncommonItems; ++i)
            equipment(2);

        EarnReward(reward, 0, participant.PlayerGuid, RewardKind::RoguelikeGold, 0, 0, std::min(budget.Gold, goldPerRecipient));
    }
}

// Armor type by class
static uint8 GetMaxArmorSubclass(uint32 playerClass)
{
    switch (playerClass)
    {
        case 5: case 8: case 9:              return 1;  // cloth: Priest, Mage, Warlock
        case 4: case 11:                     return 2;  // leather: Rogue, Druid
        case 3: case 7:                      return 3;  // mail: Hunter, Shaman
        case 1: case 2: case 6:              return 4;  // plate: Warrior, Paladin, DK
        default:                             return 4;
    }
}

static uint32 GetClassBitmask(uint32 playerClass)
{
    if (playerClass == 0 || playerClass > 11) return 0x7FF;  // all classes
    return 1 << (playerClass - 1);
}

// Primary stat for class-based reward weighting
// Returns: ITEM_MOD_AGILITY(3), ITEM_MOD_STRENGTH(4), ITEM_MOD_INTELLECT(5)
static uint32 GetPrimaryStatForClass(uint32 playerClass)
{
    switch (playerClass)
    {
        case 1:  return 4;  // Warrior  -> STR
        case 2:  return 4;  // Paladin  -> STR
        case 3:  return 3;  // Hunter   -> AGI
        case 4:  return 3;  // Rogue    -> AGI
        case 5:  return 5;  // Priest   -> INT
        case 6:  return 4;  // DK       -> STR
        case 7:  return 5;  // Shaman   -> INT
        case 8:  return 5;  // Mage     -> INT
        case 9:  return 5;  // Warlock  -> INT
        case 11: return 3;  // Druid    -> AGI
        default: return 4;
    }
}

// Score item stat alignment with player class (0.0 = bad, 1.0 = perfect match)
static float ScoreItemForClass(uint32 itemEntry, uint32 playerClass)
{
    const ItemTemplate* proto = sObjectMgr->GetItemTemplate(itemEntry);
    if (!proto) return 0.0f;

    uint32 primaryStat = GetPrimaryStatForClass(playerClass);
    float totalStats = 0.0f;
    float primaryTotal = 0.0f;

    for (uint8 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
    {
        int32 val = proto->ItemStat[i].ItemStatValue;
        uint32 type = proto->ItemStat[i].ItemStatType;
        if (val <= 0) continue;

        totalStats += static_cast<float>(val);
        if (type == primaryStat)
            primaryTotal += static_cast<float>(val);
    }

    if (totalStats <= 0.0f) return 0.5f;  // No stats (trinket, etc.) = neutral
    return primaryTotal / totalStats;
}

uint32 DungeonMasterMgr::SelectRewardItem(uint8 level, uint8 quality, uint32 playerClass, Session const* session, Player const* recipient)
{
    uint8  maxArmor   = GetMaxArmorSubclass(playerClass);
    uint32 classMask  = GetClassBitmask(playerClass);

    // Try progressively wider level windows, but always prefer closer to player level
    struct { uint8 below; uint8 above; } windows[] = {
        { 3, 0 },    // strict: [level-3, level]
        { 8, 0 },    // medium: [level-8, level]
        { 15, 0 },   // wide: [level-15, level]
        { 25, 0 },   // very wide: [level-25, level]
        { 80, 0 },   // last resort: [1, level] (never items above player level)
    };

    for (const auto& win : windows)
    {
        std::vector<uint32> cands;
        uint8 lo = (level > win.below) ? (level - win.below) : 1;
        uint8 hi = level;  // Never give items above player level

        for (const auto& ri : _rewardItems)
        {
            auto prototype = sObjectMgr->GetItemTemplate(ri.Entry);
            if (!prototype || (recipient && (recipient->CanUseItem(prototype) != EQUIP_ERR_OK
                || (prototype->GetSkill() && !recipient->HasSkill(prototype->GetSkill()))
                || !Gear::IsUsefulEquipment(recipient, prototype))))
                continue;

            if (session && !Expedition::AllowsItem(
                session->LootLimits, level, ri.MinLevel, ri.ItemLevel))
                continue;

            // Quality filter
            if (ri.Quality != quality) continue;

            // Level filter: item RequiredLevel must be within window
            if (ri.MinLevel < lo || ri.MinLevel > hi) continue;

            // Class restriction: AllowableClass bitmask check
            if (ri.AllowableClass != -1 && !(ri.AllowableClass & classMask))
                continue;

            // Armor subclass: player can only wear their class's max armor or lower
            if (ri.Class == 4 && ri.SubClass > 0 && ri.SubClass <= 4)
            {
                if (ri.SubClass > maxArmor) continue;
            }

            cands.push_back(ri.Entry);
        }

        if (!cands.empty())
        {
            std::sort(cands.begin(), cands.end());
            LOG_INFO("module", "DungeonMaster: SelectRewardItem(level={}, quality={}, class={}) "
                "-> {} candidates in window [{}, {}]",
                level, quality, playerClass, cands.size(), lo, hi);

            // 75% chance: bias toward items with matching primary stat
            if (cands.size() > 3 && playerClass > 0 && DrawLoot<uint32>(session, 1, 100) <= 75)
            {
                std::vector<std::pair<uint32, float>> scored;
                scored.reserve(cands.size());
                for (uint32 entry : cands)
                    scored.push_back({entry, ScoreItemForClass(entry, playerClass)});

                std::sort(scored.begin(), scored.end(),
                    [](auto const& a, auto const& b)
                    { return a.second != b.second ? a.second > b.second : a.first < b.first; });

                // Pick from the top third (at least 3 items)
                size_t topN = std::max<size_t>(3, scored.size() / 3);
                return scored[DrawLoot<size_t>(session, 0, topN - 1)].first;
            }

            // 25% chance: purely random from valid pool
            return cands[DrawLoot<size_t>(session, 0, cands.size() - 1)];
        }
    }

    LOG_WARN("module", "DungeonMaster: SelectRewardItem(level={}, quality={}, class={}) "
        "-> NO candidates found in reward pool ({} items total)",
        level, quality, playerClass, _rewardItems.size());

    return 0;
}

uint32 DungeonMasterMgr::SelectLootItem(uint8 level, uint8 minQuality, uint8 maxQuality,
                                        bool equipmentOnly, uint32 playerClass, Session const* session)
{
    // Expected ItemLevel range for this level
    uint16 expectedMaxIlvl = static_cast<uint16>(level) * 2 + 10;

    uint8  maxArmor  = playerClass ? GetMaxArmorSubclass(playerClass) : 4;
    uint32 classMask = playerClass ? GetClassBitmask(playerClass) : 0x7FF;

    // Progressively widen level windows, always preferring items closer to player level
    struct { uint8 below; uint8 above; } windows[] = {
        { 3, 1 },   // strict: RequiredLevel in [level-3, level+1]
        { 5, 2 },   // medium
        { 8, 3 },   // wide
        { 15, 5 },  // very wide
        { 25, 8 },  // extremely wide (last resort)
    };

    for (const auto& win : windows)
    {
        uint8 lo = (level > win.below) ? (level - win.below) : 0;
        uint8 hi = std::min<uint16>(level + win.above, 83);

        std::vector<uint32> cands;
        for (const auto& li : _lootPool)
        {
            if (session && (li.ItemClass == 2 || li.ItemClass == 4)
                && !Expedition::AllowsItem(session->LootLimits, level, li.MinLevel, li.ItemLevel))
                continue;

            if (session && li.MinLevel > level)
                continue;

            if (li.Quality < minQuality || li.Quality > maxQuality) continue;
            if (equipmentOnly && li.ItemClass != 2 && li.ItemClass != 4) continue;

            // Level filter for items with RequiredLevel > 0
            if (li.MinLevel > 0)
            {
                if (li.MinLevel < lo || li.MinLevel > hi) continue;
            }
            else
            {
                // RequiredLevel = 0: use ItemLevel as a sanity check
                if (li.ItemLevel > expectedMaxIlvl) continue;
            }

            // Class restriction for equipment items
            if (equipmentOnly || (li.ItemClass == 2 || li.ItemClass == 4))
            {
                // AllowableClass bitmask check
                if (li.AllowableClass != -1 && !(li.AllowableClass & classMask))
                    continue;

                // Armor subclass check (only for armor, not weapons)
                if (li.ItemClass == 4 && li.SubClass > 0 && li.SubClass <= 4)
                    if (li.SubClass > maxArmor) continue;
            }

            if (session && (li.ItemClass == 2 || li.ItemClass == 4))
            {
                auto prototype = sObjectMgr->GetItemTemplate(li.Entry);
                bool usable = false;
                for (auto const& participant : session->Players)
                    if (Player* member = ObjectAccessor::FindPlayer(participant.PlayerGuid); member && prototype
                        && member->CanUseItem(prototype) == EQUIP_ERR_OK
                        && (!prototype->GetSkill() || member->HasSkill(prototype->GetSkill()))
                        && ((prototype->Class != ITEM_CLASS_WEAPON && prototype->Class != ITEM_CLASS_ARMOR)
                            || Gear::IsUsefulEquipment(member, prototype)))
                        usable = true;

                if (!usable)
                    continue;
            }
            cands.push_back(li.Entry);
        }

        if (!cands.empty())
        {
            std::sort(cands.begin(), cands.end());
            LOG_INFO("module", "DungeonMaster: SelectLootItem(level={}, quality={}-{}, eqOnly={}, class={}) "
                "-> {} candidates in window [{}, {}]",
                level, minQuality, maxQuality, equipmentOnly, playerClass, cands.size(), lo, hi);

            // Bias equipment loot toward matching primary stat (75% chance)
            if (equipmentOnly && playerClass > 0 && cands.size() > 3
                && DrawLoot<uint32>(session, 1, 100) <= 75)
            {
                std::vector<std::pair<uint32, float>> scored;
                scored.reserve(cands.size());
                for (uint32 entry : cands)
                    scored.push_back({entry, ScoreItemForClass(entry, playerClass)});

                std::sort(scored.begin(), scored.end(),
                    [](auto const& a, auto const& b)
                    { return a.second != b.second ? a.second > b.second : a.first < b.first; });

                size_t topN = std::max<size_t>(3, scored.size() / 3);
                return scored[DrawLoot<size_t>(session, 0, topN - 1)].first;
            }

            return cands[DrawLoot<size_t>(session, 0, cands.size() - 1)];
        }
    }

    LOG_WARN("module", "DungeonMaster: SelectLootItem(level={}, quality={}-{}, eqOnly={}, class={}) "
        "-> NO candidates found in loot pool ({} items total)",
        level, minQuality, maxQuality, equipmentOnly, playerClass, _lootPool.size());

    return 0;
}


void DungeonMasterMgr::FillCreatureLoot(Creature* creature, Session* session, bool isBoss)
{
    if (!creature || !session) return;

    auto actor = std::find_if(session->SpawnedCreatures.begin(), session->SpawnedCreatures.end(),
        [creature](auto const& value) { return value.Guid == creature->GetGUID(); });
    if (actor == session->SpawnedCreatures.end() || !Expedition::Rewardable(actor->Identity.Role)
        || !Expedition::Owns(actor->Identity, session->RunId, creature->GetMapId(), creature->GetInstanceId()))
        return;

    ScopedLootRandom corpseRandom(session, 0x434f525053454c54ULL ^ actor->Identity.Actor);
    Loot& loot = creature->loot;
    loot.clear();
    // Native empty-loot handling runs before this post-death hook and can shorten decay.
    creature->SetCorpseRemoveTime(600);
    creature->RemoveUnitFlag(UNIT_FLAG_SKINNABLE);

    uint8 level = session->EffectiveLevel;

    // Pick a random party member's class for loot filtering
    uint32 lootClass = 0;
    if (!session->Players.empty())
    {
        // Try to pick a random alive player's class
        std::vector<uint32> classes;
        for (const auto& pd : session->Players)
        {
            Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
            if (p && p->IsAlive())
                classes.push_back(p->getClass());
        }
        if (classes.empty())
        {
            // All dead? Just pick from any player
            for (const auto& pd : session->Players)
            {
                Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
                if (p) { classes.push_back(p->getClass()); break; }
            }
        }
        if (!classes.empty())
            lootClass = classes[DrawLoot<size_t>(session, 0, classes.size() - 1)];
    }

    // Gold drop
    uint32 baseGold = isBoss ? (level * 2000u) : (level * 200u);
    loot.gold = std::max(500u, baseGold + DrawLoot<uint32>(session, 0, baseGold / 3));
    if (IsExpeditionInstance(session->InstanceId))
        loot.gold = std::min(loot.gold, session->RunProfile.GoldCap / 2
            / std::max(1u, session->TotalMobs + session->TotalBosses));

    // Item drops
    uint32 itemsAdded = 0;
    auto addItem = [&](uint8 minQ, uint8 maxQ, bool eqOnly) -> bool
    {
        uint32 entry = SelectLootItem(level, minQ, maxQ, eqOnly, eqOnly ? lootClass : 0, session);
        if (!entry)
        {
            LOG_WARN("module", "DungeonMaster: FillCreatureLoot failed to find item (level={}, quality={}-{}, eqOnly={}, class={})",
                level, minQ, maxQ, eqOnly, lootClass);
            return false;
        }

        LootStoreItem storeItem(entry, 0, 100.0f, false, 1, 0, 1, 1);
        loot.AddItem(storeItem);
        ++itemsAdded;
        LOG_INFO("module", "DungeonMaster: Added loot item {} (quality {}-{}) to {} (boss={})",
            entry, minQ, maxQ, creature->GetName(), isBoss);
        return true;
    };

    if (isBoss && session->ExpeditionRun)
    {
        for (uint32 i = 0; i < session->RunProfile.BossDrops; ++i)
            addItem(2, 4, true);
    }
    else if (isBoss)
    {
        // Boss: 2 guaranteed rare (blue) equipment pieces
        if (!addItem(3, 3, true))
            addItem(2, 3, true);   // fallback to green/blue if no rare at this level
        if (!addItem(3, 3, true))
            addItem(2, 3, true);
    }
    else
    {
        bool isElite = false;
        bool isRare  = false;
        for (const auto& sc : session->SpawnedCreatures)
        {
            if (sc.Guid == creature->GetGUID())
            {
                isElite = sc.IsElite;
                isRare  = sc.IsRare;
                break;
            }
        }

        if (isRare)
        {
            // Rare spawn: guaranteed blue equipment piece
            if (!addItem(3, 3, true))
                addItem(2, 3, true);
        }
        else if (isElite)
        {
            // Elite: 40% chance of green equipment
            if (DrawLoot<uint32>(session, 1, 100) <= 40)
            {
                if (!addItem(2, 2, true))
                    addItem(2, 2, false);
            }
        }
        else
        {
            // Trash: 15% grey/white junk, 3% green equipment
            if (DrawLoot<uint32>(session, 1, 100) <= 15)
                addItem(0, 1, false);
            if (DrawLoot<uint32>(session, 1, 100) <= 3)
                addItem(2, 2, true);
        }
    }

    // Ensure lootable flag is set (critical for boss loot)
    creature->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);

    // --- Group Loot Support (Need/Greed) ---
    // If the killing player is in a group with Group Loot or Need Before Greed,
    // trigger the group's loot distribution system for qualifying items.
    loot.loot_type = LOOT_CORPSE;
    Player* looter = nullptr;
    Group*  group  = nullptr;
    loot.sourceWorldObjectGUID = creature->GetGUID();
    for (auto const& participant : session->Players)
    {
        Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid);
        if (!player || !participant.ReturnAllowed || !Expedition::SameInstance(session->MapId, session->InstanceId,
            player->GetMapId(), player->GetInstanceId()) || !player->IsAtLootRewardDistance(creature))
            continue;

        loot.FillNotNormalLootFor(player);
        if (!looter)
        {
            looter = player;
            group = player->GetGroup();
        }
    }
    if (looter)
    {
        loot.lootOwnerGUID = looter->GetGUID();
        loot.roundRobinPlayer = looter->GetGUID();
    }

    if (group && looter)
    {
        // Set both individual and group loot recipient so the group's loot
        // distribution system (Need/Greed/Pass) is properly triggered.
        creature->SetLootRecipient(looter, true);

        // Mark items above the group's loot threshold for rolling;
        // items below threshold become free-for-all (direct loot)
        uint8 threshold = group->GetLootThreshold();
        for (auto& item : loot.items)
        {
            const ItemTemplate* proto = sObjectMgr->GetItemTemplate(item.itemid);
            if (!proto || proto->Quality < threshold)
                item.is_underthreshold = true;
        }

        // Trigger group loot distribution — sends Need/Greed/Pass rolls
        // to all eligible group members for qualifying items
        group->GroupLoot(&loot, creature);

        // Force dynamic flag update to all session players so they see the lootable corpse
        for (const auto& pd : session->Players)
        {
            Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
            if (p && p->IsInWorld() && Expedition::SameInstance(session->MapId, session->InstanceId,
                p->GetMapId(), p->GetInstanceId()))
                creature->SendUpdateToPlayer(p);
        }

        LOG_INFO("module", "DungeonMaster: Group loot triggered for {} — {} items, "
            "lootMethod={}, threshold={}, groupSize={}",
            creature->GetName(), loot.items.size(),
            static_cast<int>(group->GetLootMethod()), threshold, group->GetMembersCount());
    }
    else if (looter)
    {
        creature->SetLootRecipient(looter);
    }

    LOG_INFO("module", "DungeonMaster: FillCreatureLoot complete for {} (GUID: {}, Boss: {}, Level: {}, Gold: {}, Items: {})",
        creature->GetName(), creature->GetGUID().GetCounter(), isBoss, level, loot.gold, itemsAdded);
}

bool DungeonMasterMgr::HasPendingLootRolls(Session const& session) const
{
    if (Map* map = sMapMgr->FindMap(session.MapId, session.InstanceId))
        for (auto const& actor : session.SpawnedCreatures)
            if (Creature* corpse = actor.Guid ? map->GetCreature(actor.Guid) : nullptr; corpse && !corpse->IsAlive())
                for (auto const& item : corpse->loot.items)
                    if (item.is_blocked)
                        return true;

    return false;
}

void DungeonMasterMgr::ResolveLootRollTimeout(Session const& session)
{
    if (Map* map = sMapMgr->FindMap(session.MapId, session.InstanceId))
        for (auto const& actor : session.SpawnedCreatures)
            if (Creature* corpse = actor.Guid ? map->GetCreature(actor.Guid) : nullptr; corpse && !corpse->IsAlive())
            {
                if (Group* group = sGroupMgr->GetGroupByGUID(corpse->lootingGroupLowGUID))
                    group->EndRoll(&corpse->loot);
                else
                    for (auto& item : corpse->loot.items)
                        item.is_blocked = false;
            }
}

// Session end / cleanup
void DungeonMasterMgr::EndSession(uint32 sessionId, bool success)
{
    // Check if roguelike session
    uint32 roguelikeRunId = 0;
    {
        std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
        auto it = _activeSessions.find(sessionId);
        if (it == _activeSessions.end()) return;

        Session& s = it->second;
        if (s.PendingRewardEvents)
        {
            s.EndAfterRewards = true;
            s.EndAfterRewardsSuccess = success || s.IsComplete();
            if (Map* map = sMapMgr->FindMap(s.MapId, s.InstanceId))
                for (auto const& actor : s.SpawnedCreatures)
                    if (Creature* creature = actor.Guid ? map->GetCreature(actor.Guid) : nullptr;
                        creature && creature->IsAlive())
                    {
                        creature->AI()->EnterEvadeMode(CreatureAI::EVADE_REASON_OTHER);
                        creature = map->GetCreature(actor.Guid);
                        if (creature)
                        {
                            creature->SetReactState(REACT_PASSIVE);
                            creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                        }
                    }
            return;
        }
        if (s.EndAfterLoot && !HasPendingLootRolls(s))
        {
            success = s.EndAfterLootSuccess;
            s.EndAfterLoot = false;
            s.State = success ? SessionState::Completed : SessionState::Abandoned;
        }
        if (HasPendingLootRolls(s))
        {
            if (!s.EndAfterLoot)
            {
                s.EndAfterLootSuccess = success || s.IsComplete();
                s.EndAfterLoot = true;
                s.EndAfterLootAt = GameTime::GetGameTime().count();
                s.State = SessionState::Completed;
                if (Map* map = sMapMgr->FindMap(s.MapId, s.InstanceId))
                    for (auto const& actor : s.SpawnedCreatures)
                        if (Creature* creature = actor.Guid ? map->GetCreature(actor.Guid) : nullptr;
                            creature && creature->IsAlive())
                        {
                            creature->AI()->EnterEvadeMode(CreatureAI::EVADE_REASON_OTHER);
                            creature = map->GetCreature(actor.Guid);
                            if (creature)
                            {
                                creature->SetReactState(REACT_PASSIVE);
                                creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                            }
                        }
            }
            return;
        }
        roguelikeRunId = s.RoguelikeRunId;

    } // lock released

    if (roguelikeRunId != 0)
    {
        sRoguelikeMgr->EndRun(roguelikeRunId, false);
        return;
    }

    // --- Normal (non-roguelike) session ---
    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
    auto it = _activeSessions.find(sessionId);
    if (it == _activeSessions.end()) return;

    Session& s = it->second;

    LOG_INFO("module", "DungeonMaster: EndSession {} — success={}, state={}, players={}",
        sessionId, success, static_cast<int>(s.State), s.Players.size());

    for (const auto& pd : s.Players)
        if (Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid))
            if (p->GetSession())
                ChatHandler(p->GetSession()).SendSysMessage(
                    success ? "|cFF00FF00[Dungeon Master]|r Challenge complete! Distributing rewards..."
                            : "|cFFFF0000[Dungeon Master]|r Challenge ended. Previously confirmed rewards are retained.");

    JournalRunEnd(s, success);
    UpdatePlayerStatsFromSession(s, success);
    if (success && s.State == SessionState::Completed)
    {
        if (s.ExpeditionRun)
            JournalRunResult(s);
        else
            SaveLeaderboardEntry(s);
    }

    TeleportPartyOut(&s);

    // Save instance ID before cleanup
    uint32 savedInstanceId = s.InstanceId;
    ReleaseExpeditionBinds(s);
    CleanupSession(s);

    for (const auto& pd : s.Players)
        SetCooldown(pd.PlayerGuid, s.Rules.CooldownSeconds);

    if (savedInstanceId != 0)
        _instanceToSession.erase(savedInstanceId);
    for (const auto& pd : s.Players)
        _playerToSession.erase(pd.PlayerGuid);

    _activeSessions.erase(it);
}

void DungeonMasterMgr::AbandonSession(uint32 id) { EndSession(id, false); }


void DungeonMasterMgr::CleanupRoguelikeSession(uint32 sessionId, bool success)
{
    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
    auto it = _activeSessions.find(sessionId);
    if (it == _activeSessions.end()) return;

    Session& s = it->second;
    if (s.PendingRewardEvents)
    {
        s.EndAfterRewards = true;
        s.EndAfterRewardsSuccess = success;
        return;
    }

    JournalRunEnd(s, success);
    UpdatePlayerStatsFromSession(s, success);
    if (success && s.State == SessionState::Completed)
        SaveLeaderboardEntry(s);


    uint32 savedInstanceId = s.InstanceId;
    ReleaseExpeditionBinds(s);
    CleanupSession(s);

    // Clean up mappings (no teleport/cooldowns for roguelike)
    if (savedInstanceId != 0)
        _instanceToSession.erase(savedInstanceId);
    for (const auto& pd : s.Players)
        _playerToSession.erase(pd.PlayerGuid);

    _activeSessions.erase(it);

    LOG_DEBUG("module", "DungeonMaster: Roguelike session {} cleaned up (success={}).",
        sessionId, success);
}

void DungeonMasterMgr::CleanupSession(Session& s)
{
    ResetPitEnvironment(s.MapId, s.InstanceId);
    if (s.InstanceId && IsExpeditionInstance(s.InstanceId))
    {
        PublicEncounter::SetCustomEncounterMode(s.MapId, s.InstanceId, false);
        std::set<ObjectGuid> sources;
        for (auto const& actor : s.SpawnedCreatures)
            sources.insert(actor.Guid);

        for (auto const& participant : s.Players)
            if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid))
            {
                std::vector<std::pair<uint32, ObjectGuid>> remove;
                for (auto const& application : player->GetAppliedAuras())
                {
                    Aura const* aura = application.second->GetBase();
                    if (sources.count(aura->GetCasterGUID()))
                        remove.emplace_back(aura->GetId(), aura->GetCasterGUID());
                }
                for (auto const& aura : remove)
                    player->RemoveAura(aura.first, aura.second);
            }
        if (Map* map = sMapMgr->FindMap(s.MapId, s.InstanceId))
        {
            for (ObjectGuid guid : _instanceCreatureGuids[s.InstanceId])
                if (Creature* creature = map->GetCreature(guid); creature && creature->IsAlive())
                {
                    creature->AI()->Reset();
                    creature = map->GetCreature(guid);
                    if (creature)
                    {
                        creature->RemoveAllDynObjects();
                        creature->DespawnOrUnsummon();
                    }
                }
        }
        else
            ReleaseExpeditionInstance(s.InstanceId);

        _instanceCreatureGuids.erase(s.InstanceId);
    }

    // Release level ownership before the instance id is cleared, otherwise the
    // map grows for the lifetime of the process.
    if (s.InstanceId)
        ForgetOwnedCreaturesForInstance(s.InstanceId);

    s.InstanceId = 0;
}

// ---------------------------------------------------------------------------
// Creature level ownership
//
// Cheap global gate so the AllCreatureScript hooks cost nothing on a server with
// no active Dungeon Master session.
// ---------------------------------------------------------------------------
static std::atomic<uint32> g_dmOwnedCount{0};

bool DungeonMasterMgr::HasOwnedCreatures()
{
    return g_dmOwnedCount.load(std::memory_order_relaxed) != 0;
}

bool DungeonMasterMgr::RegisterEnvironmentCreature(Creature* creature, uint64 runId)
{
    if (!creature || !creature->GetGUID() || !creature->GetLevel() || !runId
        || !IsExpeditionInstance(creature->GetInstanceId()))
        return false;

    std::lock_guard<std::recursive_mutex> sessionLock(_sessionMutex);
    Session* session = GetSessionByInstance(creature->GetInstanceId());
    if (!session || session->RunId != runId || !Expedition::SameInstance(session->MapId, session->InstanceId,
        creature->GetMapId(), creature->GetInstanceId()))
        return false;

    std::lock_guard<std::mutex> ownedLock(_ownedMutex);
    auto key = std::make_pair(creature->GetInstanceId(), creature->GetGUID());
    auto found = _ownedCreatures.find(key);
    if (found != _ownedCreatures.end() && (found->second.Identity.Run != runId
        || found->second.Identity.Role != Expedition::ActorRole::Environment))
        return false;

    auto& owned = _ownedCreatures[key];
    if (!owned.Level)
    {
        g_dmOwnedCount.fetch_add(1, std::memory_order_relaxed);
        _instanceCreatureGuids[session->InstanceId].push_back(creature->GetGUID());
    }
    owned.Identity = {runId, session->MapId, session->InstanceId, uint32(creature->GetGUID().GetCounter()),
        0, Expedition::ActorRole::Environment};
    owned.Level = creature->GetLevel();
    owned.MaxHealth = creature->GetMaxHealth();
    owned.Visual = {}; // Environmental helpers never enter model or combat-stat normalization.
    return true;
}

void DungeonMasterMgr::RegisterOwnedCreature(ObjectGuid guid, uint8 level, uint32 maxHealth, uint32 instanceId)
{
    if (!guid || !level)
        return;

    Expedition::ActorIdentity identity;
    if (Session* session = GetSessionByInstance(instanceId))
    {
        identity = {session->RunId, session->MapId, instanceId, uint32(guid.GetCounter()), 0,
            Expedition::ActorRole::Add};
        for (auto const& actor : session->SpawnedCreatures)
            if (actor.Guid == guid)
                identity = actor.Identity;
    }
    std::lock_guard<std::mutex> lock(_ownedMutex);

    OwnedCreature& oc = _ownedCreatures[{instanceId, guid}];
    if (oc.Level == 0)
        g_dmOwnedCount.fetch_add(1, std::memory_order_relaxed);

    oc.Identity = identity;
    oc.Level      = level;
    oc.MaxHealth  = maxHealth;
}

bool DungeonMasterMgr::GetOwnedIdentity(ObjectGuid guid, uint32 instanceId, Expedition::ActorIdentity& identity) const
{
    std::lock_guard<std::mutex> guard(_ownedMutex);
    auto found = _ownedCreatures.find({instanceId, guid});
    if (found == _ownedCreatures.end())
        return false;

    identity = found->second.Identity;
    return true;
}

bool DungeonMasterMgr::GetOwnedCreature(ObjectGuid guid, uint32 instanceId, uint8& level, uint32& maxHealth) const
{
    std::lock_guard<std::mutex> lock(_ownedMutex);

    auto it = _ownedCreatures.find({instanceId, guid});
    if (it == _ownedCreatures.end())
        return false;

    level     = it->second.Level;
    maxHealth = it->second.MaxHealth;
    return true;
}

void DungeonMasterMgr::SetOwnedVisual(ObjectGuid guid, uint32 instanceId, Expedition::VisualScaleLimit visual)
{
    std::lock_guard<std::mutex> guard(_ownedMutex);
    auto found = _ownedCreatures.find({instanceId, guid});
    if (found != _ownedCreatures.end())
        found->second.Visual = visual;
}

bool DungeonMasterMgr::GetOwnedVisual(ObjectGuid guid, uint32 instanceId, Expedition::VisualScaleLimit& visual) const
{
    std::lock_guard<std::mutex> guard(_ownedMutex);
    auto found = _ownedCreatures.find({instanceId, guid});
    if (found == _ownedCreatures.end() || !found->second.Visual.DisplayId)
        return false;

    visual = found->second.Visual;
    return true;
}

void DungeonMasterMgr::ForgetOwnedCreature(ObjectGuid guid, uint32 instanceId)
{
    std::lock_guard<std::mutex> lock(_ownedMutex);

    if (_ownedCreatures.erase({instanceId, guid}))
        g_dmOwnedCount.fetch_sub(1, std::memory_order_relaxed);
}

void DungeonMasterMgr::ForgetOwnedCreaturesForInstance(uint32 instanceId)
{
    if (!instanceId)
        return;

    std::lock_guard<std::mutex> lock(_ownedMutex);

    for (auto it = _ownedCreatures.begin(); it != _ownedCreatures.end(); )
    {
        if (it->first.first == instanceId)
        {
            it = _ownedCreatures.erase(it);
            g_dmOwnedCount.fetch_sub(1, std::memory_order_relaxed);
        }
        else
            ++it;
    }
}

// Scale an add summoned by a Dungeon Master creature. SelectCreatureForTheme()
// matches on creature type only and no summon hook was installed, so an add
// would otherwise enter the instance at its own template level — e.g. a level-69
// Fel Imp inside a level-25 run, which the client marks with a skull.
bool DungeonMasterMgr::ScaleSummonedCreature(Creature* creature, Session* session, uint64 visualSeed)
{
    if (!creature || !session || !Expedition::SameInstance(session->MapId, session->InstanceId,
        creature->GetMapId(), creature->GetInstanceId()) || !HasUsableGeneratedModel(creature->GetCreatureTemplate()->Entry))
    {
        if (creature)
            creature->DespawnOrUnsummon(1ms);

        return false;
    }
    Map* map = creature->GetMap();
    ObjectGuid guid = creature->GetGUID();
    uint32 sessionId = session->SessionId;
    uint64 runId = session->RunId;
    creature = NormalizeGeneratedCombatActor(creature);
    session = GetSession(sessionId);
    if (!creature || !session || session->RunId != runId)
        return false;
    creature->RemoveAllAuras();
    session = GetSession(sessionId);
    creature = map->GetCreature(guid);
    if (!creature || !session || session->RunId != runId)
        return false;

    if (!ChooseGeneratedDisplay(creature, *session, visualSeed ? visualSeed : creature->GetEntry()))
    {
        creature->DespawnOrUnsummon(1ms);
        return false;
    }
    uint8 level = session->EffectiveLevel;
    creature->SetLevel(level);
    auto stats = GetBaseStatsForLevel(session->Rules.Scaling.CanonicalUnitClass, level);
    if (!stats)
        return false;

    auto base = Expedition::TargetLevelBaseStats(level, stats->ExpansionHealth, stats->ExpansionDamage,
        float(stats->AttackPower), stats->BaseArmor, session->Rules.Scaling.ExpansionTransitionLevels);
    auto budget = Expedition::BuildActorBudget(level, base,
        CalculateHealthMultiplier(session), CalculateDamageMultiplier(session),
        session->Rules.Scaling.BaseArmorMultiplier);
    if (!base.Available || !budget.Valid)
        return false;

    uint32 health = budget.Health;
    SetGeneratedVitalStats(creature, health, budget.Armor);
    SetGeneratedWeaponDamage(creature, budget.DamageMinimum, budget.DamageMaximum);
    for (uint8 school = SPELL_SCHOOL_HOLY; school < MAX_SPELL_SCHOOL; ++school)
        creature->SetResistance(SpellSchools(school), 0);

    RegisterOwnedCreature(guid, level, health, session->InstanceId);
    if (!FitGeneratedCreature(creature, false))
    {
        ForgetOwnedCreature(guid, session->InstanceId);
        creature->DespawnOrUnsummon(1ms);
        return false;
    }
    _instanceCreatureGuids[session->InstanceId].push_back(guid);
    return true;
}

// Cooldowns
bool DungeonMasterMgr::IsOnCooldown(ObjectGuid g) const
{
    std::lock_guard<std::mutex> lock(_cooldownMutex);
    auto it = _cooldowns.find(g);
    return it != _cooldowns.end()
        && GameTime::GetGameTime().count() < static_cast<time_t>(it->second);
}

void DungeonMasterMgr::SetCooldown(ObjectGuid g, std::optional<uint32> seconds)
{
    std::lock_guard<std::mutex> lock(_cooldownMutex);
    _cooldowns[g] = GameTime::GetGameTime().count() + seconds.value_or(sDMConfig->GetCooldownMinutes() * MINUTE);
    if (RewardServiceReady())
        CharacterDatabase.Execute("INSERT INTO dm_cooldowns (guid,expires_at) VALUES ({},{}) "
            "ON DUPLICATE KEY UPDATE expires_at=VALUES(expires_at)", g.GetCounter(), _cooldowns[g]);
}

void DungeonMasterMgr::ClearCooldown(ObjectGuid g)
{
    std::lock_guard<std::mutex> lock(_cooldownMutex);
    _cooldowns.erase(g);
    if (RewardServiceReady())
        CharacterDatabase.Execute("DELETE FROM dm_cooldowns WHERE guid={}", g.GetCounter());
}

uint32 DungeonMasterMgr::GetRemainingCooldown(ObjectGuid g) const
{
    std::lock_guard<std::mutex> lock(_cooldownMutex);
    auto it = _cooldowns.find(g);
    if (it == _cooldowns.end()) return 0;
    time_t now = GameTime::GetGameTime().count();
    return (now < static_cast<time_t>(it->second))
        ? static_cast<uint32>(it->second - now) : 0;
}

bool DungeonMasterMgr::CanCreateNewSession() const
{
    return _activeSessions.size() < sDMConfig->GetMaxConcurrentRuns();
}

// Player Statistics & Leaderboard

void DungeonMasterMgr::LoadAllPlayerStats()
{
    std::lock_guard<std::mutex> lock(_statsMutex);
    _playerStats.clear();

    QueryResult result = CharacterDatabase.Query(
        "SELECT guid, total_runs, completed_runs, failed_runs, "
        "total_mobs_killed, total_bosses_killed, total_deaths, fastest_clear "
        "FROM dm_player_stats");

    if (!result)
    {
        LOG_INFO("module", "DungeonMaster: No player stats found (table may be empty or missing).");
        return;
    }

    uint32 count = 0;
    do
    {
        Field* f = result->Fetch();
        uint32 guidLow = f[0].Get<uint32>();

        PlayerStats ps;
        ps.TotalRuns        = f[1].Get<uint32>();
        ps.CompletedRuns    = f[2].Get<uint32>();
        ps.FailedRuns       = f[3].Get<uint32>();
        ps.TotalMobsKilled  = f[4].Get<uint32>();
        ps.TotalBossesKilled = f[5].Get<uint32>();
        ps.TotalDeaths      = f[6].Get<uint32>();
        ps.FastestClear     = f[7].Get<uint32>();

        _playerStats[guidLow] = ps;
        ++count;
    } while (result->NextRow());

    LOG_INFO("module", "DungeonMaster: Loaded stats for {} players.", count);
}

PlayerStats DungeonMasterMgr::GetPlayerStats(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> lock(_statsMutex);
    uint32 guidLow = guid.GetCounter();
    auto it = _playerStats.find(guidLow);
    if (it != _playerStats.end())
        return it->second;
    return {};
}

void DungeonMasterMgr::SavePlayerStats(uint32 guidLow)
{
    PlayerStats ps;
    {
        std::lock_guard<std::mutex> lock(_statsMutex);
        auto it = _playerStats.find(guidLow);
        if (it == _playerStats.end()) return;
        ps = it->second;
    }

    char query[512];
    snprintf(query, sizeof(query),
        "REPLACE INTO dm_player_stats "
        "(guid, total_runs, completed_runs, failed_runs, "
        "total_mobs_killed, total_bosses_killed, total_deaths, fastest_clear) "
        "VALUES (%u, %u, %u, %u, %u, %u, %u, %u)",
        guidLow, ps.TotalRuns, ps.CompletedRuns, ps.FailedRuns,
        ps.TotalMobsKilled, ps.TotalBossesKilled, ps.TotalDeaths, ps.FastestClear);
    CharacterDatabase.Execute(query);
}

void DungeonMasterMgr::UpdatePlayerStatsFromSession(const Session& session, bool success)
{
    uint32 clearTime = 0;
    if (session.EndTime > session.StartTime)
        clearTime = static_cast<uint32>(session.EndTime - session.StartTime);
    else
        clearTime = static_cast<uint32>(GameTime::GetGameTime().count() - session.StartTime);

    for (const auto& pd : session.Players)
    {
        uint32 guidLow = pd.PlayerGuid.GetCounter();

        {
            std::lock_guard<std::mutex> lock(_statsMutex);
            auto& ps = _playerStats[guidLow];
            ps.TotalRuns++;
            if (success)
            {
                ps.CompletedRuns++;
                if (ps.FastestClear == 0 || clearTime < ps.FastestClear)
                    ps.FastestClear = clearTime;
            }
            else
                ps.FailedRuns++;

            ps.TotalMobsKilled   += pd.MobsKilled;
            ps.TotalBossesKilled += pd.BossesKilled;
            ps.TotalDeaths       += pd.Deaths;
        }

        SavePlayerStats(guidLow);
    }
}

void DungeonMasterMgr::SaveLeaderboardEntry(const Session& session)
{
    uint32 clearTime = 0;
    if (session.EndTime > session.StartTime)
        clearTime = static_cast<uint32>(session.EndTime - session.StartTime);
    else
        clearTime = static_cast<uint32>(GameTime::GetGameTime().count() - session.StartTime);

    if (clearTime == 0) return;

    std::string leaderName = "Unknown";
    if (Player* leader = ObjectAccessor::FindPlayer(session.LeaderGuid))
        leaderName = leader->GetName();

    uint8 partySize = static_cast<uint8>(session.Players.size());

    // Aggregate kills/deaths across all participants
    uint32 totalMobs = session.MobsKilled, totalBosses = session.BossesKilled, totalDeaths = 0;
    for (const auto& pd : session.Players)
    {
        totalDeaths += pd.Deaths;
    }

    std::string safeName = leaderName;
    size_t pos = 0;
    while ((pos = safeName.find('\'', pos)) != std::string::npos)
    {
        safeName.replace(pos, 1, "''");
        pos += 2;
    }

    char query[512];
    snprintf(query, sizeof(query),
        "INSERT INTO dm_leaderboard "
        "(guid, char_name, map_id, difficulty_id, clear_time, party_size, scaled, "
        "effective_level, mobs_killed, bosses_killed, deaths) "
        "VALUES (%u, '%s', %u, %u, %u, %u, %u, %u, %u, %u, %u)",
        session.LeaderGuid.GetCounter(), safeName.c_str(),
        session.MapId, session.DifficultyId, clearTime,
        partySize, session.ScaleToParty ? 1u : 0u,
        static_cast<uint32>(session.EffectiveLevel),
        totalMobs, totalBosses, totalDeaths);
    CharacterDatabase.Execute(query);
}

std::vector<LeaderboardEntry> DungeonMasterMgr::GetLeaderboard(
    uint32 mapId, uint32 difficultyId, uint32 limit) const
{
    std::vector<LeaderboardEntry> entries;

    char query[512];
    snprintf(query, sizeof(query),
        "SELECT id, guid, char_name, map_id, difficulty_id, clear_time, party_size, "
        "scaled, effective_level, mobs_killed, bosses_killed, deaths "
        "FROM dm_leaderboard "
        "WHERE map_id = %u AND difficulty_id = %u "
        "ORDER BY clear_time ASC LIMIT %u",
        mapId, difficultyId, limit);

    QueryResult result = CharacterDatabase.Query(query);

    if (!result) return entries;

    do
    {
        Field* f = result->Fetch();
        LeaderboardEntry e;
        e.Id             = f[0].Get<uint32>();
        e.Guid           = f[1].Get<uint32>();
        e.CharName       = f[2].Get<std::string>();
        e.MapId          = f[3].Get<uint32>();
        e.DifficultyId   = f[4].Get<uint32>();
        e.ClearTime      = f[5].Get<uint32>();
        e.PartySize      = f[6].Get<uint8>();
        e.Scaled         = f[7].Get<uint8>() != 0;
        e.EffectiveLevel = f[8].Get<uint8>();
        e.MobsKilled     = f[9].Get<uint32>();
        e.BossesKilled   = f[10].Get<uint32>();
        e.Deaths         = f[11].Get<uint32>();
        entries.push_back(e);
    } while (result->NextRow());

    return entries;
}

std::vector<LeaderboardEntry> DungeonMasterMgr::GetOverallLeaderboard(uint32 limit) const
{
    std::vector<LeaderboardEntry> entries;

    char query[512];
    snprintf(query, sizeof(query),
        "SELECT id, guid, char_name, map_id, difficulty_id, clear_time, party_size, "
        "scaled, effective_level, mobs_killed, bosses_killed, deaths "
        "FROM dm_leaderboard "
        "ORDER BY clear_time ASC LIMIT %u",
        limit);

    QueryResult result = CharacterDatabase.Query(query);

    if (!result) return entries;

    do
    {
        Field* f = result->Fetch();
        LeaderboardEntry e;
        e.Id             = f[0].Get<uint32>();
        e.Guid           = f[1].Get<uint32>();
        e.CharName       = f[2].Get<std::string>();
        e.MapId          = f[3].Get<uint32>();
        e.DifficultyId   = f[4].Get<uint32>();
        e.ClearTime      = f[5].Get<uint32>();
        e.PartySize      = f[6].Get<uint8>();
        e.Scaled         = f[7].Get<uint8>() != 0;
        e.EffectiveLevel = f[8].Get<uint8>();
        e.MobsKilled     = f[9].Get<uint32>();
        e.BossesKilled   = f[10].Get<uint32>();
        e.Deaths         = f[11].Get<uint32>();
        entries.push_back(e);
    } while (result->NextRow());

    return entries;
}

bool DungeonMasterMgr::HasFrozenScalingActors(Session const& session, ObjectGuid excluding) const
{
    Map* map = sMapMgr->FindMap(session.MapId, session.InstanceId);
    if (!map)
        return false;

    std::lock_guard<std::mutex> guard(_ownedMutex);
    for (auto const& [key, owned] : _ownedCreatures)
        if (owned.PullActive && owned.Identity.Run == session.RunId && key.second != excluding)
            if (Creature* creature = map->GetCreature(key.second);
                creature && creature->IsAlive() && creature->IsInCombat())
                return true;

    return false;
}

bool DungeonMasterMgr::HasActiveScalingPull(Session const& session) const
{
    Map* map = sMapMgr->FindMap(session.MapId, session.InstanceId);
    if (!map)
        return false;

    for (auto const& participant : session.Players)
        if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid);
            player && Expedition::SameInstance(session.MapId, session.InstanceId,
                player->GetMapId(), player->GetInstanceId())
                && player->IsInCombat())
            return true;

    for (auto const& actor : session.SpawnedCreatures)
        if (actor.PullActive)
            if (Creature* creature = map->GetCreature(actor.Guid);
                creature && creature->IsAlive() && creature->IsInCombat())
                return true;

    return false;
}

bool DungeonMasterMgr::RefreshScalingContext(Session& session, bool requireOnline, std::string& error)
{
    if (!Expedition::ValidateScalingSettings(session.RunProfile.Scaling))
    {
        error = "The combat scaling configuration is invalid.";
        return false;
    }
    std::vector<Gear::Assessment> gear;
    float levels = 0;
    float itemLevels = 0;
    uint8 minimumLevel = 80;
    uint8 maximumLevel = 1;
    bool sourceBacked = true;
    bool engaged = HasFrozenScalingActors(session);
    for (auto& participant : session.Players)
    {
        Gear::Assessment current;
        bool online = false;
        if (participant.ReturnAllowed)
            if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid))
            {
                online = true;
                current = Gear::AssessPlayerGear(player);
                participant.GearSourceBacked = current.Valid;
                if (!current.Valid && session.RunProfile.Scaling.Curve != Expedition::GearCurve::EffectivePower)
                {
                    current.Level = player->GetLevel();
                    current.Class = player->getClass();
                    current.RawAverageItemLevel = player->GetAverageItemLevelForDF();
                    current.Valid = current.Level && current.Level <= 80
                        && std::isfinite(current.RawAverageItemLevel) && current.RawAverageItemLevel >= 0;
                    current.OffensivePower = current.DurabilityPower = 1;
                    current.Readiness = 0;
                    if (current.Valid)
                        current.Fingerprint = Gear::MixFingerprint(player->GetGUID().GetRawValue(),
                            (uint64(current.Level) << 32) | uint64(current.RawAverageItemLevel * 1000));
                }
            }
        if (online && !current.Valid)
        {
            error = "A participant's equipped gear could not be verified: " + current.Failure;
            return false;
        }
        sourceBacked = sourceBacked && participant.GearSourceBacked;
        if (current.Valid && participant.GearHighWater.Valid
            && !Expedition::GearReferenceLevelAllowed(participant.GearHighWater.Level, current.Level))
        {
            error = "A participant's level decreased below the captured Dungeon Master reference.";
            return false;
        }
        if (engaged && current.Valid && participant.GearHighWater.Valid
            && current.Level > participant.GearHighWater.Level)
            current = participant.GearHighWater;

        if ((!current.Valid && requireOnline && participant.ReturnAllowed)
            || (!current.Valid && !participant.GearHighWater.Valid))
        {
            error = "Every enrolled member needs a valid equipment assessment: " + current.Failure;
            return false;
        }
        participant.GearHighWater = Expedition::MergeGearHighWater(participant.GearHighWater, current);
        if (session.RoguelikeRunId)
            participant.GearHighWater = sRoguelikeMgr->PreserveGearHighWater(session.RoguelikeRunId,
                participant.PlayerGuid, participant.GearHighWater);

        gear.push_back(participant.GearHighWater);
        levels += participant.GearHighWater.Level;
        itemLevels += participant.GearHighWater.RawAverageItemLevel;
        minimumLevel = std::min(minimumLevel, participant.GearHighWater.Level);
        maximumLevel = std::max(maximumLevel, participant.GearHighWater.Level);
        if (!engaged)
            participant.PullGear = participant.GearHighWater;
    }
    auto aggregate = Gear::Aggregate(gear);
    if (!aggregate.Valid || aggregate.Members != session.Players.size())
    {
        error = "The complete expedition equipment snapshot could not be verified.";
        return false;
    }
    auto& snapshot = session.RunSnapshot;
    snapshot.GearValid = sourceBacked;
    snapshot.AverageReadiness = aggregate.AverageReadiness;
    snapshot.MinimumReadiness = aggregate.MinimumReadiness;
    snapshot.OffensivePower = aggregate.OffensivePower;
    snapshot.DurabilityPower = aggregate.DurabilityPower;
    snapshot.GearFingerprint = aggregate.Fingerprint;
    snapshot.AverageItemLevel = itemLevels / aggregate.Members;
    snapshot.Participants = aggregate.Members;
    if (!engaged)
    {
        snapshot.AverageLevel = levels / aggregate.Members;
        snapshot.MinimumLevel = minimumLevel;
        snapshot.MaximumLevel = maximumLevel;
        session.EffectiveLevel = std::max(session.EffectiveLevel,
            uint8(std::clamp(std::round(snapshot.AverageLevel), 1.0f, 80.0f)));
    }
    auto context = Expedition::MakeScalingContext(session.RunProfile, snapshot, session.Scaling.Epoch);
    if (!context.Valid)
    {
        error = "The expedition combat budget could not be verified.";
        return false;
    }
    if (!session.Scaling.Valid || context.Fingerprint != session.Scaling.Fingerprint
        || context.Level != session.Scaling.Level)
        ++context.Epoch;

    session.Scaling = context;
    return true;
}

bool DungeonMasterMgr::PrepareActorPull(Creature* creature)
{
    if (!creature || !creature->IsAlive() || !IsExpeditionInstance(creature->GetInstanceId()))
        return false;

    std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
    Session* session = GetSessionByInstance(creature->GetInstanceId());
    Expedition::ActorIdentity identity;
    if (!session || !session->IsActive() || !Expedition::SameInstance(session->MapId, session->InstanceId,
        creature->GetMapId(), creature->GetInstanceId())
        || !GetOwnedIdentity(creature->GetGUID(), creature->GetInstanceId(), identity)
        || !Expedition::Owns(identity, session->RunId, creature->GetMapId(), creature->GetInstanceId())
        || identity.Role == Expedition::ActorRole::Environment)
        return false;

    SpawnedCreature* actor = nullptr;
    for (auto& candidate : session->SpawnedCreatures)
        if (candidate.Guid == creature->GetGUID())
        {
            actor = &candidate;
            break;
        }
    if (actor && actor->PullActive)
        return true;

    if (!actor)
    {
        std::lock_guard<std::mutex> ownedGuard(_ownedMutex);
        auto owned = _ownedCreatures.find({creature->GetInstanceId(), creature->GetGUID()});
        if (owned != _ownedCreatures.end() && owned->second.PullActive)
            return true;
    }
    bool firstActor = !HasFrozenScalingActors(*session, creature->GetGUID());
    std::string error;
    if (!RefreshScalingContext(*session, false, error))
        return false;

    if (firstActor)
        for (auto& participant : session->Players)
            participant.PullGear = participant.GearHighWater;

    SpawnedCreature transient;
    if (!actor)
    {
        transient.Entry = creature->GetEntry();
        transient.Level = session->EffectiveLevel;
        transient.Identity = identity;
        actor = &transient;
    }
    if (!ConfigureActorBudget(*session, *actor))
        return false;

    uint32 health = Expedition::RebudgetHealth(creature->GetHealth(), creature->GetMaxHealth(),
        actor->MaximumHealth, true);
    creature->SetLevel(actor->Level);
    SetGeneratedVitalStats(creature, actor->MaximumHealth, actor->Armor);
    creature->SetHealth(health);
    SetGeneratedWeaponDamage(creature, actor->DamageMinimum, actor->DamageMaximum);
    RegisterOwnedCreature(creature->GetGUID(), actor->Level, actor->MaximumHealth, session->InstanceId);
    actor->PullActive = true;
    actor->PullScaling = session->Scaling;
    actor->PullEpoch = ++session->PullSequence;
    LOG_INFO("module", "DungeonMaster: pull-budget version={} run={} actor={} encounter={} pullEpoch={} gearEpoch={} "
        "level={} healthGear={} damageGear={} maxHP={} health={} damage={}-{} fingerprint={}",
        actor->PullScaling.Version, session->RunId, identity.Actor, identity.Encounter, actor->PullEpoch,
        actor->PullScaling.Epoch, actor->Level, actor->PullScaling.HealthGear, actor->PullScaling.DamageGear,
        actor->MaximumHealth, creature->GetHealth(), actor->DamageMinimum, actor->DamageMaximum,
        actor->PullScaling.Fingerprint);
    {
        std::lock_guard<std::mutex> ownedGuard(_ownedMutex);
        auto owned = _ownedCreatures.find({creature->GetInstanceId(), creature->GetGUID()});
        if (owned != _ownedCreatures.end())
            owned->second.PullActive = true;
    }
    return true;
}

void DungeonMasterMgr::FinishActorPull(Creature* creature)
{
    if (!creature)
        return;

    std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
    Session* session = GetSessionByInstance(creature->GetInstanceId());
    if (!session || !Expedition::SameInstance(session->MapId, session->InstanceId,
        creature->GetMapId(), creature->GetInstanceId()))
        return;

    for (auto& actor : session->SpawnedCreatures)
        if (actor.Guid == creature->GetGUID())
        {
            actor.PullActive = false;
            break;
        }
    std::lock_guard<std::mutex> ownedGuard(_ownedMutex);
    auto owned = _ownedCreatures.find({creature->GetInstanceId(), creature->GetGUID()});
    if (owned != _ownedCreatures.end())
        owned->second.PullActive = false;
}

bool DungeonMasterMgr::RecoverActorHome(Creature* creature)
{
    if (!creature || !creature->IsSummon())
        return false;

    std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
    Session* session = GetSessionByInstance(creature->GetInstanceId());
    if (!session || !session->IsActive() || !Expedition::SameInstance(session->MapId, session->InstanceId,
        creature->GetMapId(), creature->GetInstanceId()))
        return false;

    ObjectGuid guid = creature->GetGUID();
    for (auto& actor : session->SpawnedCreatures)
        if (actor.Guid == guid && Expedition::Owns(actor.Identity, session->RunId,
            creature->GetMapId(), creature->GetInstanceId()) && !actor.IsDead)
        {
            actor.Life = Expedition::ActorLife::Unloaded;
            actor.PullActive = false;
            actor.Guid.Clear();
            ForgetOwnedCreature(guid, session->InstanceId);
            creature->DespawnOrUnsummon();
            return true;
        }

    return false;
}

bool DungeonMasterMgr::CanEquipDuringPull(Player* player, uint8 slot, Item const* replacement)
{
    if (!player)
        return true;

    std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
    Session* session = GetSessionByPlayer(player->GetGUID());
    auto participant = session ? session->GetPlayerData(player->GetGUID()) : nullptr;
    if (!participant || !Expedition::EquipmentGuardActive(session->Rules.Scaling.PreventCombatUpgrades,
        session->RunProfile.Scaling.Curve, HasActiveScalingPull(*session), participant->ReturnAllowed,
        Expedition::SameInstance(session->MapId, session->InstanceId, player->GetMapId(), player->GetInstanceId())))
        return true;

    if (!participant->PullGear.Valid)
        return false;

    bool allowed = false;
    if (session->RunProfile.Scaling.Curve == Expedition::GearCurve::ItemLevel)
    {
        auto proposed = Gear::AssessPlayerRawItemLevelWithReplacement(player, slot, replacement);
        allowed = proposed.Valid
            && proposed.RawAverageItemLevel <= participant->PullGear.RawAverageItemLevel + .0001f;
    }
    else
    {
        auto proposed = Gear::AssessPlayerGearWithReplacement(player, slot, replacement,
            participant->PullGear.CombatRole);
        allowed = proposed.Valid && Expedition::CombatUpgradeAllowed(proposed.OffensivePower,
            proposed.DurabilityPower, participant->PullGear.OffensivePower, participant->PullGear.DurabilityPower);
    }

    if (!allowed)
        ChatHandler(player->GetSession()).SendSysMessage(
            "This equipment upgrade exceeds the current Dungeon Master pull budget. Wait until combat ends.");

    return allowed;
}

uint32 DungeonMasterMgr::LimitSessionDamage(Unit* target, Unit* attacker, uint32 damage,
    bool percentHealth, bool finalDamage)
{
    Player* owner = target ? target->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!owner || !damage)
        return damage;

    std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
    Session* session = GetSessionByPlayer(owner->GetGUID());
    if (!session || !IsExpeditionInstance(session->InstanceId)
        || !Expedition::SameInstance(session->MapId, session->InstanceId, target->GetMapId(), target->GetInstanceId()))
        return damage;

    Expedition::ActorIdentity identity;
    if (attacker && GetOwnedIdentity(attacker->GetGUID(), attacker->GetInstanceId(), identity)
        && Expedition::Owns(identity, session->RunId, attacker->GetMapId(), attacker->GetInstanceId())
        && identity.Role != Expedition::ActorRole::Environment)
    {
        uint32 tier = std::min(2u, uint32(session->RunProfile.Difficulty));
        float cap = target->IsPlayer() ? session->Rules.Scaling.ActorHitPercent[tier]
            : std::min(session->Rules.Scaling.PetHitPercent, session->Rules.Scaling.ActorHitPercent[tier]);
        uint32 limited = Expedition::LimitActorHit(damage, target->GetMaxHealth(), cap, finalDamage);
        if (finalDamage && sDMConfig->IsDebugEnabled() && attacker->IsCreature())
        {
            auto actor = std::find_if(session->SpawnedCreatures.begin(), session->SpawnedCreatures.end(),
                [attacker](auto const& value) { return value.Guid == attacker->GetGUID(); });
            uint64 now = GetTimeMS().count();
            if (actor != session->SpawnedCreatures.end() && now >= actor->NextDamageTrace)
            {
                actor->NextDamageTrace = now + 5000;
                LOG_INFO("module", "DungeonMaster combat: run={} entry={} tier={} level={} attackMs={} "
                    "budget={:.1f}-{:.1f} mitigated={} applied={} targetHP={} targetArmor={}",
                    session->RunId, actor->Entry, tier, actor->Level, attacker->GetAttackTime(BASE_ATTACK),
                    actor->DamageMinimum, actor->DamageMaximum, damage, limited,
                    target->GetMaxHealth(), target->GetArmor());
            }
        }
        return limited;
    }
    if (attacker && attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
        return damage;

    auto const& settings = session->Rules.Scaling;
    uint32 tier = std::min(2u, uint32(session->RunProfile.Difficulty));
    float tierFactor = settings.EnvironmentTier[tier];
    float gearFactor = percentHealth ? 1 : session->Scaling.DamageGear;
    float floorFactor = session->RoguelikeRunId ? sRoguelikeMgr->GetTierDamageMultiplier(session->RoguelikeRunId) : 1;
    if (!finalDamage)
        return uint32(std::clamp<double>(damage * tierFactor * (percentHealth ? 1
            : GetEnvironmentalDamageScale(owner->GetGUID()) * gearFactor * floorFactor), 0, UINT32_MAX));

    // Final DealDamage hook sees armor, resist and critical outcomes. Only this
    // boundary consumes the shared hazard window; preliminary hooks never do.
    gearFactor = session->Scaling.DamageGear;
    float capFactor = tierFactor * std::clamp(std::pow(gearFactor, settings.EnvironmentGearExponent)
        * std::pow(floorFactor, settings.EnvironmentFloorExponent), .5f, settings.EnvironmentMaximumMultiplier);
    auto& window = session->HazardWindows[target->GetGUID()];
    return Expedition::LimitHazardDamage(damage, target->GetMaxHealth(), GetTimeMS().count(),
        std::min(.5f, settings.EnvironmentHitPercent * capFactor),
        std::min(.8f, settings.EnvironmentWindowPercent * capFactor), settings.EnvironmentWindowMs, window);
}

// Scaling multipliers
float DungeonMasterMgr::CalculateHealthMultiplier(Session const* session) const
{
    if (!session)
        return 1;

    float result = Expedition::HealthMultiplier(session->RunProfile, session->RunSnapshot);
    if (session->RoguelikeRunId)
        result *= sRoguelikeMgr->GetTierHealthMultiplier(session->RoguelikeRunId);

    return result;
}

float DungeonMasterMgr::CalculateDamageMultiplier(Session const* session) const
{
    if (!session)
        return 1;

    float result = Expedition::DamageMultiplier(session->RunProfile, session->RunSnapshot);
    if (session->RoguelikeRunId)
        result *= sRoguelikeMgr->GetTierDamageMultiplier(session->RoguelikeRunId);

    return result;
}

// Check if creature belongs to an active session
bool DungeonMasterMgr::IsSessionCreature(ObjectGuid playerGuid, ObjectGuid creatureGuid)
{
    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
    auto pit = _playerToSession.find(playerGuid);
    if (pit == _playerToSession.end())
        return false;

    auto sit = _activeSessions.find(pit->second);
    if (sit == _activeSessions.end())
        return false;

    return sit->second.IsSessionCreature(creatureGuid);
}

// Check if creature is a session boss
bool DungeonMasterMgr::IsSessionBoss(ObjectGuid playerGuid, ObjectGuid creatureGuid)
{
    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
    auto pit = _playerToSession.find(playerGuid);
    if (pit == _playerToSession.end())
        return false;

    auto sit = _activeSessions.find(pit->second);
    if (sit == _activeSessions.end())
        return false;

    for (const auto& sc : sit->second.SpawnedCreatures)
        if (sc.Guid == creatureGuid)
            return sc.IsBoss;

    return false;
}

// Compute damage scale for a session creature attacking a session player.
// Spell/ability damage is hard-coded in DBC at the boss's original design level.
// This returns a multiplier to bring that damage in line with the session's level.
float DungeonMasterMgr::GetSessionCreatureDamageScale(
    ObjectGuid playerGuid, ObjectGuid creatureGuid)
{
    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
    auto pit = _playerToSession.find(playerGuid);
    if (pit == _playerToSession.end())
        return 1.0f;

    auto sit = _activeSessions.find(pit->second);
    if (sit == _activeSessions.end())
        return 1.0f;

    const Session& session = sit->second;
    if (session.ExpeditionRun)
        return 1.0f;

    // Verify this creature belongs to the session
    bool isBoss = false;
    bool found  = false;
    for (const auto& sc : session.SpawnedCreatures)
    {
        if (sc.Guid == creatureGuid)
        {
            found  = true;
            isBoss = sc.IsBoss;
            break;
        }
    }
    if (!found)
        return 1.0f;

    // Trash mobs use our custom AI — melee is already scaled, no spells.
    if (!isBoss)
        return 1.0f;

    // For bosses: compare session target level to the boss's original template level.
    // Use creature_classlevelstats base damage ratio for accurate scaling.
    uint8 targetLevel = session.EffectiveLevel;

    // We need the creature's original template maxlevel.  Find a player reference
    // to resolve the creature GUID.
    Creature* creature = nullptr;
    for (const auto& pd : session.Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (p && p->IsInWorld())
        {
            creature = ObjectAccessor::GetCreature(*p, creatureGuid);
            if (creature) break;
        }
    }

    if (!creature)
        return 1.0f;

    uint8 templateLevel = creature->GetCreatureTemplate()->maxlevel;

    uint8 unitClass = creature->GetCreatureTemplate()->unit_class;
    auto targetStats = GetBaseStatsForLevel(unitClass, targetLevel);
    auto templateStats = GetBaseStatsForLevel(unitClass, templateLevel);
    // Phased mechanics already use the normalized generated weapon/stat budget.
    // Reapplying borrowed template level or solo scaling would reduce them twice.
    float scale = Expedition::SpellTemplateAdjustment(IsExpeditionInstance(session.InstanceId),
        targetLevel, templateLevel, targetStats ? targetStats->BaseDamage : 0,
        templateStats ? templateStats->BaseDamage : 0,
        session.Players.size() <= 1 ? session.Rules.SoloMultiplier : 1);
    return scale;
}

// Scale environmental damage to party level
float DungeonMasterMgr::GetEnvironmentalDamageScale(ObjectGuid playerGuid)
{
    std::lock_guard<std::recursive_mutex> lock(_sessionMutex);
    auto pit = _playerToSession.find(playerGuid);
    if (pit == _playerToSession.end())
        return 1.0f;

    auto sit = _activeSessions.find(pit->second);
    if (sit == _activeSessions.end())
        return 1.0f;

    const Session& session = sit->second;

    if (!session.ScaleToParty)
        return 1.0f;

    const DungeonInfo* dg = sDMConfig->GetDungeon(session.MapId);
    if (!dg)
        return 1.0f;

    uint8 dungeonLevel = dg->MaxLevel;
    uint8 partyLevel   = session.EffectiveLevel;

    if (partyLevel >= dungeonLevel)
        return 1.0f;

    float ratio = static_cast<float>(partyLevel) / static_cast<float>(dungeonLevel);
    float scale = std::pow(ratio, session.Rules.Scaling.EnvironmentLevelExponent);
    scale = std::max(scale, session.Rules.Scaling.EnvironmentMinimumLevelScale);

    return scale;
}

// Main update tick (1s interval)
void DungeonMasterMgr::Update(uint32 diff)
{
    _updateTimer += diff;
    if (_updateTimer < UPDATE_INTERVAL)
        return;
    _updateTimer = 0;

    std::vector<std::pair<uint32, bool>> toEnd;
    std::vector<std::pair<uint32, uint32>> roguelikeCompleted; // {runId, sessionId}

    {
        std::lock_guard<std::recursive_mutex> lock(_sessionMutex);

        for (auto& [sid, session] : _activeSessions)
        {
            if (session.PendingRewardEvents && (session.State == SessionState::Completed || session.EndAfterRewards))
                continue;

            if (session.EndAfterLoot)
            {
                if (GameTime::GetGameTime().count() - session.EndAfterLootAt >= 90)
                    ResolveLootRollTimeout(session);

                if (!HasPendingLootRolls(session))
                {
                    bool success = session.EndAfterLootSuccess;
                    session.EndAfterLoot = false;
                    session.State = success ? SessionState::Completed : SessionState::Abandoned;
                    toEnd.emplace_back(sid, success);
                }
                continue;
            }
            if (IsExpeditionInstance(session.InstanceId) && session.OriginalGroupGuid)
                for (auto& participant : session.Players)
                    if (Player* member = ObjectAccessor::FindPlayer(participant.PlayerGuid))
                    {
                        Group* group = member->GetGroup();
                        if (!group || group->GetGUID() != session.OriginalGroupGuid)
                            participant.ReturnAllowed = false;
                        else if (session.HasPlayer(group->GetLeaderGUID()))
                            session.LeaderGuid = group->GetLeaderGUID();
                    }

            if (session.IsActive() && !HasActiveScalingPull(session))
            {
                std::string scalingError;
                RefreshScalingContext(session, false, scalingError);
            }

            // ---- Poll creature deaths ----
            if (session.IsActive())
            {
                Player* ref = nullptr;
                for (const auto& pd : session.Players)
                {
                    Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
                    if (p && Expedition::SameInstance(session.MapId, session.InstanceId, p->GetMapId(), p->GetInstanceId())) { ref = p; break; }
                }

                if (ref)
                {
                    // ---- Ensure instance mapping is registered ----
                    if (session.InstanceId == 0)
                    {
                        Map* m2 = ref->GetMap();
                        if (m2 && m2->IsDungeon())
                        {
                            session.InstanceId = m2->ToInstanceMap()->GetInstanceId();
                        }
                    }
                    if (session.InstanceId != 0 &&
                        _instanceToSession.find(session.InstanceId) == _instanceToSession.end())
                    {
                        _instanceToSession[session.InstanceId] = session.SessionId;
                    }

                    // ---- Populate if not yet done ----
                    if (session.TotalMobs == 0 && session.TotalBosses == 0)
                    {
                        Map* m = ref->GetMap();
                        if (m && m->IsDungeon())
                        {
                            InstanceMap* inst = m->ToInstanceMap();
                            if (inst)
                            {
                                session.InstanceId = inst->GetInstanceId();
                                _instanceToSession[session.InstanceId] = session.SessionId;

                                for (const auto& pd2 : session.Players)
                                    if (Player* p2 = ObjectAccessor::FindPlayer(pd2.PlayerGuid))
                                        ChatHandler(p2->GetSession()).SendSysMessage(
                                            "|cFF00FF00[Dungeon Master]|r Preparing the challenge...");

                                PopulateDungeon(&session, inst);

                                LOG_INFO("module", "DungeonMaster: Session {} — populated (map {}, mobs={}, bosses={})",
                                    session.SessionId, session.MapId,
                                    session.TotalMobs, session.TotalBosses);

                                char buf[256];
                                snprintf(buf, sizeof(buf),
                                    "|cFF00FF00[Dungeon Master]|r |cFFFFFFFF%u|r enemies and "
                                    "|cFFFFFFFF%u|r boss(es) planned. Creature levels: "
                                    "|cFFFFFFFF%u-%u|r. Good luck!",
                                    session.TotalMobs, session.TotalBosses,
                                    session.LevelBandMin, session.LevelBandMax);
                                for (const auto& pd2 : session.Players)
                                    if (Player* p2 = ObjectAccessor::FindPlayer(pd2.PlayerGuid))
                                        ChatHandler(p2->GetSession()).SendSysMessage(buf);
                            }
                        }
                    }

                    // Build set of our known GUIDs for stray detection
                    std::set<ObjectGuid> ourGuids;
                    for (const auto& sc : session.SpawnedCreatures)
                        ourGuids.insert(sc.Guid);

                    for (auto& actor : session.SpawnedCreatures)
                    {
                        if (actor.IsDead && actor.LootFilled && actor.KillCredited)
                            continue;

                        Creature* creature = ref->GetMap()->GetCreature(actor.Guid);
                        if (!creature)
                        {
                            if (actor.Life == Expedition::ActorLife::Alive)
                                actor.Life = Expedition::ActorLife::Unloaded;
                            continue;
                        }
                        if (creature->IsAlive())
                        {
                            if (actor.Life == Expedition::ActorLife::Unloaded)
                                actor.Life = Expedition::ActorLife::Alive;
                            continue;
                        }
                        HandleCreatureDeath(creature, &session);
                    }

                    ActivatePlannedActors(session, ref->GetMap()->ToInstanceMap());

                    // ---- Sweep for stray creatures (script-spawned, respawned) ----
                    Map* m = ref->GetMap();
                    if (m && m->IsDungeon())
                    {
                        uint32 npcEntry = sDMConfig->GetNpcEntry();

                        // Collect matches first: DespawnOrUnsummon() mutates the map's
                        // creature-by-spawnId container, so we must not call it while
                        // still holding a live iterator over that same container
                        // (was causing use-after-free segfaults on the next iteration).
                        std::vector<Creature*> strays;
                        auto const& dbStore = static_cast<InstanceMap*>(m)->GetCreatureBySpawnIdStore();
                        for (auto const& pair : dbStore)
                        {
                            Creature* stray = pair.second;
                            if (stray && stray->IsInWorld() && stray->IsAlive()
                                && stray->GetEntry() != npcEntry
                                && !Expedition::IsEnvironmentHelper(session.MapId, stray->GetEntry())
                                && !stray->IsPet() && !stray->IsGuardian() && !stray->IsTotem()
                                && ourGuids.count(stray->GetGUID()) == 0)
                            {
                                strays.push_back(stray);
                            }
                        }

                        for (Creature* stray : strays)
                        {
                            stray->SetRespawnTime(7 * DAY);
                            stray->DespawnOrUnsummon();
                        }
                    }
                }

                // ---- Auto-rez when out of combat ----
                if (session.IsActive() && session.Rules.RespawnAtStart && !session.IsGroupInCombat())
                {
                    for (const auto& pd : session.Players)
                    {
                        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
                        if (p && !p->IsAlive() && Expedition::SameInstance(session.MapId, session.InstanceId, p->GetMapId(), p->GetInstanceId()))
                        {
                            p->RemoveFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW);
                            p->ResurrectPlayer(1.0f);
                            p->SpawnCorpseBones();
                            p->TeleportTo(session.MapId,
                                session.EntrancePos.GetPositionX(),
                                session.EntrancePos.GetPositionY(),
                                session.EntrancePos.GetPositionZ(),
                                session.EntrancePos.GetOrientation());
                            ChatHandler(p->GetSession()).SendSysMessage(
                                "|cFF00FF00[Dungeon Master]|r Revived at entrance. Get back in there!");
                        }
                    }
                }
            }

            // ---- Time limit ----
            if (session.TimeLimit > 0 && session.State == SessionState::InProgress)
            {
                uint64 elapsed = GameTime::GetGameTime().count() - session.StartTime;
                if (elapsed >= session.TimeLimit)
                {
                    session.State = SessionState::Failed;
                    toEnd.emplace_back(sid, false);
                    for (const auto& pd : session.Players)
                        if (Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid))
                            ChatHandler(p->GetSession()).SendSysMessage(
                                "|cFFFF0000[Dungeon Master]|r Time's up! Challenge failed.");
                    continue;
                }
            }

            // ---- Completed → teleport delay ----
            if (session.State == SessionState::Completed)
            {
                uint32 delay = (session.RoguelikeRunId != 0)
                    ? session.Rules.RogueTransitionDelaySeconds
                    : session.Rules.CompletionDelaySeconds;
                uint64 elapsed = GameTime::GetGameTime().count()
                    - (session.CompletionConfirmedAt ? session.CompletionConfirmedAt : session.EndTime);

                // ---- Roguelike countdown announcements ----
                if (session.RoguelikeRunId != 0 && elapsed < delay)
                {
                    uint32 remaining = static_cast<uint32>(delay - elapsed);
                    static const uint32 announceAt[] = {25, 20, 15, 10, 5, 4, 3, 2, 1};
                    for (uint32 sec : announceAt)
                    {
                        if (remaining == sec)
                        {
                            char cbuf[128];
                            snprintf(cbuf, sizeof(cbuf),
                                "|cFF00FFFF[Roguelike]|r Next dungeon in |cFFFFFFFF%u|r second%s...",
                                remaining, remaining != 1 ? "s" : "");
                            for (const auto& pd3 : session.Players)
                                if (Player* p3 = ObjectAccessor::FindPlayer(pd3.PlayerGuid))
                                    if (p3->GetSession())
                                        ChatHandler(p3->GetSession()).SendSysMessage(cbuf);
                            break;
                        }
                    }
                }

                if (elapsed >= std::max<uint32>(delay, 90) && HasPendingLootRolls(session))
                    ResolveLootRollTimeout(session);

                bool pendingRoll = HasPendingLootRolls(session);
                if (elapsed >= delay && !pendingRoll)
                {
                    if (session.RoguelikeRunId != 0)
                        roguelikeCompleted.push_back({session.RoguelikeRunId, sid});
                    else
                        toEnd.emplace_back(sid, true);
                    continue;
                }
            }

            // ---- Failed cleanup ----
            if (session.State == SessionState::Failed)
            {
                // Roguelike sessions: wipe is handled by RoguelikeMgr::OnPartyWipe
                if (session.RoguelikeRunId != 0)
                    continue;

                if (session.EndTime == 0)
                    session.EndTime = GameTime::GetGameTime().count();
                else if (GameTime::GetGameTime().count() - session.EndTime >= 2)
                {
                    toEnd.emplace_back(sid, false);
                    continue;
                }
            }

            // Temporary exits keep the same run alive for a bounded absence period.
            if (session.IsActive() && GameTime::GetGameTime().count() - session.StartTime >= 15)
            {
                bool anyone = false;
                for (auto const& pd : session.Players)
                    if (Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid); p
                        && Expedition::KeepsRunPresent({p->GetMapId(), p->GetInstanceId(), p->IsInWorld(),
                            pd.IsBot, pd.ReturnAllowed}, session.MapId, session.InstanceId))
                        anyone = true;

                uint64 now = GameTime::GetGameTime().count();
                if (anyone)
                    session.EmptySince = 0;
                else if (!session.EmptySince)
                    session.EmptySince = now;

                if (!anyone && Expedition::EmptyRunExpired(
                    now, session.EmptySince, session.Rules.EmptyGraceSeconds))
                {
                    session.State = SessionState::Abandoned;
                    toEnd.emplace_back(sid, false);
                }
            }
        }
    } // release lock

    for (const auto& [id, ok] : toEnd)
        EndSession(id, ok);

    // Process roguelike completions outside session lock
    for (const auto& [runId, sessId] : roguelikeCompleted)
        sRoguelikeMgr->OnDungeonCompleted(runId, sessId);


    {
        std::lock_guard<std::mutex> lock(_cooldownMutex);
        time_t now = GameTime::GetGameTime().count();
        for (auto it = _cooldowns.begin(); it != _cooldowns.end(); )
            (now >= static_cast<time_t>(it->second)) ? it = _cooldowns.erase(it) : ++it;
    }
}

std::string DungeonMasterMgr::GetSessionStatusString(const Session* s) const
{
    if (!s) return "No session";
    static const char* names[] = { "None","Preparing","InProgress","BossPhase","Completed","Failed","Abandoned" };
    char buf[256];
    snprintf(buf, sizeof(buf), "Session %u — %s, Mobs %u/%u, Bosses %u/%u, Band %u-%u",
        s->SessionId, s->PendingRewardEvents ? "Saving rewards"
            : s->EndAfterLoot ? "Ending (loot rolls)" : names[static_cast<int>(s->State)],
        s->MobsKilled, s->TotalMobs, s->BossesKilled, s->TotalBosses,
        s->LevelBandMin, s->LevelBandMax);
    return buf;
}

} // namespace DungeonMaster
