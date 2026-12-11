/* mod-dungeon-master — phased generated-boss runtime, AGPL v3 */
#ifndef DM_ENCOUNTER_AI_H
#define DM_ENCOUNTER_AI_H

#include "DMEncounterPolicy.h"

#include <vector>

class Creature;
class CreatureAI;
namespace DungeonMaster
{
// Runtime SpellInfo validation is deliberately separate from the4748-entry research index.
std::vector<Expedition::Mechanic> AvailableEncounterMechanics();
CreatureAI* CreatePhasedEncounterAI(Creature* creature, Expedition::EncounterContext const& context,
    Expedition::EncounterSettings const& settings);
void RegisterEncounterMechanicScripts();
bool IsEncounterVisualHelper(uint64_t guid, uint32_t mapId, uint32_t instanceId);
std::string DescribePhasedEncounter(Creature* creature);
}
#endif
