/* mod-dungeon-master — English expedition menu, AGPL v3 */
#include "Chat.h"
#include "Creature.h"
#include "DMConfig.h"
#include "DMExpeditionRuntime.h"
#include "DungeonMasterMgr.h"
#include "Group.h"
#include "Player.h"
#include "Random.h"
#include "RoguelikeMgr.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "StringFormat.h"

#include <cmath>
#include <mutex>
#include <unordered_map>

using namespace DungeonMaster;
namespace
{
enum Action : uint32
{
    Main = 10000, Begin, BackModes, BackTiers, Review, Enter, Info, StatisticsAction, Board,
    Out, In, Leave, LegacyRoguelike, QuitLegacy, Note,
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

void MenuLine(Player* player, std::string const& text, uint32 action)
{
    AddGossipItemFor(player, GOSSIP_ICON_CHAT, text, GOSSIP_SENDER_MAIN, action);
}
void Finish(Player* player, Creature* creature)
{
    SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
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

    bool OnGossipSelect(Player* player, Creature* creature, uint32, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        Selection selection = ReadSelection(player);
        if (action == Note)
        {
            // Informational and locked rows preserve the current wizard page.
            if (selection.Stage == 1)
                ShowModes(player, creature);
            else if (selection.Stage == 2)
                ShowTiers(player, creature);
            else if (selection.Stage == 3)
                ShowReview(player, creature);
            else
                ShowMain(player, creature);

            return true;
        }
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
            MenuLine(player, "Every expedition rolls its location, enemies and boss abilities when you enter.", Note);
            MenuLine(player, "Choose Party, Raid 10 or Raid 25, then choose a separate difficulty.", Note);
            MenuLine(player, "Bots count as group members. Higher modes keep their full combat budget.", Note);
            MenuLine(player, "Enemies follow group level; equipment has a limited scaling effect.", Note);
            MenuLine(player, "Rewards stay within your mode, difficulty and character-level limits.", Note);
            MenuLine(player, "Use .dm out and .dm in for temporary exits. Combat blocks teleporting.", Note);
            MenuLine(player, "Temporary exits preserve the run. Empty runs expire after a limited time.", Note);
            MenuLine(player, "Back", Main);
            Finish(player, creature);
        }
        else if (action == StatisticsAction || action == Board)
        {
            auto stats = sDungeonMasterMgr->GetPlayerStats(player->GetGUID());
            MenuLine(player, Acore::StringFormat("Expeditions: {} completed / {} total",
                 stats.CompletedRuns, stats.TotalRuns),
                 Note);
            MenuLine(player, Acore::StringFormat("Bosses: {} | Enemies: {} | Deaths: {}", stats.TotalBossesKilled,
                 stats.TotalMobsKilled, stats.TotalDeaths), Note);
            for (auto const& entry : sDungeonMasterMgr->GetOverallLeaderboard(5))
                MenuLine(player, Acore::StringFormat("{}: {} seconds ({} players)", entry.CharName,
                     entry.ClearTime, entry.PartySize), Note);

            MenuLine(player, "Back", Main);
            Finish(player, creature);
        }
        else if (action == LegacyRoguelike && sDMConfig->IsRoguelikeEnabled() && !GetExpeditionSettings().Enabled)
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
        auto selection = ReadSelection(player);
        selection.Stage = 0;
        SaveSelection(player, selection);
        if (!sDMConfig->IsEnabled())
            MenuLine(player, "The Dungeon Master is currently unavailable.", Note);
        else if (Session* session = sDungeonMasterMgr->GetSessionByPlayer(player->GetGUID());
                 session && session->ExpeditionRun)
        {
            MenuLine(player, Acore::StringFormat("Active expedition: {} / {}",
                 Expedition::ModeName(session->RunProfile.RunMode),
                 Expedition::TierName(session->RunProfile.Difficulty)), Note);
            bool inside = Expedition::SameInstance(session->MapId, session->InstanceId,
                                                    player->GetMapId(), player->GetInstanceId());
            MenuLine(player, inside ? "Teleport Out — keep this expedition"
                 : "Teleport Back In — resume this expedition",
                 inside ? Out : In);
            MenuLine(player, "End Expedition — leader only; progress will be lost", Leave);
        }
        else if (sRoguelikeMgr->IsPlayerInRun(player->GetGUID()))
            MenuLine(player, "End Roguelike Run", QuitLegacy);
        else
        {
            MenuLine(player, "Begin a Random Expedition", Begin);
            if (sDMConfig->IsRoguelikeEnabled() && !GetExpeditionSettings().Enabled)
                MenuLine(player, "Legacy Roguelike — consecutive party dungeons", LegacyRoguelike);
        }
        MenuLine(player, "How expeditions work", Info);
        MenuLine(player, "My statistics and records", StatisticsAction);
        Finish(player, creature);
    }

    void ShowModes(Player* player, Creature* creature)
    {
        MenuLine(player, "Choose your group size. Difficulty is selected next.", Note);
        for (uint32 mode = 0; mode < 3; ++mode)
            MenuLine(player, Expedition::ModeName(Expedition::Mode(mode)), ModeBase + mode);

        MenuLine(player, "Cancel", Main);
        Finish(player, creature);
    }

    void ShowTiers(Player* player, Creature* creature)
    {
        auto selection = ReadSelection(player);
        MenuLine(player, Expedition::ModeName(selection.Mode), Note);
        std::string error;
        auto players = CollectExpeditionMembers(player, error);
        if (error.empty())
            error = ExpeditionGroupFailure(player, selection.Mode);

        auto snapshot = SnapshotExpeditionMembers(players);
        if (!error.empty())
            MenuLine(player, error, Note);

        for (uint32 tier = 0; tier < 3; ++tier)
        {
            auto profile = GetExpeditionProfile(selection.Mode, Expedition::Tier(tier));
            std::string failure = error.empty() ? Expedition::EntryFailure(profile, snapshot) : error;
            std::string label = Acore::StringFormat("{} — level {}+, group iLvl {:.0f}+, member iLvl {:.0f}+",
                Expedition::TierName(Expedition::Tier(tier)), profile.Entry.MinLevel,
                profile.Entry.MinAverageItemLevel, profile.Entry.MinMemberItemLevel);
            if (!failure.empty())
                label = "[Locked] " + label + "\n" + failure;

            MenuLine(player, label, failure.empty() ? TierBase + tier : Note);
        }
        MenuLine(player, "Back — group size", BackModes);
        Finish(player, creature);
    }

    void ShowReview(Player* player, Creature* creature)
    {
        auto selection = ReadSelection(player);
        auto profile = GetExpeditionProfile(selection.Mode, selection.Tier);
        std::string error;
        auto players = CollectExpeditionMembers(player, error);
        if (error.empty())
            error = ExpeditionGroupFailure(player, selection.Mode);

        auto snapshot = SnapshotExpeditionMembers(players);
        MenuLine(player, Acore::StringFormat("{} / {}", Expedition::ModeName(selection.Mode),
             Expedition::TierName(selection.Tier)), Note);
        MenuLine(player, Acore::StringFormat("Group: {}/{} | Average level: {:.1f} | Equipped iLvl: {:.1f}",
             snapshot.Participants, Expedition::Capacity(selection.Mode), snapshot.AverageLevel,
             snapshot.AverageItemLevel), Note);
        auto band = Expedition::ResolveLootBand(profile, uint8(std::round(snapshot.AverageLevel)));
        MenuLine(player, Acore::StringFormat("Equipment rewards: iLvl {}-{}, limited by each recipient's level.",
             band.Minimum, band.Maximum), Note);
        MenuLine(player, Acore::StringFormat("Entry: {} level {}-{}, group iLvl {:.0f}+, member iLvl {:.0f}+",
             profile.Entry.UseAverageLevel ? "average" : "every member",
             profile.Entry.MinLevel, profile.Entry.MaxLevel, profile.Entry.MinAverageItemLevel,
             profile.Entry.MinMemberItemLevel), Note);
        MenuLine(player, "Location, enemies and boss abilities are randomized when you enter.", Note);
        if (error.empty())
            error = Expedition::EntryFailure(profile, snapshot);

        if (error.empty())
            MenuLine(player, "Enter Random Instance", Enter);
        else
            MenuLine(player, "Cannot enter: " + error, Note);

        MenuLine(player, "Back — difficulty", BackTiers);
        MenuLine(player, "Cancel", Main);
        Finish(player, creature);
    }
};

void AddSC_npc_dungeon_master()
{
    new npc_dungeon_master();
}
