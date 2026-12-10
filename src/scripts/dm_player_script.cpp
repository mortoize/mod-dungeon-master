/*
 * mod-dungeon-master — dm_player_script.cpp
 * Player death handling: blocks spirit release, checks for wipe.
 */

#include "Creature.h"
#include "DMConfig.h"
#include "DungeonMasterMgr.h"
#include "Player.h"
#include "ScriptMgr.h"

using namespace DungeonMaster;

class dm_player_script : public PlayerScript
{
public:
    dm_player_script() : PlayerScript("dm_player_script") {}

    void OnPlayerKilledByCreature(Creature* /*killer*/, Player* player) override
    {
        if (!sDMConfig->IsEnabled() || !player)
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
