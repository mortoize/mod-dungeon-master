/* mod-dungeon-master — Generated actors and isolated instances, AGPL v3 */
#include "Creature.h"
#include "DBCStores.h"
#include "DMConfig.h"
#include "DMExpeditionRuntime.h"
#include "DungeonMasterMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "MapCollisionData.h"
#include "MapMgr.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <fstream>
#include <unordered_map>

namespace DungeonMaster
{
namespace
{
std::unordered_map<uint32, std::array<float, 2>> VisualBounds;

float Clearance(Creature* creature, float dx, float dy, float dz, float altitude = 0.3f)
{
    auto const& collision = creature->GetMap()->GetMapCollisionData();
    float x = creature->GetPositionX(), y = creature->GetPositionY(), z = creature->GetPositionZ() + altitude;
    float rx = x + dx, ry = y + dy, rz = z + dz;
    collision.GetStaticTree().GetObjectHitPos(x, y, z, rx, ry, rz, rx, ry, rz, -0.1f);
    collision.GetDynamicTree().GetObjectHitPos(creature->GetPhaseMask(), x, y, z, rx, ry, rz, rx, ry, rz, -0.1f);
    return std::sqrt((rx-x)*(rx-x) + (ry-y)*(ry-y) + (rz-z)*(rz-z));
}

float ArenaMovementRadius(Creature* creature)
{
    float height = creature->GetCollisionHeight(), width = creature->GetCollisionWidth();
    auto display = sCreatureDisplayInfoStore.LookupEntry(creature->GetDisplayId());
    auto model = display ? sCreatureModelDataStore.LookupEntry(display->ModelId) : nullptr;
    if (model)
        if (auto bounds = VisualBounds.find(display->ModelId); bounds != VisualBounds.end())
        {
            float factor = creature->GetObjectScale() * model->Scale * display->scale;
            height = std::max(height, bounds->second[0] * factor);
            width = std::max(width, bounds->second[1] * factor);
        }
    float distance = 30;
    for (uint32 i = 0; i < 16; ++i)
    {
        float angle = float(i) * float(M_PI) / 8;
        distance = std::min(distance, Clearance(creature, std::cos(angle) * 30,
            std::sin(angle) * 30, 0, height * 0.9f));
    }
    return std::clamp(distance * 0.8f - width * 0.5f, 0.1f, 25.0f);
}

class ExpeditionAddAI : public ScriptedAI
{
public:
    explicit ExpeditionAddAI(Creature* creature) : ScriptedAI(creature) { }
    void JustDied(Unit*) override { me->DespawnOrUnsummon(1ms); }
};

uint64 GeneratedBossSeed(Creature* creature, Session const& session)
{
    for (size_t i = 0; i < session.SpawnedCreatures.size(); ++i)
        if (session.SpawnedCreatures[i].Guid == creature->GetGUID())
            return session.Seed ^ i;

    return session.Seed ^ session.SpawnedCreatures.size();
}

class GeneratedBossAI : public ScriptedAI
{
public:
    GeneratedBossAI(Creature* creature, Session const& session)
        : ScriptedAI(creature), _summons(creature),
          _profile(Expedition::GenerateBossProfile(GeneratedBossSeed(creature, session),
              session.RunProfile.Difficulty, session.EffectiveLevel, session.RunProfile.RunMode,
              Clearance(creature, 0, 0, 14) > 10 && ArenaMovementRadius(creature) > 8)),
          _leash(ArenaMovementRadius(creature))
    {
    }

    void Reset() override
    {
        scheduler.CancelAll();
        _summons.DespawnAll();
        me->RemoveAllDynObjects();
        _phase = false;
        _moving = true;
        me->SetCombatMovement(true);
        me->setPowerType(POWER_MANA);
        me->SetMaxPower(POWER_MANA, 100000);
        me->SetPower(POWER_MANA, 100000);
        me->SetWanderDistance(0);
        me->SetDefaultMovementType(IDLE_MOTION_TYPE);
        me->RemoveAllAuras();
    }

    void AttackStart(Unit* target) override
    {
        if (!target)
            return;

        _moving = me->GetHomePosition().GetExactDist2d(target->GetPosition()) <= _leash;
        me->SetCombatMovement(_moving);
        ScriptedAI::AttackStart(target);
    }

    void JustEngagedWith(Unit*) override
    {
        scheduler.SetValidator([this] { return !me->HasUnitState(UNIT_STATE_CASTING); });
        uint32 delay = 3000;
        for (auto ability : _profile.Abilities)
        {
            scheduler.Schedule(std::chrono::milliseconds(delay), [this, ability](TaskContext context)
            {
                ExecuteAbility(ability);
                context.Repeat(std::chrono::milliseconds(_phase ? _profile.IntervalMs * 3 / 4 : _profile.IntervalMs));
            });
            delay += 2500;
        }
        scheduler.Schedule(1s, [this](TaskContext context)
        {
            Unit* victim = me->GetVictim();
            if (me->GetDistance(me->GetHomePosition()) > _leash
                || (victim && (!me->IsWithinLOSInMap(victim) || me->GetDistance(victim) > 35)))
            {
                EnterEvadeMode(EVADE_REASON_BOUNDARY);
                return;
            }
            context.Repeat(1s);
        });
        char const* natures[] = {"Flamebound guardian", "Frostbound guardian", "Shadowbound guardian"};
        me->Yell(natures[_profile.Archetype], LANG_UNIVERSAL);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        bool moving = me->GetHomePosition().GetExactDist2d(me->GetVictim()->GetPosition()) <= _leash;
        if (moving != _moving)
        {
            _moving = moving;
            me->SetCombatMovement(moving);
            if (moving)
                me->GetMotionMaster()->MoveChase(me->GetVictim());
            else
                me->GetMotionMaster()->MoveIdle();
        }
        if (!_phase && me->HealthBelowPct(_profile.PhasePercent))
        {
            _phase = true;
            me->TextEmote("The guardian's power intensifies!", 0, true);
        }
        scheduler.Update(diff);
        DoMeleeAttackIfReady();
    }

    void JustDied(Unit*) override
    {
        scheduler.CancelAll();
        _summons.DespawnAll();
        me->RemoveAllDynObjects();
        sDungeonMasterMgr->OnCreatureDeathHook(me);
    }

    void SummonedCreatureDespawn(Creature* summon) override { _summons.Despawn(summon); }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        ObjectGuid guid = summon->GetGUID();
        summon->RemoveAllAuras();
        summon = me->GetMap()->GetCreature(guid);
        if (!summon)
            return;

        summon->SetNativeDisplayId(me->GetDisplayId());
        summon->SetDisplayId(me->GetDisplayId(), 1.0f);
        summon = me->GetMap()->GetCreature(guid);
        if (!summon)
            return;

        summon->SetLevel(me->GetLevel());
        summon->SetFaction(14);
        summon->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
        summon->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE
            | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_PACIFIED);
        summon->SetReactState(REACT_AGGRESSIVE);
        summon->SetLootMode(0);
        uint32 health = std::max(1u, me->GetMaxHealth() / 30);
        summon->SetMaxHealth(health);
        summon->SetHealth(health);
        float damage = me->GetFloatValue(UNIT_FIELD_MINDAMAGE) * 0.18f;
        SetGeneratedWeaponDamage(summon, damage, damage * 1.2f);
        if (!FitGeneratedCreature(summon, false))
        {
            summon->DespawnOrUnsummon();
            return;
        }
        sDungeonMasterMgr->RegisterOwnedCreature(summon->GetGUID(), summon->GetLevel(), health,
                                                  summon->GetInstanceId());
        summon->AIM_Initialize(new ExpeditionAddAI(summon));
        if (Unit* victim = me->GetVictim())
            summon->AI()->AttackStart(victim);
    }

private:
    void ExecuteAbility(Expedition::Ability ability)
    {
        Unit* target = me->GetVictim();
        if (!target)
            return;

        int32 damage = int32(std::max(1.0f, me->GetFloatValue(UNIT_FIELD_MINDAMAGE) * 0.8f));
        uint32 spell = 0;
        switch (ability)
        {
            case Expedition::Ability::Firebolt: spell = 133; break;
            case Expedition::Ability::Frostbolt: spell = 116; break;
            case Expedition::Ability::Shadowbolt: spell = 686; break;
            case Expedition::Ability::Cleave:
                // Cleave's first effect is a weapon percentage, not a flat damage amount.
                if (sSpellMgr->GetSpellInfo(15496))
                    me->CastSpell(target, 15496, false);

                return;
            case Expedition::Ability::Flamestrike:
            {
                uint32 groundSpell = me->GetLevel() >= 78 ? 42926 : me->GetLevel() >= 72 ? 42925
                    : me->GetLevel() >= 68 ? 27086 : me->GetLevel() >= 60 ? 10216
                    : me->GetLevel() >= 52 ? 10215 : me->GetLevel() >= 44 ? 8423
                    : me->GetLevel() >= 36 ? 8422 : me->GetLevel() >= 28 ? 2121 : 2120;
                if (sSpellMgr->GetSpellInfo(groundSpell))
                {
                    me->TextEmote("Flames gather beneath your feet!", 0, true);
                    me->CastSpell(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(),
                                  groundSpell, false);
                }
                return;
            }
            case Expedition::Ability::Recovery:
            {
                int32 heal = int32(me->GetMaxHealth() / 40);
                if (sSpellMgr->GetSpellInfo(2061))
                    me->CastCustomSpell(me, 2061, &heal, nullptr, nullptr, false);

                return;
            }
            case Expedition::Ability::Reinforcements:
                if (_summons.size() < _profile.AddCount)
                    for (uint32 i = uint32(_summons.size()); i < _profile.AddCount; ++i)
                        me->SummonCreature(me->GetEntry(), me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 20000);

                return;
        }
        if (SpellInfo const* info = sSpellMgr->GetSpellInfo(spell))
        {
            // Frostbolt stores its slow in effect 0 and its damage in effect 1.
            // Override only direct damage, preserving every auxiliary effect's original units.
            std::array<int32 const*, MAX_SPELL_EFFECTS> points{};
            for (uint32 i = 0; i < MAX_SPELL_EFFECTS; ++i)
                if (info->Effects[i].Effect == SPELL_EFFECT_SCHOOL_DAMAGE)
                    points[i] = &damage;

            me->CastCustomSpell(target, spell, points[0], points[1], points[2], false);
        }
    }

    SummonList _summons;
    Expedition::BossProfile _profile;
    float _leash;
    bool _phase = false;
    bool _moving = true;
};

void KeepExpeditionMapLoaded(uint32 mapId, uint32 instanceId)
{
    if (!sDungeonMasterMgr->GetSessionByInstance(instanceId))
        return;

    if (Map* map = sMapMgr->FindMap(mapId, instanceId))
        map->Events.AddEventAtOffset([mapId, instanceId]
        {
            KeepExpeditionMapLoaded(mapId, instanceId);
        }, 30s);
}

class ExpeditionInstanceScript : public InstanceScript
{
public:
    explicit ExpeditionInstanceScript(InstanceMap* map) : InstanceScript(map) { }
    void Initialize() override { ArmLease(); }
    std::string GetSaveData() override { return "DMX 1"; }
    void Load(char const*) override { }
    void OnCreatureCreate(Creature* creature) override
    {
        if (creature->GetSpawnId())
            creature->DespawnOrUnsummon(1ms);
    }
    void OnGameObjectCreate(GameObject* object) override
    {
        if (object->GetGoType() == GAMEOBJECT_TYPE_DOOR || object->GetGoType() == GAMEOBJECT_TYPE_BUTTON)
            object->SetGoState(GO_STATE_ACTIVE);
        else if (object->GetSpawnId() && (object->GetGoType() == GAMEOBJECT_TYPE_TRAP
            || object->GetGoType() == GAMEOBJECT_TYPE_CHEST))
            object->Delete();
    }
    bool IsEncounterInProgress() const override
    {
        if (Session* session = sDungeonMasterMgr->GetSessionByInstance(instance->GetInstanceId()))
            for (auto const& actor : session->SpawnedCreatures)
                if (actor.IsBoss)
                    if (Creature* creature = instance->GetCreature(actor.Guid); creature && creature->IsInCombat())
                        return true;

        return false;
    }
    void OnPlayerEnter(Player* player) override
    {
        Session* session = sDungeonMasterMgr->GetSessionByPlayer(player->GetGUID());
        if (!session || !session->ExpeditionRun || session->InstanceId != instance->GetInstanceId())
        {
            auto bind = sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), instance->GetId(),
                                                                instance->GetDifficulty());
            if (bind && bind->save->GetInstanceId() == instance->GetInstanceId())
                sInstanceSaveMgr->PlayerUnbindInstance(player->GetGUID(), instance->GetId(),
                                                       instance->GetDifficulty(), true, player);

            if (!player->TeleportToEntryPoint())
                player->TeleportTo(player->m_homebindMapId, player->m_homebindX, player->m_homebindY,
                                   player->m_homebindZ, 0);

            return;
        }
        ArmLease();
        SaveToDB();
    }
private:
    void ArmLease()
    {
        if (_leaseArmed)
            return;

        _leaseArmed = true;
        KeepExpeditionMapLoaded(instance->GetId(), instance->GetInstanceId());
    }
    bool _leaseArmed = false;
};

class ExpeditionMapScript : public AllMapScript
{
public:
    ExpeditionMapScript() : AllMapScript("dm_expedition_map") { }
    void OnBeforeCreateInstanceScript(InstanceMap* map, InstanceScript** script, bool,
                                      std::string data, uint32) override
    {
        if (IsExpeditionInstance(map->GetInstanceId()) || data.rfind("DMX ", 0) == 0)
        {
            ReserveExpeditionInstance(map->GetInstanceId());
            *script = new ExpeditionInstanceScript(map);
        }
    }
    void OnDestroyInstance(MapInstanced*, Map* map) override
    {
        ReleaseExpeditionInstance(map->GetInstanceId());
    }
};

class ExpeditionGameObjectScript : public AllGameObjectScript
{
public:
    ExpeditionGameObjectScript() : AllGameObjectScript("dm_expedition_gameobject") { }
    GameObjectAI* GetGameObjectAI(GameObject* object) const override
    {
        return object->GetSpawnId() && IsExpeditionInstance(object->GetInstanceId())
            ? new GameObjectAI(object) : nullptr;
    }
    bool CanGameObjectGossipHello(Player*, GameObject* object) override
    {
        return object->GetSpawnId() && IsExpeditionInstance(object->GetInstanceId());
    }
};

class ExpeditionCreatureScript : public AllCreatureScript
{
public:
    ExpeditionCreatureScript() : AllCreatureScript("dm_expedition_creature") { }
    CreatureAI* GetCreatureAI(Creature* creature) const override
    {
        if (!IsExpeditionInstance(creature->GetInstanceId()))
            return nullptr;

        if (creature->GetSpawnId())
            return new PassiveAI(creature);

        uint8 level = 0;
        uint32 health = 0;
        if (sDungeonMasterMgr->GetOwnedCreature(creature->GetGUID(), creature->GetInstanceId(), level, health))
        {
            if (Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId()))
                for (auto const& actor : session->SpawnedCreatures)
                    if (actor.Guid == creature->GetGUID() && actor.IsBoss)
                        return CreateGeneratedBossAI(creature, *session);

            return CreateGeneratedTrashAI(creature);
        }
        if (creature->IsPet() || creature->IsGuardian() || creature->IsTotem()
            || creature->GetCharmerOrOwnerPlayerOrPlayerItself()
            || (creature->IsSummon() && creature->ToTempSummon()->GetSummonerGUID().IsPlayer()))
            return nullptr;

        return new PassiveAI(creature);
    }
};
}

std::vector<CreatureModel> UsableModels(uint32 entry)
{
    std::vector<CreatureModel> models;
    if (CreatureTemplate const* prototype = sObjectMgr->GetCreatureTemplate(entry))
        for (auto const& candidate : prototype->Models)
        {
            auto display = sCreatureDisplayInfoStore.LookupEntry(candidate.CreatureDisplayID);
            auto model = display ? sCreatureModelDataStore.LookupEntry(display->ModelId) : nullptr;
            auto info = sObjectMgr->GetCreatureModelInfo(candidate.CreatureDisplayID);
            if (model && info && info->bounding_radius > 0 && info->combat_reach > 0
                && std::isfinite(model->CollisionHeight) && model->CollisionHeight > 0
                && std::isfinite(model->CollisionWidth) && model->CollisionWidth > 0
                && std::isfinite(candidate.DisplayScale) && candidate.DisplayScale > 0
                && std::isfinite(display->scale) && display->scale > 0)
                models.push_back(candidate);
        }
    bool weighted = std::any_of(models.begin(), models.end(), [](CreatureModel const& model)
    {
        return model.Probability > 0;
    });
    if (weighted)
        std::erase_if(models, [](CreatureModel const& model) { return model.Probability <= 0; });

    std::sort(models.begin(), models.end(), [](CreatureModel const& a, CreatureModel const& b)
    {
        return a.CreatureDisplayID < b.CreatureDisplayID;
    });
    return models;
}

bool HasUsableGeneratedModel(uint32 entry)
{
    CreatureTemplate const* prototype = sObjectMgr->GetCreatureTemplate(entry);
    // Waypoint templates expect their original spawn's path before AI initialization.
    return prototype && prototype->MovementType != WAYPOINT_MOTION_TYPE && !UsableModels(entry).empty();
}

bool ChooseGeneratedDisplay(Creature* creature, Session const& session)
{
    auto models = UsableModels(creature->GetEntry());
    if (models.empty())
        return false;

    uint32 choice = session.ExpeditionRun ? session.ContentRandom.Next(uint32(models.size()))
        : urand(0, uint32(models.size() - 1));
    auto const& model = models[choice];
    creature->SetNativeDisplayId(model.CreatureDisplayID);
    creature->SetDisplayId(model.CreatureDisplayID, model.DisplayScale);
    return true;
}

void SetGeneratedWeaponDamage(Creature* creature, float minimum, float maximum)
{
    // Native boss templates may multiply damage dozens of times. The generated budget already includes scaling.
    creature->SetStatFlatModifier(UNIT_MOD_DAMAGE_MAINHAND, BASE_VALUE, 0);
    creature->SetStatFlatModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_VALUE, 0);
    creature->SetStatPctModifier(UNIT_MOD_DAMAGE_MAINHAND, BASE_PCT, 1);
    creature->SetStatPctModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, 1);
    // A later debuff recalculates AP from UnitMods; resetting only the visible
    // fields would bring back the source template's attack power during combat.
    creature->SetStatFlatModifier(UNIT_MOD_ATTACK_POWER, BASE_VALUE, 0);
    creature->SetStatFlatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 0);
    creature->SetStatPctModifier(UNIT_MOD_ATTACK_POWER, BASE_PCT, 1);
    creature->SetStatPctModifier(UNIT_MOD_ATTACK_POWER, TOTAL_PCT, 1);
    creature->SetInt32Value(UNIT_FIELD_ATTACK_POWER, 0);
    creature->SetUInt32Value(UNIT_FIELD_ATTACK_POWER_MODS, 0);
    creature->SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0);
    creature->SetAttackTime(BASE_ATTACK, 2000);
    float divisor = std::max(0.01f, creature->GetCreatureTemplate()->DamageModifier)
        * creature->GetAPMultiplier(BASE_ATTACK, false);
    creature->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, minimum / divisor);
    creature->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, maximum / divisor);
    creature->UpdateDamagePhysical(BASE_ATTACK);
}

bool FitGeneratedCreature(Creature* creature, bool boss)
{
    auto display = sCreatureDisplayInfoStore.LookupEntry(creature->GetDisplayId());
    auto model = display ? sCreatureModelDataStore.LookupEntry(display->ModelId) : nullptr;
    if (!model || model->CollisionHeight <= 0 || model->CollisionWidth <= 0)
        return false;

    bool geometry = bool(creature->GetMap()->GetMapCollisionData().GetStaticTreeSharedPtr());
    float height = geometry ? Clearance(creature, 0, 0, 30) : 3.0f;
    float radius = geometry ? 15.0f : 1.5f;
    for (uint32 i = 0; i < 8; ++i)
    {
        float angle = float(i) * float(M_PI) / 4;
        radius = std::min(radius, Clearance(creature, std::cos(angle) * 15, std::sin(angle) * 15, 0));
    }
    float desired = geometry ? (boss ? (height > 12 && radius > 8 ? 8.0f : 3.2f) : 2.4f) : 2.2f;
    float sampledHeight = std::min(desired, height * 0.8f);
    for (float altitude : {sampledHeight * 0.5f, sampledHeight * 0.9f})
        for (uint32 i = 0; i < 8; ++i)
        {
            float angle = float(i) * float(M_PI) / 4;
            radius = std::min(radius, Clearance(creature, std::cos(angle) * 15,
                                                 std::sin(angle) * 15, 0, altitude));
        }

    float modelHeight = creature->GetCollisionHeight();
    float modelWidth = creature->GetCollisionWidth();
    if (auto bounds = VisualBounds.find(display->ModelId); bounds != VisualBounds.end())
    {
        float factor = creature->GetObjectScale() * model->Scale * display->scale;
        modelHeight = std::max(modelHeight, bounds->second[0] * factor);
        modelWidth = std::max(modelWidth, bounds->second[1] * factor);
    }
    if (creature->GetDisplayId() != creature->GetNativeDisplayId())
        desired = std::min(desired, modelHeight);

    float scale = Expedition::FitActorScale(creature->GetObjectScale(), modelHeight,
        modelWidth, height, radius * 2, desired);
    if (!scale)
        return false;

    uint8 ownedLevel = 0;
    uint32 ownedHealth = 0;
    if (!sDungeonMasterMgr->GetOwnedCreature(creature->GetGUID(), creature->GetInstanceId(), ownedLevel, ownedHealth))
        sDungeonMasterMgr->RegisterOwnedCreature(creature->GetGUID(), creature->GetLevel(),
                                                  creature->GetMaxHealth(), creature->GetInstanceId());

    sDungeonMasterMgr->SetOwnedVisual(creature->GetGUID(), creature->GetInstanceId(),
        {creature->GetDisplayId(), scale, boss ? 3.5f : 2.0f});
    creature->SetObjectScale(scale);
    creature->SetFloatValue(UNIT_FIELD_COMBATREACH,
        std::clamp(creature->GetCombatReach(), 1.0f, boss ? 3.5f : 2.0f));
    return true;
}

void ReapplyOwnedVisual(Creature* creature)
{
    Expedition::VisualScaleLimit limit;
    if (!sDungeonMasterMgr->GetOwnedVisual(creature->GetGUID(), creature->GetInstanceId(), limit))
        return;

    if (float scale = limit.Apply(creature->GetDisplayId(), creature->GetObjectScale()); scale > 0)
    {
        if (creature->GetObjectScale() != scale)
            creature->SetObjectScale(scale);

        creature->SetFloatValue(UNIT_FIELD_COMBATREACH,
            std::clamp(creature->GetCombatReach(), 1.0f, limit.MaximumReach));
        return;
    }
    bool boss = false;
    if (Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId()))
        for (auto const& actor : session->SpawnedCreatures)
            if (actor.Guid == creature->GetGUID())
                boss = actor.IsBoss;

    if (!FitGeneratedCreature(creature, boss))
    {
        if (creature->GetDisplayId() != creature->GetNativeDisplayId())
            creature->SetDisplayId(creature->GetNativeDisplayId());
        else
            creature->DespawnOrUnsummon();
    }
}

CreatureAI* CreateGeneratedBossAI(Creature* creature, Session const& session)
{
    return new GeneratedBossAI(creature, session);
}

CreatureAI* CreateExpeditionOverrideAI(Creature* creature)
{
    return IsExpeditionInstance(creature->GetInstanceId()) ? new PassiveAI(creature) : nullptr;
}

void LoadGeneratedModelBounds()
{
    VisualBounds.clear();
    std::ifstream file(sWorld->GetDataPath() + "dbc/CreatureModelData.dbc", std::ios::binary);
    std::array<uint32, 5> header{};
    if (!file.read(reinterpret_cast<char*>(header.data()), sizeof(header))
        || header[0] != 0x43424457 || header[2] != 28 || header[3] != 112 || header[1] > 100000)
    {
        LOG_ERROR("module", "DungeonMaster: Visual model bounds unavailable; collision bounds remain conservative");
        return;
    }
    for (uint32 i = 0; i < header[1]; ++i)
    {
        std::array<uint32, 28> record{};
        if (!file.read(reinterpret_cast<char*>(record.data()), sizeof(record)))
        {
            VisualBounds.clear();
            return;
        }
        auto extent = Expedition::OriginCenteredExtent({std::bit_cast<float>(record[17]),
            std::bit_cast<float>(record[18]), std::bit_cast<float>(record[19]),
            std::bit_cast<float>(record[20]), std::bit_cast<float>(record[21]), std::bit_cast<float>(record[22])});
        if (extent.Height > 0 && extent.Width > 0)
            VisualBounds.emplace(record[0], std::array<float, 2>{extent.Height, extent.Width});
    }
    LOG_INFO("module", "DungeonMaster: Loaded {} visual model bounds", VisualBounds.size());
}

void RegisterExpeditionRuntimeScripts()
{
    new ExpeditionMapScript();
    new ExpeditionCreatureScript();
    new ExpeditionGameObjectScript();
}
}
