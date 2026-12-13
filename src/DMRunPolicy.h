/* mod-dungeon-master — Run ownership and reward policy, AGPL v3 */
#ifndef DM_RUN_POLICY_H
#define DM_RUN_POLICY_H

#include "DMExpeditionPolicy.h"
#include "DMGearPolicy.h"
#include "DMPursuitPolicy.h"

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>

namespace DungeonMaster::Expedition
{
enum class ActorLife : uint8_t { Planned, Alive, Unloaded, DeadConfirmed, Despawned, Cleanup };
enum class ActorRole : uint8_t { Trash, Boss, Rare, Add, Environment };
struct ActorIdentity
{
    uint64_t Run = 0;
    uint32_t Map = 0;
    uint32_t Instance = 0;
    uint32_t Actor = 0;
    uint32_t Encounter = 0;
    ActorRole Role = ActorRole::Trash;
};
bool Owns(ActorIdentity const& actor, uint64_t run, uint32_t map, uint32_t instance);
bool ConfirmActorDeath(ActorLife& state, bool objectPresent, bool actuallyDead);
bool Rewardable(ActorRole role);
std::string AdmissionFailure(uint8_t minimumLevel, Snapshot const& snapshot);

struct ParticipantPresence
{
    uint32_t Map = 0;
    uint32_t Instance = 0;
    bool Online = false;
    bool Bot = false;
    bool ReturnAllowed = false;
};
bool KeepsRunPresent(ParticipantPresence const& participant, uint32_t map, uint32_t instance);
bool CanAdvanceFloor(bool complete, bool confirmed, uint32_t pendingEvents);
float SpellTemplateAdjustment(bool generatedBudget, uint8_t targetLevel, uint8_t templateLevel,
    float targetBaseDamage, float templateBaseDamage, float soloMultiplier);

// Source appearances come from the complete researched dungeon/raid roster,
// independently of which destination maps are currently enabled.
std::vector<std::pair<uint32_t, uint32_t>> BossSourceRoster();

uint32_t LimitActorHit(uint32_t damage, uint32_t maximumHealth, float maximumFraction, bool finalDamage = true);
uint32_t RebudgetHealth(uint32_t health, uint32_t previousMaximum, uint32_t maximum, bool freshPull);
float GroupBossLevelFactor(Profile const& profile, Snapshot const& snapshot, bool health);
bool GearReferenceLevelAllowed(uint8_t previous, uint8_t current);
Gear::Assessment MergeGearHighWater(Gear::Assessment const& previous, Gear::Assessment const& current);

struct ActorBaseStats
{
    bool Available = false;
    float Health = 0;
    float Damage = 0;
    float AttackPower = 0;
    uint32_t Armor = 0;
};
struct ActorBudget
{
    bool Valid = false;
    uint32_t Health = 1;
    float DamageMinimum = 1;
    float DamageMaximum = 1;
    uint32_t Armor = 0;
};
ActorBaseStats TargetLevelBaseStats(uint8_t level, std::array<float, 3> const& health,
    std::array<float, 3> const& damage, float attackPower, uint32_t armor, uint8_t transitionLevels);
uint8_t GeneratedActorLevel(uint8_t referenceLevel, uint8_t maximumParticipantLevel,
    Tier tier, bool boss, ScalingSettings const& settings);
ActorBaseStats ExtendBossBaseStats(uint8_t level, ActorBaseStats const& at80, ActorBaseStats const& at83);
ActorBudget BuildActorBudget(uint8_t level, ActorBaseStats const& base, float healthFactor,
    float damageFactor, float armorFactor = 1);
std::vector<uint32_t> BossTemplateOrder(std::vector<uint32_t> eligible, uint32_t initialEntry,
    uint64_t runSeed, uint32_t encounter, uint32_t maximumCandidates = 8);
uint32_t FirstPreparedBossTemplate(std::vector<uint32_t> const& order,
    std::function<bool(uint32_t)> const& prepare);

bool ActorActivationAllowed(bool boss, uint32_t maximumActors, uint32_t activeActors, uint32_t pendingBosses);

// Checked after the synchronous summoning factory has had a chance to claim its actor.
enum class SummonDisposition : uint8_t { External, Owned, Visual, Environment, Quarantine };
struct DeferredSummon
{
    uint64_t Run = 0;
    uint32_t Map = 0;
    uint32_t Instance = 0;
    bool Private = false;
    bool PlayerControlled = false;
    ActorIdentity Identity;
    bool VisualHelper = false;
    bool ReviewedEnvironment = false;
};
SummonDisposition ClassifyDeferredSummon(DeferredSummon const& summon);

class EncounterCommitOrder
{
public:
    bool Enqueue(uint64_t run, uint32_t encounter);
    bool Start(uint64_t run, uint32_t encounter);
    bool Finish(uint64_t run, uint32_t encounter, bool committed);
private:
    std::map<uint64_t, std::deque<uint32_t>> _events;
    std::set<uint64_t> _inFlight;
};

struct EmblemRule
{
    bool Enabled = true;
    bool BotRecipients = false;
    uint8_t MinimumEncounterLevel = 80;
    uint8_t MinimumPlayerLevel = 80;
    uint32_t Item = 47241;
    uint32_t PerBoss = 1;
    uint32_t Completion = 2;
    uint32_t DailyCap = 0;
};
EmblemRule DefaultEmblemRule(Mode mode);
uint32_t EmblemCount(EmblemRule const& rule, uint8_t encounterLevel, uint8_t playerLevel,
                     bool bot, bool completion);
uint32_t ApplyDailyCap(uint32_t requested, uint32_t alreadyEarned, uint32_t cap);
struct LegacyRewardBudget
{
    uint8_t EpicItems = 0;
    uint8_t RareItems = 0;
    uint8_t UncommonItems = 0;
    uint32_t BonusEpicChance = 0;
    uint32_t Gold = 0;
};
LegacyRewardBudget LegacyEndRewards(uint32_t tier, uint8_t level);
float LegacyFloorScale(uint32_t tier, float growth, uint32_t threshold, float factor);

struct RunRules
{
    bool Valid = true;
    ScalingSettings Scaling;
    PursuitSettings Pursuit;
    uint32_t TimeLimitSeconds = 0;
    uint32_t LegacyBossCount = 1;
    float LegacyMobDensity = 1;
    uint32_t RogueTransitionDelaySeconds = 30;
    uint32_t LegacyRunGoldCap = 100000000;
    uint32_t CooldownSeconds = 300;
    uint32_t EmptyGraceSeconds = 900;
    uint32_t CompletionDelaySeconds = 30;
    uint32_t TeleportCooldownSeconds = 5;
    uint32_t MaximumMobs = 160;
    uint32_t MaximumWipes = 0;
    uint8_t AdmissionMinimum = 10;
    bool RespawnAtStart = true;
    bool AnnounceCompletion = true;
    float BossHealthMultiplier = 24.0f;
    float BossDamageMultiplier = 8.0f;
    float EliteHealthMultiplier = 2.0f;
    float EliteDamageMultiplier = 1.5f;
    float ExperienceMultiplier = 1.0f;
    float LegacyRewardMultiplier = 1.0f;
    float SoloMultiplier = .5f;
    float PerPlayerHealth = .25f;
    float PerPlayerDamage = .10f;
    uint32_t CompletionRareChance = 40;
    uint32_t CompletionEpicChance = 15;
    float RareHealthMultiplier = 4.0f;
    float RareDamageMultiplier = 2.0f;
    float AggroRadius = 30.0f;
    uint32_t RecentEntryLimit = 12;
    uint32_t ItemChance = 80;
    uint32_t EliteChance = 20;
    uint32_t RareChance = 5;
    uint32_t GoldBase = 50000;
    uint32_t GoldPerMob = 50;
    uint32_t GoldPerBoss = 10000;
    std::array<float, 11> ModelScales{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    EmblemRule Emblems;
};
}
#endif
