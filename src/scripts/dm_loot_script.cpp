/* mod-dungeon-master — Native reward generation isolation, AGPL v3 */
#include "Creature.h"
#include "DMExpeditionRuntime.h"
#include "LootDefines.h"
#include "ScriptMgr.h"

using namespace DungeonMaster;
class dm_loot_script : public LootScript
{
public:
    dm_loot_script() : LootScript("dm_loot_script", {LOOTHOOK_CAN_GENERATE_CREATURE_LOOT}) { }
    bool CanGenerateCreatureLoot(Creature const* creature, LootType) override
    {
        // Includes unclaimed temporary creatures and retained hazard helpers.
        // Filled DM corpse loot is opened separately; this hook only rejects
        // native corpse/pickpocket/skinning generation and profession credit.
        return !creature || !IsExpeditionInstance(creature->GetInstanceId());
    }
};
void AddSC_dm_loot_script()
{
    new dm_loot_script();
}
