/* mod-dungeon-master — Durable personal reward delivery, AGPL v3 */
#ifndef DM_REWARD_SERVICE_H
#define DM_REWARD_SERVICE_H

#include "Define.h"
#include "ObjectGuid.h"

#include <string>

namespace DungeonMaster
{
struct Session;
struct SpawnedCreature;
enum class RewardKind : uint8 { Emblem = 1, CompletionEquipment = 2, CompletionGold = 3, RoguelikeEquipment = 4, RoguelikeGold = 5 };
void InitializeRewardService();
bool RewardServiceReady();
void JournalRun(Session const& session);
void JournalActorPlan(Session const& session, SpawnedCreature const& actor, std::string description);
void JournalRunResult(Session const& session);
void JournalRunEnd(Session const& session, bool success);
void BeginEncounterRewards(Session const& session, uint32 encounter, uint32 actor, uint32 entry);
void CommitEncounterRewards(bool completion);
void EarnReward(Session const& session, uint32 event, ObjectGuid recipient, RewardKind kind,
                uint32 item, uint32 amount, uint32 gold = 0, uint32 dailyCap = 0);
void UpdateRewardService(uint32 diff);
void ShutdownRewardService();
}
#endif
