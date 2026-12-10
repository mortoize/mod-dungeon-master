/* mod-dungeon-master — Expedition runtime, AGPL v3 */
#ifndef DM_EXPEDITION_RUNTIME_H
#define DM_EXPEDITION_RUNTIME_H

#include "DMExpeditionPolicy.h"
#include "Define.h"

#include <array>
#include <string>
#include <vector>

class Creature;
class CreatureAI;
class Player;
namespace DungeonMaster
{
struct Session;
struct ExpeditionSettings
{
    std::array<std::array<Expedition::Profile, 3>, 3> Profiles;
    uint32 EmptyGraceSeconds = 900;
    uint32 TeleportCooldownSeconds = 5;
    uint32 MaximumMobs = 160;
    bool Enabled = true;
};
void LoadExpeditionSettings();
void RecoverOrphanedExpeditionBinds(Player* player);
ExpeditionSettings const& GetExpeditionSettings();
Expedition::Profile GetExpeditionProfile(Expedition::Mode mode, Expedition::Tier tier);
std::string ExpeditionGroupFailure(Player* leader, Expedition::Mode mode);
std::vector<Player*> CollectExpeditionMembers(Player* leader, std::string& failure);
Expedition::Snapshot SnapshotExpeditionMembers(std::vector<Player*> const& players);
bool IsExpeditionInstance(uint32 instanceId);
void ReserveExpeditionInstance(uint32 instanceId);
void ReleaseExpeditionInstance(uint32 instanceId);
CreatureAI* CreateExpeditionOverrideAI(Creature* creature);
CreatureAI* CreateGeneratedTrashAI(Creature* creature);
CreatureAI* CreateGeneratedBossAI(Creature* creature, Session const& session);
bool HasUsableGeneratedModel(uint32 entry);
bool ChooseGeneratedDisplay(Creature* creature, Session const& session);
bool FitGeneratedCreature(Creature* creature, bool boss);
void ReapplyOwnedVisual(Creature* creature);
void SetGeneratedWeaponDamage(Creature* creature, float minimum, float maximum);
void LoadGeneratedModelBounds();
void RegisterExpeditionRuntimeScripts();
}
#endif
