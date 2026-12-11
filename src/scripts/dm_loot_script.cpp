/* mod-dungeon-master — Native reward generation isolation, AGPL v3 */
#include "Creature.h"
#include "DungeonMasterMgr.h"
#include "LootDefines.h"
#include "ScriptMgr.h"

using namespace DungeonMaster;
class dm_loot_script : public LootScript
{
public:
    dm_loot_script() : LootScript("dm_loot_script", {LOOTHOOK_CAN_GENERATE_CREATURE_LOOT}) { }
    bool CanGenerateCreatureLoot(Creature const* creature, LootType) override
    {
        if (!creature || !DungeonMasterMgr::HasOwnedCreatures())
            return true;

        Expedition::ActorIdentity identity;
        Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId());
        return !session || !sDungeonMasterMgr->GetOwnedIdentity(creature->GetGUID(), creature->GetInstanceId(), identity)
            || !Expedition::Owns(identity, session->RunId, creature->GetMapId(), creature->GetInstanceId());
    }
};
void AddSC_dm_loot_script()
{
    new dm_loot_script();
}
