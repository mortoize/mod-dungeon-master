/*
 * mod-dungeon-master — dm_player_script.cpp
 * Player death handling: blocks spirit release, checks for wipe.
 */

#include "Chat.h"
#include "Creature.h"
#include "DMConfig.h"
#include "DMExpeditionRuntime.h"
#include "DungeonMasterMgr.h"
#include "Group.h"
#include "Player.h"
#include "ScriptMgr.h"

using namespace DungeonMaster;

class dm_player_script : public PlayerScript
{
public:
    dm_player_script() : PlayerScript("dm_player_script") {}

    void OnPlayerLogin(Player* player) override { RecoverOrphanedExpeditionBinds(player); }

    bool OnPlayerCanJoinLfg(Player* player, uint8, std::set<uint32>&, std::string const&) override
    {
        if (!player)
            return true;

        auto hasRun = [](ObjectGuid guid)
        {
            Session* session = sDungeonMasterMgr->GetSessionByPlayer(guid);
            return session && session->ExpeditionRun;
        };
        bool blocked = hasRun(player->GetGUID());
        if (Group* group = player->GetGroup())
            for (auto const& slot : group->GetMemberSlots())
                blocked = blocked || hasRun(slot.guid);

        if (blocked)
            ChatHandler(player->GetSession()).SendSysMessage(
                "Finish your group's Dungeon Master expedition before joining Dungeon Finder.");

        return !blocked;
    }

    void OnPlayerKilledByCreature(Creature* /*killer*/, Player* player) override
    {
        if (!player || (!sDMConfig->IsEnabled() && !DungeonMasterMgr::HasOwnedCreatures()))
            return;

        Session* session = sDungeonMasterMgr->GetSessionByPlayer(player->GetGUID());
        if (!session || !session->IsActive())
            return;

        if (player->GetMapId() != session->MapId || (session->ExpeditionRun
            && player->GetInstanceId() != session->InstanceId))
            return;

        sDungeonMasterMgr->HandlePlayerDeath(player, session);
    }
};

void AddSC_dm_player_script()
{
    new dm_player_script();
}
