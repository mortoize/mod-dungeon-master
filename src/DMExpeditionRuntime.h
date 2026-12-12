/* mod-dungeon-master — Expedition runtime, AGPL v3 */
#ifndef DM_EXPEDITION_RUNTIME_H
#define DM_EXPEDITION_RUNTIME_H

#include "DMEncounterPolicy.h"
#include "DMExpeditionPolicy.h"
#include "DMMapProfile.h"
#include "DMRunPolicy.h"
#include "Define.h"
#include "ObjectGuid.h"

#include <array>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Creature;
class CreatureAI;
class Map;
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
    Expedition::RunRules Rules;
    Expedition::EncounterSettings EncounterRules;
    Expedition::GeometrySettings GeometryRules;
    std::array<std::array<Expedition::EmblemRule, 3>, 3> Emblems;
    std::unordered_map<uint32, std::pair<uint32, uint32>> BossCounts;
    std::unordered_set<uint32> DisabledMaps;
    bool Enabled = true;
};
void LoadExpeditionSettings();
bool IsDungeonMasterBot(Player* player);
void ForgetDungeonMasterMenu(ObjectGuid player);
void RecoverOrphanedExpeditionBinds(Player* player);
ExpeditionSettings const& GetExpeditionSettings();
Expedition::Profile GetExpeditionProfile(Expedition::Mode mode, Expedition::Tier tier);
std::string ExpeditionAdmissionFailure(Expedition::Profile const& profile, Expedition::Snapshot const& snapshot);
std::string ExpeditionGroupFailure(Player* leader, Expedition::Mode mode);
std::string ExpeditionMemberFailure(Expedition::Profile const& profile, std::vector<Player*> const& members);
std::vector<Player*> CollectExpeditionMembers(Player* leader, std::string& failure);
Expedition::Snapshot SnapshotExpeditionMembers(std::vector<Player*> const& players);
bool IsExpeditionInstance(uint32 instanceId);
void ReserveExpeditionInstance(uint32 instanceId);
void ReleaseExpeditionInstance(uint32 instanceId);
CreatureAI* CreateExpeditionOverrideAI(Creature* creature);
CreatureAI* CreateGeneratedTrashAI(Creature* creature);
bool ValidateGeneratedEncounterPlan(Creature* creature, Session const& session);
CreatureAI* CreateGeneratedBossAI(Creature* creature, Session const& session);
bool HasUsableGeneratedModel(uint32 entry);
bool ChooseGeneratedDisplay(Creature* creature, Session const& session, uint64 actorSeed = 0, uint32 variant = 0);
[[nodiscard]] Creature* NormalizeGeneratedCombatActor(Creature* creature);
bool CanActivateGeneratedEncounter(Creature* creature, uint32 encounterId);
bool CanActivateGeneratedEncounter(Map* map, uint32 encounterId);
void SetGeneratedEncounterState(Creature* creature, uint32 encounterId, Expedition::EncounterStatus state);
bool FitGeneratedCreature(Creature* creature, bool boss, float minimumMovementRadius = .5f, std::string* failure = nullptr);
void ReapplyOwnedVisual(Creature* creature);
void SetGeneratedVitalStats(Creature* creature, uint32 health, uint32 armor);
void SetGeneratedWeaponDamage(Creature* creature, float minimum, float maximum);
void LoadGeneratedModelBounds();
void RegisterExpeditionRuntimeScripts();
}
#endif
