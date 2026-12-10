/* mod-dungeon-master — Expedition lifecycle, AGPL v3 */
#include "DMExpeditionRuntime.h"
#include "Chat.h"
#include "Config.h"
#include "DBCStores.h"
#include "DMConfig.h"
#include "DatabaseEnv.h"
#include "DungeonMasterMgr.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceSaveMgr.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "MapMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Random.h"
#include "RoguelikeMgr.h"
#include "WorldSession.h"

#include <algorithm>
#include <cmath>
#include <mutex>
#include <unordered_set>

namespace DungeonMaster
{
namespace
{
ExpeditionSettings Settings;
std::mutex ReservationMutex;
std::unordered_set<uint32> ReservedInstances;
}

ExpeditionSettings const& GetExpeditionSettings() { return Settings; }

void LoadExpeditionSettings()
{
    Settings.Enabled = sConfigMgr->GetOption<bool>("DungeonMaster.Expedition.Enable", true, false);
    Settings.EmptyGraceSeconds = sConfigMgr->GetOption<uint32>(
        "DungeonMaster.Expedition.EmptyGraceSeconds", 900, false);
    if (Settings.EmptyGraceSeconds < 30 || Settings.EmptyGraceSeconds > 7200)
        Settings.EmptyGraceSeconds = 900;

    Settings.TeleportCooldownSeconds = 5;
    Settings.MaximumMobs = sConfigMgr->GetOption<uint32>("DungeonMaster.Expedition.MaximumMobs", 160, false);
    if (Settings.MaximumMobs < 10 || Settings.MaximumMobs > 300)
        Settings.MaximumMobs = 160;

    char const* modes[] = {"Party", "Raid10", "Raid25"};
    char const* tiers[] = {"Normal", "Heroic", "Mythic"};
    for (uint32 m = 0; m < 3; ++m)
        for (uint32 t = 0; t < 3; ++t)
        {
            auto p = Expedition::DefaultProfile(Expedition::Mode(m), Expedition::Tier(t));
            std::string key = std::string("DungeonMaster.Expedition.") + modes[m] + "." + tiers[t] + ".";
            p.Enabled = sConfigMgr->GetOption<bool>(key + "Enable", true, false);
            auto byteOption = [&](char const* name, uint8 value)
            {
                uint32 option = sConfigMgr->GetOption<uint32>(key + name, value, false);
                if (option > 255)
                    p.Enabled = false;

                return uint8(std::min(option, 255u));
            };
            p.Entry.MinLevel = byteOption("MinLevel", p.Entry.MinLevel);
            p.Entry.MaxLevel = byteOption("MaxLevel", p.Entry.MaxLevel);
            p.Entry.UseAverageLevel = sConfigMgr->GetOption<bool>(key + "UseAverageLevel", false, false);
            p.Entry.MinAverageItemLevel = sConfigMgr->GetOption<float>(
                key + "MinAverageILvl", p.Entry.MinAverageItemLevel, false);
            p.Entry.MinMemberItemLevel = sConfigMgr->GetOption<float>(key + "MinMemberILvl", 0, false);
            p.Entry.MaxLevelSpread = byteOption("MaxLevelSpread", 79);
            p.Entry.MinParticipants = sConfigMgr->GetOption<uint32>(
                key + "MinParticipants", p.Entry.MinParticipants, false);
            p.HealthMultiplier = sConfigMgr->GetOption<float>(key + "HealthMultiplier", p.HealthMultiplier, false);
            p.DamageMultiplier = sConfigMgr->GetOption<float>(key + "DamageMultiplier", p.DamageMultiplier, false);
            p.GearReference = sConfigMgr->GetOption<float>(key + "GearReference", p.Entry.MinAverageItemLevel, false);
            p.GearMin = sConfigMgr->GetOption<float>(key + "GearMinimum", p.GearMin, false);
            p.GearMax = sConfigMgr->GetOption<float>(key + "GearMaximum", p.GearMax, false);
            uint32 low = sConfigMgr->GetOption<uint32>(key + "LootMinILvl", p.LootMin, false);
            uint32 high = sConfigMgr->GetOption<uint32>(key + "LootMaxILvl", p.LootMax, false);
            if (low > 284 || high > 284)
                p.Enabled = false;

            p.LootMin = uint16(std::min(low, 284u));
            p.LootMax = uint16(std::min(high, 284u));
            p.BossDrops = byteOption("BossDrops", p.BossDrops);
            p.GoldCap = sConfigMgr->GetOption<uint32>(key + "GoldCapCopper", p.GoldCap, false);
            if (!Expedition::ValidateProfile(p))
            {
                p.Enabled = false;
                LOG_ERROR("module", "DungeonMaster: Invalid expedition profile {}{}; disabled", key, "");
            }
            Settings.Profiles[m][t] = p;
        }
}

Expedition::Profile GetExpeditionProfile(Expedition::Mode mode, Expedition::Tier tier)
{
    if (uint32(mode) < 3 && uint32(tier) < 3)
    {
        auto profile = Settings.Profiles[uint32(mode)][uint32(tier)];
        profile.Enabled = profile.Enabled && Settings.Enabled;
        return profile;
    }

    Expedition::Profile invalid;
    invalid.Enabled = false;
    return invalid;
}

bool IsExpeditionInstance(uint32 instanceId)
{
    std::lock_guard<std::mutex> guard(ReservationMutex);
    return ReservedInstances.count(instanceId) != 0;
}
void ReserveExpeditionInstance(uint32 instanceId)
{
    std::lock_guard<std::mutex> guard(ReservationMutex);
    ReservedInstances.insert(instanceId);
}
void ReleaseExpeditionInstance(uint32 instanceId)
{
    std::lock_guard<std::mutex> guard(ReservationMutex);
    ReservedInstances.erase(instanceId);
}

void RecoverOrphanedExpeditionBinds(Player* player)
{
    if (!player)
        return;

    // A restart can leave someone outside with a temporary DM binding. The instance
    // script only sees entrants, so recover these binds explicitly when logging in.
    QueryResult result = CharacterDatabase.Query(
        "SELECT i.id, i.map, i.difficulty FROM instance i "
        "JOIN character_instance ci ON ci.instance = i.id "
        "WHERE ci.guid = {} AND i.data LIKE 'DMX %'", player->GetGUID().GetCounter());
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint32 id = fields[0].Get<uint32>();
        if (sDungeonMasterMgr->GetSessionByInstance(id))
            continue;

        uint32 map = fields[1].Get<uint32>();
        Difficulty difficulty = Difficulty(fields[2].Get<uint8>());
        auto bind = sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), map, difficulty);
        if (bind && bind->save->GetInstanceId() == id)
            sInstanceSaveMgr->PlayerUnbindInstance(player->GetGUID(), map, difficulty, true, player);
    } while (result->NextRow());
}

std::string ExpeditionGroupFailure(Player* leader, Expedition::Mode mode)
{
    if (!leader || !Expedition::Capacity(mode))
        return "This expedition profile is unavailable.";

    Group* group = leader->GetGroup();
    if (mode == Expedition::Mode::Party && group && group->isRaidGroup())
        return "Convert your raid to a party before selecting Party.";

    if (mode != Expedition::Mode::Party && (!group || !group->isRaidGroup()))
        return "Create a raid group before selecting a raid expedition.";

    return {};
}

std::vector<Player*> CollectExpeditionMembers(Player* leader, std::string& failure)
{
    failure.clear();
    std::vector<Player*> players;
    if (!leader || !leader->IsInWorld())
    {
        failure = "You must be in the world to start an expedition.";
        return players;
    }
    players.push_back(leader);
    if (Group* group = leader->GetGroup())
    {
        if (group->isLFGGroup())
            failure = "Leave your Dungeon Finder group before starting an expedition.";

        if (group->GetLeaderGUID() != leader->GetGUID())
            failure = "Only the group leader can start an expedition.";

        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
            if (Player* member = ref->GetSource(); member && member != leader)
                players.push_back(member);

        if (players.size() != group->GetMembersCount())
            failure = "All group members must be online before you start.";
    }
    for (Player* member : players)
    {
        auto state = sLFGMgr->GetState(member->GetGUID());
        if (state == lfg::LFG_STATE_QUEUED || state == lfg::LFG_STATE_PROPOSAL || state == lfg::LFG_STATE_ROLECHECK)
            failure = "Every member must leave the Dungeon Finder queue before starting an expedition.";

        if (!member->IsInWorld() || !member->IsAlive() || member->IsInCombat()
            || member->IsBeingTeleported() || member->GetMap()->Instanceable() || member->GetVehicle())
            failure = "All members must be alive, outside instances, out of combat and ready to teleport.";
    }

    return players;
}

Expedition::Snapshot SnapshotExpeditionMembers(std::vector<Player*> const& players)
{
    std::vector<Expedition::Member> members;
    for (Player* player : players)
        members.push_back({player->GetLevel(), player->GetAverageItemLevelForDF()});

    return Expedition::Summarize(members);
}

Session* DungeonMasterMgr::CreateExpedition(Player* leader, Expedition::Mode mode, Expedition::Tier tier,
                                           std::string& error)
{
    auto players = CollectExpeditionMembers(leader, error);
    if (!error.empty())
        return nullptr;

    error = ExpeditionGroupFailure(leader, mode);
    if (!error.empty())
        return nullptr;

    auto profile = GetExpeditionProfile(mode, tier);
    auto snapshot = SnapshotExpeditionMembers(players);
    if (!Settings.Enabled || !sDMConfig->IsEnabled())
        error = "Random expeditions are disabled.";
    else
        error = Expedition::EntryFailure(profile, snapshot);

    if (!error.empty())
        return nullptr;

    Group* group = leader->GetGroup();
    for (Player* player : players)
        if (GetSessionByPlayer(player->GetGUID()) || IsOnCooldown(player->GetGUID())
            || sRoguelikeMgr->IsPlayerInRun(player->GetGUID()))
        {
            error = "A member already has a challenge or is on expedition cooldown.";
            return nullptr;
        }

    uint64 seed = (uint64(rand32()) << 32) | rand32();
    Expedition::RandomStream rng(seed, 0x4d415053ULL);
    std::vector<uint32> maps;
    bool raid = mode != Expedition::Mode::Party;
    Difficulty requested = mode == Expedition::Mode::Raid25 ? RAID_DIFFICULTY_25MAN_NORMAL : REGULAR_DIFFICULTY;
    static std::unordered_set<uint32> const safePartyMaps =
        {36, 389, 33, 34, 47, 129, 209, 289, 329, 543, 542, 547, 546, 557, 558, 556,
         555, 540, 553, 554, 574, 576, 600, 604, 599, 602, 575, 632};
    for (auto const& dungeon : sDMConfig->GetDungeons())
    {
        auto entry = sMapStore.LookupEntry(dungeon.MapId);
        if (!entry || entry->IsRaid() != raid
            || (!raid && !safePartyMaps.count(dungeon.MapId)))
            continue;

        Difficulty native = requested;
        auto mapDifficulty = GetDownscaledMapDifficultyData(dungeon.MapId, native);
        if (!mapDifficulty || mapDifficulty->maxPlayers < Expedition::Capacity(mode))
            continue;

        bool available = true;
        for (Player* player : players)
            if (sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), dungeon.MapId, native)
                || !player->Satisfy(sObjectMgr->GetAccessRequirement(dungeon.MapId, native), dungeon.MapId, false))
                available = false;

        if (available)
            maps.push_back(dungeon.MapId);
    }
    if (maps.empty())
    {
        error = "No suitable unbound instance is available for this group and mode.";
        return nullptr;
    }
    uint32 mapId = maps[rng.Next(uint32(maps.size()))];
    std::vector<Theme const*> themes;
    for (auto const& theme : sDMConfig->GetThemes())
    {
        bool available = !raid;
        if (raid)
            for (auto const& pool : _raidTrashPool)
                if (!pool.second.empty() && (std::find(theme.CreatureTypes.begin(), theme.CreatureTypes.end(),
                    uint32(-1)) != theme.CreatureTypes.end() || std::find(theme.CreatureTypes.begin(),
                    theme.CreatureTypes.end(), pool.first) != theme.CreatureTypes.end()))
                    available = true;

        if (available)
            themes.push_back(&theme);
    }
    if (themes.empty() || !CanCreateNewSession())
    {
        error = "The Dungeon Master is not ready to create another expedition.";
        return nullptr;
    }
    uint32 themeId = themes[rng.Next(uint32(themes.size()))]->Id;
    auto const& difficulties = sDMConfig->GetDifficulties();
    if (difficulties.empty())
        return nullptr;

    Session* session = CreateSession(leader, difficulties.front().Id, themeId, mapId, true);
    if (!session)
    {
        error = "Could not create your expedition.";
        return nullptr;
    }
    session->ExpeditionRun = true;
    session->RunProfile = profile;
    session->RunSnapshot = snapshot;
    session->EffectiveLevel = uint8(std::round(snapshot.AverageLevel));
    session->LevelBandMin = session->EffectiveLevel;
    session->LevelBandMax = session->EffectiveLevel;
    session->LootLimits = Expedition::ResolveLootBand(profile, session->EffectiveLevel);
    session->Seed = seed;
    session->ContentRandom = Expedition::RandomStream(seed, 0x434f4e54454e54ULL);
    session->LootRandom = Expedition::RandomStream(seed, 0x4c4f4f54ULL);
    Difficulty native = requested;
    GetDownscaledMapDifficultyData(mapId, native);
    session->NativeDifficulty = uint8(native);
    session->InstanceId = sMapMgr->GenerateInstanceId();
    _instanceToSession[session->InstanceId] = session->SessionId;
    ReserveExpeditionInstance(session->InstanceId);
    InstanceSave* save = sInstanceSaveMgr->AddInstanceSave(mapId, session->InstanceId, native);
    if (!save)
    {
        error = "Could not reserve a private instance.";
        EndSession(session->SessionId, false);
        return nullptr;
    }
    if (group)
    {
        session->OriginalGroupGuid = group->GetGUID();
        session->OriginalGroupDifficulty = uint8(group->GetDifficulty(raid));
        if (raid)
            group->SetRaidDifficulty(native);
        else
            group->SetDungeonDifficulty(native);
    }
    for (auto& data : session->Players)
    {
        Player* player = ObjectAccessor::FindPlayer(data.PlayerGuid);
        if (!player)
            continue;

        data.ReturnCaptured = true;
        data.StartingItemLevel = player->GetAverageItemLevelForDF();
        data.OriginalDungeonDifficulty = uint8(player->GetDungeonDifficulty());
        data.OriginalRaidDifficulty = uint8(player->GetRaidDifficulty());
        player->SetEntryPoint();
        player->SaveToDB(false, false);
        player->SetDungeonDifficulty(raid ? player->GetDungeonDifficulty() : native);
        player->SetRaidDifficulty(raid ? native : player->GetRaidDifficulty());
        sInstanceSaveMgr->PlayerBindToInstance(player->GetGUID(), save, false, player);
    }
    if (!StartDungeon(session) || !TeleportPartyIn(session))
    {
        error = "An expedition teleport failed. Your group has been returned safely.";
        EndSession(session->SessionId, false);
        return nullptr;
    }
    LOG_INFO("module", "DungeonMaster: expedition {} seed={} mode={} tier={} level={} ilvl={:.1f} instance={}",
        session->SessionId, seed, Expedition::ModeName(mode), Expedition::TierName(tier),
        session->EffectiveLevel, snapshot.AverageItemLevel, session->InstanceId);
    return session;
}

bool DungeonMasterMgr::TeleportExpeditionPlayer(Player* player, bool out, std::string& error)
{
    Session* session = player ? GetSessionByPlayer(player->GetGUID()) : nullptr;
    Expedition::TeleportState state;
    state.Active = session && session->ExpeditionRun && session->IsActive();
    state.Member = state.Active && session->HasPlayer(player->GetGUID());
    if (player)
    {
        state.Alive = player->IsAlive();
        state.Combat = player->IsInCombat();
        state.Falling = player->IsFalling() || player->HasUnitState(UNIT_STATE_JUMPING);
        state.Vehicle = player->GetVehicle() || player->GetCharm();
        state.Pending = player->IsBeingTeleported();
    }
    if (state.Active)
        state.Encounter = session->IsGroupInCombat();

    error = Expedition::TeleportFailure(state);
    if (!error.empty())
        return false;

    auto data = session->GetPlayerData(player->GetGUID());
    uint64 now = GameTime::GetGameTime().count();
    if (now < data->LastTeleport + Settings.TeleportCooldownSeconds)
    {
        error = "Please wait a few seconds before teleporting again.";
        return false;
    }
    bool inside = Expedition::SameInstance(session->MapId, session->InstanceId,
                                            player->GetMapId(), player->GetInstanceId());
    if (inside == !out)
        return true;

    if (!out)
    {
        Group* group = player->GetGroup();
        if ((session->OriginalGroupGuid && (!group || group->GetGUID() != session->OriginalGroupGuid))
            || (!session->OriginalGroupGuid && group))
        {
            error = "You must remain in your expedition's original group to return.";
            return false;
        }
        bool raid = session->RunProfile.RunMode != Expedition::Mode::Party;
        Difficulty difficulty = Difficulty(session->NativeDifficulty);
        if (player->GetMap()->Instanceable() || (group && group->isLFGGroup())
            || player->GetDifficulty(raid) != difficulty
            || (group && group->GetDifficulty(raid) != difficulty))
        {
            error = "Return from other instances and restore your expedition's instance difficulty first.";
            return false;
        }
        if (group)
            for (auto const& slot : group->GetMemberSlots())
                if (!session->HasPlayer(slot.guid))
                {
                    error = "Only the expedition's original participants may return with this group.";
                    return false;
                }

        auto bind = sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), session->MapId,
                                                            Difficulty(session->NativeDifficulty));
        if (!bind || bind->save->GetInstanceId() != session->InstanceId
            || sInstanceSaveMgr->PlayerGetDestinationInstanceId(player, session->MapId,
                   Difficulty(session->NativeDifficulty)) != session->InstanceId)
        {
            error = "Your expedition instance is no longer available.";
            return false;
        }
    }
    data->LastTeleport = now;
    Position destination = out ? data->ReturnPosition : session->EntrancePos;
    uint32 map = out ? data->ReturnMapId : session->MapId;
    if (!player->TeleportTo(map, destination.GetPositionX(), destination.GetPositionY(),
                            destination.GetPositionZ(), destination.GetOrientation()))
    {
        error = "Teleport failed. Please try again from a safe location.";
        return false;
    }
    return true;
}

void DungeonMasterMgr::ReleaseExpeditionBinds(Session const& session)
{
    if (!session.ExpeditionRun || !session.InstanceId)
        return;

    bool raid = session.RunProfile.RunMode != Expedition::Mode::Party;
    for (auto const& data : session.Players)
    {
        if (!data.ReturnCaptured)
            continue;

        Player* player = ObjectAccessor::FindConnectedPlayer(data.PlayerGuid);
        auto bind = sInstanceSaveMgr->PlayerGetBoundInstance(data.PlayerGuid, session.MapId,
                                                            Difficulty(session.NativeDifficulty));
        if (bind && bind->save->GetInstanceId() == session.InstanceId)
            sInstanceSaveMgr->PlayerUnbindInstance(data.PlayerGuid, session.MapId,
                                                   Difficulty(session.NativeDifficulty), true, player);

        if (player)
        {
            Group* group = player->GetGroup();
            bool originalGroup = (!group && !session.OriginalGroupGuid)
                || (group && group->GetGUID() == session.OriginalGroupGuid && !group->isLFGGroup());
            bool otherInstance = player->GetMap()->Instanceable()
                && !Expedition::SameInstance(session.MapId, session.InstanceId,
                    player->GetMapId(), player->GetInstanceId());
            if (!originalGroup || otherInstance)
                continue;

            if (player->GetDifficulty(raid) == Difficulty(session.NativeDifficulty))
            {
                if (raid)
                    player->SetRaidDifficulty(Difficulty(data.OriginalRaidDifficulty));
                else
                    player->SetDungeonDifficulty(Difficulty(data.OriginalDungeonDifficulty));
            }
            bool restoreGroup = group && group->GetDifficulty(raid) == Difficulty(session.NativeDifficulty);
            if (restoreGroup)
                for (auto const& slot : group->GetMemberSlots())
                {
                    Player* member = ObjectAccessor::FindConnectedPlayer(slot.guid);
                    if (!session.HasPlayer(slot.guid) || (member && member->GetMap()->Instanceable()
                        && !Expedition::SameInstance(session.MapId, session.InstanceId,
                            member->GetMapId(), member->GetInstanceId())))
                        restoreGroup = false;
                }
            if (restoreGroup)
            {
                if (raid)
                    group->SetRaidDifficulty(Difficulty(session.OriginalGroupDifficulty));
                else
                    group->SetDungeonDifficulty(Difficulty(session.OriginalGroupDifficulty));
            }
        }
    }
}

bool DungeonMasterMgr::LeaveExpedition(Player* player, std::string& error)
{
    Session* session = player ? GetSessionByPlayer(player->GetGUID()) : nullptr;
    if (!session || !session->ExpeditionRun)
    {
        error = "You do not have an active expedition.";
        return false;
    }
    if (session->LeaderGuid != player->GetGUID())
    {
        error = "Only the expedition leader can end the run. Use Teleport Out for a temporary exit.";
        return false;
    }
    if (session->IsGroupInCombat())
    {
        error = "You cannot end an expedition during combat.";
        return false;
    }
    EndSession(session->SessionId, false);
    return true;
}
}
