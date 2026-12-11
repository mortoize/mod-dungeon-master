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

struct Member
{
    uint8_t Level = 1;
    float ItemLevel = 0.0f;
};

struct EntryRule
{
    uint8_t MinLevel = 1;
    uint8_t MaxLevel = 80;
    float MinAverageItemLevel = 0.0f;
    float MinMemberItemLevel = 0.0f;
    uint32_t MinParticipants = 1;
    uint8_t MaxLevelSpread = 79;
    bool UseAverageLevel = false;
};

struct Profile
{
    Mode RunMode = Mode::Party;
    Tier Difficulty = Tier::Normal;
    EntryRule Entry;
    float HealthMultiplier = 1.0f;
    float DamageMultiplier = 1.0f;
    float GearReference = 0.0f;
    float GearMin = 0.90f;
    float GearMax = 1.15f;
    uint16_t LootMin = 187;
    uint16_t LootMax = 200;
    uint8_t BossDrops = 2;
    uint32_t GoldCap = 1000000;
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
};

Profile DefaultProfile(Mode mode, Tier tier);
Snapshot Summarize(std::vector<Member> const& members);
bool ValidateProfile(Profile const& profile);
std::string EntryFailure(Profile const& profile, Snapshot const& snapshot);
float GearMultiplier(Profile const& profile, Snapshot const& snapshot);
float HealthMultiplier(Profile const& profile, Snapshot const& snapshot);
float DamageMultiplier(Profile const& profile, Snapshot const& snapshot);

struct LootBand
{
    uint16_t Minimum = 0;
    uint16_t Maximum = 0;
};
LootBand ResolveLootBand(Profile const& profile, uint8_t level);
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
