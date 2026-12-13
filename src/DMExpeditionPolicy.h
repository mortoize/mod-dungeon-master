/* mod-dungeon-master — Expedition rules, AGPL v3 */
#ifndef DM_EXPEDITION_POLICY_H
#define DM_EXPEDITION_POLICY_H

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace DungeonMaster::Expedition
{
enum class Mode : uint8_t { Party = 0, Raid10 = 1, Raid25 = 2 };
enum class Tier : uint8_t { Normal = 0, Heroic = 1, Mythic = 2 };
uint32_t Capacity(Mode mode);
char const* ModeName(Mode mode);
char const* TierName(Tier tier);
Mode ModeForGroup(bool raid, uint8_t nativeRaidDifficulty);
bool MapSupportsMode(Mode mode, bool raid, uint32_t maximumPlayers);

struct Member
{
    uint8_t Level = 1;
    float ItemLevel = 0.0f;
};

enum class GearGateMode : uint8_t { Off, AbsoluteItemLevel, LevelRelative };

struct EntryRule
{
    uint8_t MinLevel = 1;
    uint8_t MaxLevel = 80;
    float MinAverageItemLevel = 0.0f;
    float MinMemberItemLevel = 0.0f;
    uint32_t MinParticipants = 1;
    uint8_t MaxLevelSpread = 79;
    bool UseAverageLevel = false;
    GearGateMode GearGate = GearGateMode::LevelRelative;
    float MinAverageReadiness = 0;
    float MinMemberReadiness = 0;
};

enum class GearCurve : uint8_t { EffectivePower, ItemLevel, Off };
struct ScalingSettings
{
    uint32_t Version = 3;
    GearCurve Curve = GearCurve::EffectivePower;
    float HealthPowerExponent = 1.35f;
    float DamagePowerExponent = .60f;
    float HealthMinimum = .75f;
    float HealthMaximum = 4;
    float DamageMinimum = .90f;
    float DamageMaximum = 3;
    float ItemLevelHealthGrowth = 1.20f;
    float ItemLevelDamageGrowth = 1.08f;
    std::array<float, 10> ItemLevelReferences{5, 14, 23, 33, 43, 53, 70, 115, 160, 200};
    float ItemLevelStepMinimum = 3;
    float ItemLevelStepMaximum = 13;
    float ItemLevelStepRatio = .15f;
    float BaseArmorMultiplier = 1;
    float GroupBossHealthMinimum = .25f;
    float GroupBossDamageMinimum = .25f;
    float GroupBossLevelExponent = 1.2f;
    std::array<float, 3> ModeHealth{2, 4.5f, 11};
    std::array<float, 3> ModeDamage{1.4f, 1.9f, 3.4f};
    float PartyHealthExponent = .85f;
    float PartyDamageExponent = .30f;
    float SoloHealth = .15f;
    float SoloDamage = .25f;
    float SoloDamageLowLevel = .03f;
    float SoloDamageLevelExponent = 2;
    std::array<float, 3> ActorHitPercent{.20f, .30f, .40f};
    uint8_t ExpansionTransitionLevels = 5;
    uint8_t CanonicalUnitClass = 1;
    std::array<uint8_t, 3> BossLevelOffsets{3, 4, 5};
    bool PreventCombatUpgrades = true;
    float EnvironmentGearExponent = .25f;
    float EnvironmentFloorExponent = .20f;
    float EnvironmentMaximumMultiplier = 2.5f;
    float EnvironmentLevelExponent = 1.5f;
    float EnvironmentMinimumLevelScale = .05f;
    float EnvironmentHitPercent = .03f;
    float EnvironmentWindowPercent = .12f;
    uint32_t EnvironmentWindowMs = 1000;
    std::array<float, 3> EnvironmentTier{1, 1.35f, 1.75f};
    float PetHitPercent = .35f;
};
bool ValidateScalingSettings(ScalingSettings const& settings);

struct ScalingContext
{
    uint32_t Version = 3;
    bool Valid = false;
    uint8_t Level = 0;
    uint32_t Participants = 0;
    float HealthGear = 1;
    float DamageGear = 1;
    float Health = 1;
    float Damage = 1;
    float OffensivePower = 1;
    float DurabilityPower = 1;
    float AverageReadiness = 100;
    float MinimumReadiness = 100;
    float ReferenceItemLevel = 0;
    float ItemLevelStep = 0;
    uint64_t Fingerprint = 0;
    uint64_t Epoch = 0;
};

struct HazardWindow
{
    bool Active = false;
    uint64_t StartedAt = 0;
    uint64_t Spent = 0;
};
uint32_t LimitHazardDamage(uint32_t damage, uint32_t maximumHealth, uint64_t now,
    float hitPercent, float windowPercent, uint32_t windowMs, HazardWindow& window);
bool EquipmentGuardActive(bool enabled, GearCurve curve, bool activePull,
    bool returnAllowed = true, bool insideRun = true);
bool CombatUpgradeAllowed(float currentOffense, float currentDurability, float pullOffense, float pullDurability);

struct Profile
{
    Mode RunMode = Mode::Party;
    Tier Difficulty = Tier::Normal;
    EntryRule Entry;
    ScalingSettings Scaling;
    float HealthMultiplier = 1.0f;
    float DamageMultiplier = 1.0f;
    float GearReference = 0.0f;
    float GearMin = 0.90f;
    float GearMax = 1.15f;
    uint16_t LootMin = 187;
    uint16_t LootMax = 200;
    uint8_t BossDrops = 2;
    uint32_t GoldCap = 1000000;
    bool AdaptiveLoot = true;
    bool Enabled = true;
};

struct Snapshot
{
    float AverageLevel = 0.0f;
    float AverageItemLevel = 0.0f;
    uint8_t MinimumLevel = 0;
    uint8_t MaximumLevel = 0;
    float MinimumItemLevel = 0.0f;
    uint32_t Participants = 0;
    bool GearValid = false;
    float AverageReadiness = 100;
    float MinimumReadiness = 100;
    float OffensivePower = 1;
    float DurabilityPower = 1;
    uint64_t GearFingerprint = 0;
};

Profile DefaultProfile(Mode mode, Tier tier);
Snapshot Summarize(std::vector<Member> const& members);
bool ValidateProfile(Profile const& profile);
bool ValidateDifficultyOrder(std::array<Profile, 3> const& profiles);
bool ValidateGearGate(EntryRule const& rule);
std::string EntryFailure(Profile const& profile, Snapshot const& snapshot);
float GearMultiplier(Profile const& profile, Snapshot const& snapshot);
float HealthGearMultiplier(Profile const& profile, Snapshot const& snapshot);
float DamageGearMultiplier(Profile const& profile, Snapshot const& snapshot);
ScalingContext MakeScalingContext(Profile const& profile, Snapshot const& snapshot, uint64_t epoch = 0);
float HealthMultiplier(Profile const& profile, Snapshot const& snapshot);
float DamageMultiplier(Profile const& profile, Snapshot const& snapshot);

struct LootBand
{
    uint16_t Minimum = 0;
    uint16_t Maximum = 0;
};
LootBand ResolveLootBand(Profile const& profile, uint8_t level);
LootBand ResolveAdaptiveLootBand(Profile const& profile, uint8_t level, float readiness);
bool AllowsItem(LootBand band, uint8_t playerLevel, uint32_t requiredLevel, uint32_t itemLevel);

// A counter stream makes generated choices reproducible without sharing the combat RNG.
class RandomStream
{
public:
    explicit RandomStream(uint64_t seed = 1, uint64_t salt = 0) : _seed(seed ^ salt) { }
    uint32_t Next(uint32_t upperExclusive);
private:
    uint64_t _seed;
    uint64_t _counter = 0;
};

enum class Ability : uint8_t { Firebolt, Frostbolt, Shadowbolt, Cleave, Flamestrike, Recovery, Reinforcements };
struct BossProfile
{
    std::vector<Ability> Abilities;
    uint32_t IntervalMs = 8000;
    uint8_t PhasePercent = 45;
    uint8_t AddCount = 1;
    uint8_t Archetype = 0;
};
BossProfile GenerateBossProfile(uint64_t seed, Tier tier, uint8_t level, Mode mode, bool largeArena);

struct VisualScaleLimit
{
    uint32_t DisplayId = 0;
    float MaximumScale = 0;
    float MaximumReach = 2;
    float MovementRadius = 0;
    float MaximumBoundingRadius = 0;
    float BoundingRadius(uint32_t displayId, float scale) const;
    float Apply(uint32_t displayId, float requested) const;
};

struct ModelExtent
{
    float Height = 0;
    float Width = 0;
};
ModelExtent OriginCenteredExtent(std::array<float, 6> const& box);
ModelExtent ModelExtentFromMetadata(float collisionHeight, float collisionHalfWidth, float factor, ModelExtent visual);

// Return zero when metadata is unusable or the model cannot fit at a usable scale.
float FitActorScale(float currentScale, float currentHeight, float currentWidth,
                    float roomHeight, float roomWidth, float desiredHeight, float maximumScale = 2.0f);

// Source anchors can round just below collision triangles. Query from bounded headroom,
// but accept only a nearby verified floor; never substitute an unchecked source Z.
std::optional<float> ProbeNearbyFloor(float sourceZ, float maximumDelta,
    std::function<float(float)> const& queryHeight);

struct RoomSlot
{
    float X = 0;
    float Y = 0;
    float Z = 0;
    float RouteDistance = 0;
    bool Encounter = false;
};
std::vector<uint32_t> ChooseBossSlots(std::vector<RoomSlot> const& slots, uint32_t count, float separation);

struct TeleportState
{
    bool Active = true;
    bool Member = true;
    bool Alive = true;
    bool Combat = false;
    bool Encounter = false;
    bool Falling = false;
    bool Vehicle = false;
    bool Pending = false;
};
std::string TeleportFailure(TeleportState const& state);
bool SameInstance(uint32_t expectedMap, uint32_t expectedInstance, uint32_t map, uint32_t instance);
bool EmptyRunExpired(uint64_t now, uint64_t emptySince, uint32_t graceSeconds);
}
#endif
