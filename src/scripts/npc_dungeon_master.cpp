/* mod-dungeon-master — English expedition menu, AGPL v3 */
#include "Chat.h"
#include "Creature.h"
#include "DMAccess.h"
#include "DMConfig.h"
#include "DMExpeditionRuntime.h"
#include "DungeonMasterMgr.h"
#include "GameTime.h"
#include "Group.h"
#include "Map.h"
#include "Player.h"
#include "Random.h"
#include "RoguelikeMgr.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "StringFormat.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_map>

using namespace DungeonMaster;
namespace
{
enum Action : uint32
{
    Main = 10000, Begin, BackModes, BackTiers, Enter, Info, StatisticsAction,
    Out, In, Leave, LegacyRoguelike, QuitLegacy,
    ModeBase = 11000, TierBase = 12000
};
struct Selection
{
    Expedition::Mode Mode = Expedition::Mode::Party;
    Expedition::Tier Tier = Expedition::Tier::Normal;
    uint8 Stage = 0;
};
std::mutex MenuMutex;
std::unordered_map<ObjectGuid, Selection> Selections;
void ActionLine(Player* player, std::string const& text, uint32 action)
{
    AddGossipItemFor(player, GOSSIP_ICON_CHAT, text, GOSSIP_SENDER_MAIN, action);
}
void Finish(Player* player, Creature* creature, std::string text)
{
    if (player->IsGameMaster())
        text += "\n\nGM protection is active: enemies may appear neutral and will not attack you. "
            "Use .gm off to test combat; your administrator permissions remain available.";

    player->PlayerTalkClass->SendGossipMenuText(creature->GetGUID(), text);
}
Selection ReadSelection(Player* player)
{
    std::lock_guard<std::mutex> guard(MenuMutex);
    return Selections[player->GetGUID()];
}
void SaveSelection(Player* player, Selection selection)
{
    std::lock_guard<std::mutex> guard(MenuMutex);
    Selections[player->GetGUID()] = selection;
}
std::string EntryStatus(Player* player, Expedition::Profile const& profile, Expedition::Snapshot& snapshot)
{
    std::string error;
    auto members = CollectExpeditionMembers(player, error);
    snapshot = SnapshotExpeditionMembers(members);
    if (error.empty())
        error = ExpeditionGroupFailure(player, profile.RunMode);

    if (error.empty())
        error = ExpeditionMemberFailure(profile, members);

    return error.empty() ? ExpeditionAdmissionFailure(profile, snapshot) : error;
}
std::string EmblemDescription(Expedition::Mode mode, Expedition::Tier tier)
{
    auto const& rule = GetExpeditionSettings().Emblems[uint32(mode)][uint32(tier)];
    if (!rule.Enabled || !rule.Item || (!rule.PerBoss && !rule.Completion))
        return "Emblem rewards are disabled for this profile.";

    return Acore::StringFormat("At encounter level {}+ and character level {}+: {} {} per boss, "
        "plus {} on completion.{}", rule.MinimumEncounterLevel, rule.MinimumPlayerLevel, rule.PerBoss,
        rule.Item == 47241 ? "Emblem of Triumph" : rule.Item == 49426 ? "Emblem of Frost" : "emblem(s)",
        rule.Completion, rule.DailyCap ? Acore::StringFormat(" Daily cap: {} (UTC).", rule.DailyCap) : "");
}
std::string EstimatedDuration(Expedition::Mode mode, Expedition::Tier tier)
{
    uint32 minimum = UINT32_MAX, maximum = 0;
    auto const& settings = GetExpeditionSettings();
    for (auto const& map : Expedition::MapProfiles())
    {
        if (map.Status != Expedition::MapSupport::Adapted || settings.DisabledMaps.count(map.MapId))
            continue;

        for (auto const& layout : map.Layouts)
        {
            if (layout.Status != Expedition::MapSupport::Adapted || !Expedition::ValidateMapLayout(map, layout).empty())
                continue;

            uint32 low = layout.Encounters.size(), high = low;
            if (auto countOverride = settings.BossCounts.find(map.MapId); countOverride != settings.BossCounts.end())
            {
                low = countOverride->second.first;
                high = countOverride->second.second;
            }
            minimum = std::min(minimum, low);
            maximum = std::max(maximum, high);
        }
    }
    if (!maximum)
        return "No supported route is currently available.";

    uint32 preparation = mode == Expedition::Mode::Party ? 5 : 10;
    uint32 tierExtra = uint32(tier);
    return Acore::StringFormat("Estimated duration: {}-{} minutes for {}-{} encounters. "
        "This is a route-size estimate; random location, group pace and wipes can change it.",
        preparation + minimum * (2 + tierExtra), preparation + maximum * (5 + tierExtra), minimum, maximum);
}

}

void DungeonMaster::ForgetDungeonMasterMenu(ObjectGuid player)
{
    std::lock_guard<std::mutex> guard(MenuMutex);
    Selections.erase(player);
}

class npc_dungeon_master : public CreatureScript
{
public:
    npc_dungeon_master() : CreatureScript("npc_dungeon_master") { }
    bool OnGossipHello(Player* player, Creature* creature) override
    {
        ShowMain(player, creature);
        return true;
    }
    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        if (sender != GOSSIP_SENDER_MAIN)
            return true;

        bool startAction = action == Begin || action == BackModes || action == BackTiers || action == Enter
            || action == LegacyRoguelike || (action >= ModeBase && action < ModeBase + 3)
            || (action >= TierBase && action < TierBase + 3);
        if (startAction && !Access::HasCoverage(player))
        {
            ChatHandler(player->GetSession()).SendSysMessage("Your group needs an online player with Dungeon Master access. Use .dm access status.");
            ShowMain(player, creature);
            return true;
        }
        Selection selection = ReadSelection(player);
        if (action == Begin || action == BackModes)
        {
            selection.Stage = 1;
            SaveSelection(player, selection);
            ShowModes(player, creature);
        }
        else if (action >= ModeBase && action < ModeBase + 3 && selection.Stage == 1)
        {
            selection.Mode = Expedition::Mode(action - ModeBase);
            selection.Stage = 2;
            SaveSelection(player, selection);
            ShowTiers(player, creature);
        }
        else if (action == BackTiers)
        {
            selection.Stage = 2;
            SaveSelection(player, selection);
            ShowTiers(player, creature);
        }
        else if (action >= TierBase && action < TierBase + 3 && selection.Stage == 2)
        {
            selection.Tier = Expedition::Tier(action - TierBase);
            selection.Stage = 3;
            SaveSelection(player, selection);
            ShowReview(player, creature);
        }
        else if (action == Enter && selection.Stage == 3)
        {
            std::string error;
            if (!sDungeonMasterMgr->CreateExpedition(player, selection.Mode, selection.Tier, error))
                ChatHandler(player->GetSession()).SendSysMessage(error);

            player->PlayerTalkClass->SendCloseGossip();
        }
        else if (action == Out || action == In || action == Leave)
        {
            std::string error;
            bool ok = action == Leave ? sDungeonMasterMgr->LeaveExpedition(player, error)
                : sDungeonMasterMgr->TeleportExpeditionPlayer(player, action == Out, error);
            if (!ok)
                ChatHandler(player->GetSession()).SendSysMessage(error);

            player->PlayerTalkClass->SendCloseGossip();
        }
        else if (action == Info)
        {
            ActionLine(player, "Back", Main);
            Finish(player, creature, "Every expedition rolls its location, enemies, boss nature and abilities once. "
                "The same adventure remains after a wipe or temporary exit.\n\n"
                "Choose Party, Raid 10 or Raid 25, then choose Normal, Heroic or Mythic independently. "
                "Bots count as group members; a raid keeps its full combat budget even with fewer participants.\n\n"
                "Enemies scale to your group level and level-relative equipment. Stronger gear still helps; "
                "Normal, Heroic and Mythic have separate combat budgets. "
                "Rewards remain within your mode, difficulty and character-level limits.\n\n"
                "Use .dm out and .dm in for temporary exits. Combat, death and unsafe movement block teleporting. "
                "Empty runs expire; bots cannot keep an abandoned expedition alive forever.");
        }
        else if (action == StatisticsAction)
        {
            auto stats = sDungeonMasterMgr->GetPlayerStats(player->GetGUID());
            std::string text = Acore::StringFormat("Your records\n\n{} completed / {} started\n"
                "{} bosses, {} enemies, {} deaths\n\nRecent leaderboard categories include legacy records.\n",
                stats.CompletedRuns, stats.TotalRuns, stats.TotalBossesKilled, stats.TotalMobsKilled, stats.TotalDeaths);
            for (auto const& entry : sDungeonMasterMgr->GetOverallLeaderboard(5))
                text += Acore::StringFormat("\n{}: {} seconds ({} players)", entry.CharName,
                    entry.ClearTime, entry.PartySize);

            ActionLine(player, "Back", Main);
            Finish(player, creature, text);
        }
        else if (action == LegacyRoguelike && sDMConfig->IsEnabled() && sDMConfig->IsRoguelikeEnabled())
        {
            auto tiers = sDMConfig->GetDifficultiesForLevel(player->GetLevel());
            auto const& themes = sDMConfig->GetThemes();
            if (!tiers.empty() && !themes.empty())
                sRoguelikeMgr->StartRun(player, tiers.back()->Id,
                    themes[urand(0, uint32(themes.size() - 1))].Id, true);

            player->PlayerTalkClass->SendCloseGossip();
        }
        else if (action == QuitLegacy)
        {
            sRoguelikeMgr->QuitRun(player->GetGUID());
            player->PlayerTalkClass->SendCloseGossip();
        }
        else
            ShowMain(player, creature);

        return true;
    }
private:
    void ShowMain(Player* player, Creature* creature)
    {
        player->PlayerTalkClass->ClearMenus();
        SaveSelection(player, {});
        std::string text = "Create a random adventure with your party or raid. Location, enemies and boss "
            "nature change between runs. Read the requirements before you enter.";
        if (Session* session = sDungeonMasterMgr->GetSessionByPlayer(player->GetGUID());
            session && session->ExpeditionRun)
        {
            text = Acore::StringFormat("Active expedition: {} / {}\nBosses defeated: {}/{}\n\n"
                "Temporary exits preserve the same run. Earned rewards remain yours even if you disconnect.",
                Expedition::ModeName(session->RunProfile.RunMode), Expedition::TierName(session->RunProfile.Difficulty),
                session->BossesKilled, session->TotalBosses);
            if (session->PendingRewardEvents)
                text += "\n\nSaving encounter and reward entitlements. Completion is not confirmed until this finishes.";

            if (session->EndAfterLoot)
                text += "\n\nWaiting for current loot rolls before ending this run.";

            if (session->IsActive())
            {
                bool inside = Expedition::SameInstance(session->MapId, session->InstanceId,
                    player->GetMapId(), player->GetInstanceId());
                auto const* data = session->GetPlayerData(player->GetGUID());
                Expedition::TeleportState state;
                state.Active = true;
                state.Member = data;
                state.Alive = player->IsAlive();
                state.Combat = player->IsInCombat();
                state.Encounter = session->IsGroupInCombat();
                state.Falling = player->IsFalling() || player->HasUnitState(UNIT_STATE_JUMPING);
                state.Vehicle = player->GetVehicle() || player->GetCharm();
                state.Pending = player->IsBeingTeleported();
                std::string unavailable = Expedition::TeleportFailure(state);
                if (unavailable.empty() && data && uint64(GameTime::GetGameTime().count())
                    < data->LastTeleport + session->Rules.TeleportCooldownSeconds)
                    unavailable = "Please wait a few seconds before teleporting again.";

                if (!inside && data && !data->ReturnAllowed)
                    unavailable = "Your original group membership ended. Reentry is closed.";
                if (!inside && !Access::HasCoverage(*session, player))
                    unavailable = "An online original participant with DM access is required to return.";
                if (!inside && player->GetMap()->Instanceable())
                    unavailable = "Leave the other instance before returning.";

                if (unavailable.empty())
                    ActionLine(player, inside ? "Teleport out (keep progress)" : "Return to expedition", inside ? Out : In);
                else
                    text += "\n\nTravel unavailable: " + unavailable;

                if (session->LeaderGuid == player->GetGUID() && !session->PendingRewardEvents)
                    ActionLine(player, "End expedition", Leave);
            }
        }
        else if (sRoguelikeMgr->IsPlayerInRun(player->GetGUID()))
            ActionLine(player, "End roguelike run", QuitLegacy);
        else if (sDMConfig->IsEnabled() && Access::HasCoverage(player))
        {
            if (GetExpeditionSettings().Enabled)
                ActionLine(player, "Begin a random expedition", Begin);

            if (sDMConfig->IsRoguelikeEnabled())
                ActionLine(player, "Begin a legacy roguelike run", LegacyRoguelike);
        }
        else
            text += sDMConfig->IsEnabled() ? "\n\nYour group needs Dungeon Master access. Use .dm access status."
                : "\n\nNew challenges are currently disabled. Active runs may finish.";

        ActionLine(player, "How expeditions work", Info);
        ActionLine(player, "My statistics and records", StatisticsAction);
        Finish(player, creature, text);
    }
    void ShowModes(Player* player, Creature* creature)
    {
        std::string text = "Choose your group size. Difficulty is selected next.\n";
        for (uint32 mode = 0; mode < 3; ++mode)
        {
            bool available = false;
            std::string reason;
            for (uint32 tier = 0; tier < 3; ++tier)
            {
                Expedition::Snapshot snapshot;
                reason = EntryStatus(player, GetExpeditionProfile(Expedition::Mode(mode), Expedition::Tier(tier)), snapshot);
                available = available || reason.empty();
            }
            if (available)
                ActionLine(player, Expedition::ModeName(Expedition::Mode(mode)), ModeBase + mode);
            else
                text += Acore::StringFormat("\n{} unavailable: {}", Expedition::ModeName(Expedition::Mode(mode)), reason);
        }
        ActionLine(player, "Cancel", Main);
        Finish(player, creature, text);
    }
    void ShowTiers(Player* player, Creature* creature)
    {
        auto selection = ReadSelection(player);
        std::string text = Acore::StringFormat("{}: choose a difficulty.\n", Expedition::ModeName(selection.Mode));
        for (uint32 tier = 0; tier < 3; ++tier)
        {
            auto profile = GetExpeditionProfile(selection.Mode, Expedition::Tier(tier));
            Expedition::Snapshot snapshot;
            std::string failure = EntryStatus(player, profile, snapshot);
            text += Acore::StringFormat("\n{}: level {}-{}.", Expedition::TierName(Expedition::Tier(tier)),
                std::max(profile.Entry.MinLevel, GetExpeditionSettings().Rules.AdmissionMinimum),
                profile.Entry.MaxLevel);
            if (profile.Entry.GearGate != Expedition::GearGateMode::Off
                && (profile.Entry.MinAverageItemLevel > 0 || profile.Entry.MinMemberItemLevel > 0))
                text += Acore::StringFormat(" Equipped iLvl: group {:.0f}+, each member {:.0f}+.",
                    profile.Entry.MinAverageItemLevel, profile.Entry.MinMemberItemLevel);
            if (profile.Entry.GearGate == Expedition::GearGateMode::LevelRelative)
                text += Acore::StringFormat(" Gear readiness: group {:.0f}+, each member {:.0f}+; "
                    "current {:.1f}, lowest {:.1f}.", profile.Entry.MinAverageReadiness,
                    profile.Entry.MinMemberReadiness, snapshot.AverageReadiness, snapshot.MinimumReadiness);
            else if (profile.Entry.GearGate == Expedition::GearGateMode::Off)
                text += " Equipment entry checks are disabled for this profile.";

            text += " Bots meet the same requirements.";
            if (failure.empty())
                ActionLine(player, Expedition::TierName(Expedition::Tier(tier)), TierBase + tier);
            else
                text += " Unavailable: " + failure;
        }
        ActionLine(player, "Back to group size", BackModes);
        Finish(player, creature, text);
    }
    void ShowReview(Player* player, Creature* creature)
    {
        auto selection = ReadSelection(player);
        auto profile = GetExpeditionProfile(selection.Mode, selection.Tier);
        Expedition::Snapshot snapshot;
        std::string error = EntryStatus(player, profile, snapshot);
        auto band = Expedition::ResolveAdaptiveLootBand(profile, uint8(std::round(snapshot.AverageLevel)),
            snapshot.AverageReadiness);
        std::string text = Acore::StringFormat("{} / {}\n\nGroup: {}/{}; average level {:.1f}; equipped iLvl {:.1f}.\n"
            "Equipment rewards: iLvl {}-{}, limited by each recipient's level and usable equipment.\n\n{}\n\n"
            "Your location, enemies and boss abilities are randomized once when you enter. "
            "The full selected layout determines the number of bosses.", Expedition::ModeName(selection.Mode),
            Expedition::TierName(selection.Tier), snapshot.Participants, Expedition::Capacity(selection.Mode),
            snapshot.AverageLevel, snapshot.AverageItemLevel, band.Minimum, band.Maximum,
            EmblemDescription(selection.Mode, selection.Tier));
        text += Acore::StringFormat("\n\nLevel-relative gear readiness: average {:.1f}, lowest {:.1f}. "
            "100 represents reference equipment for each member's own level and role. "
            "This is separate from equipped iLvl; weapons, offhands and useful permanent stats count.",
            snapshot.AverageReadiness, snapshot.MinimumReadiness);
        text += Acore::StringFormat("\n\nEnemies detect eligible targets within {:.0f} yards and keep pursuing "
            "through reachable areas. Stepping away does not reset a fight.",
            GetExpeditionSettings().Rules.Pursuit.AcquisitionRadius);
        text += "\n\n" + EstimatedDuration(selection.Mode, selection.Tier);
        text += "\n\nPossible boss natures include Fire, Frost, Shadow and Physical, sometimes mixed. "
            "Exact abilities and phase thresholds remain a surprise.";
        if (error.empty())
            ActionLine(player, "Enter random expedition", Enter);
        else
            text += "\n\nCannot enter: " + error;

        ActionLine(player, "Back to difficulty", BackTiers);
        ActionLine(player, "Cancel", Main);
        Finish(player, creature, text);
    }
};
void AddSC_npc_dungeon_master()
{
    new npc_dungeon_master();
}
