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
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"

#include <algorithm>

using namespace DungeonMaster;

class dm_player_script : public PlayerScript
{
public:
    dm_player_script() : PlayerScript("dm_player_script") {}

    void OnPlayerLogin(Player* player) override
    {
        player->RemoveAurasDueToSpell(60000);
        RecoverOrphanedExpeditionBinds(player);
    }
    void OnPlayerLogout(Player* player) override { ForgetDungeonMasterMenu(player->GetGUID()); }

    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* victim, uint8) override
    {
        Creature* creature = victim ? victim->ToCreature() : nullptr;
        Session* session = player ? sDungeonMasterMgr->GetSessionByPlayer(player->GetGUID()) : nullptr;
        if (!creature || !session || !Expedition::SameInstance(session->MapId, session->InstanceId,
            creature->GetMapId(), creature->GetInstanceId()))
            return;

        for (auto const& actor : session->SpawnedCreatures)
            if (actor.Guid == creature->GetGUID() && Expedition::Rewardable(actor.Identity.Role))
            {
                amount = uint32(std::clamp<double>(amount * session->Rules.ExperienceMultiplier, 0, UINT32_MAX));
                return;
            }
    }

    void OnPlayerBeforeSendLoot(Player* player, ObjectGuid source, Loot* loot) override
    {
        if (!player || !loot || loot->loot_type == LOOT_CORPSE || !DungeonMasterMgr::HasOwnedCreatures())
            return;

        Creature* creature = ObjectAccessor::GetCreature(*player, source);
        if (!creature)
            return;

        Expedition::ActorIdentity identity;
        Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId());
        if (session && sDungeonMasterMgr->GetOwnedIdentity(source, creature->GetInstanceId(), identity)
            && Expedition::Owns(identity, session->RunId, creature->GetMapId(), creature->GetInstanceId()))
            loot->clear();
    }

    bool OnPlayerCanJoinLfg(Player* player, uint8, std::set<uint32>&, std::string const&) override
    {
        if (!player)
            return true;

        auto hasRun = [](ObjectGuid guid)
        {
            Session* session = sDungeonMasterMgr->GetSessionByPlayer(guid);
            return session && IsExpeditionInstance(session->InstanceId);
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

        if (!Expedition::SameInstance(session->MapId, session->InstanceId,
            player->GetMapId(), player->GetInstanceId()))
            return;

        sDungeonMasterMgr->HandlePlayerDeath(player, session);
    }
};

void AddSC_dm_player_script()
{
    new dm_player_script();
}
