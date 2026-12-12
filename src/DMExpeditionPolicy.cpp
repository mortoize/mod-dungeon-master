/* mod-dungeon-master — Expedition rules, AGPL v3 */
#include "DMExpeditionPolicy.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace DungeonMaster::Expedition
{
uint32_t Capacity(Mode mode)
{
    switch (mode)
    {
        case Mode::Party: return 5;
        case Mode::Raid10: return 10;
        case Mode::Raid25: return 25;
    }
    return 0;
}

char const* ModeName(Mode mode)
{
    switch (mode)
    {
        case Mode::Party: return "Party (1-5 players)";
        case Mode::Raid10: return "Raid (10 players)";
        case Mode::Raid25: return "Raid (25 players)";
    }
    return "Unknown";
}

char const* TierName(Tier tier)
{
    switch (tier)
    {
        case Tier::Normal: return "Normal";
        case Tier::Heroic: return "Heroic";
        case Tier::Mythic: return "Mythic";
    }
    return "Unknown";
}

Profile DefaultProfile(Mode mode, Tier tier)
{
    Profile profile;
    profile.RunMode = mode;
    profile.Difficulty = tier;
    uint32_t m = static_cast<uint32_t>(mode);
    uint32_t t = static_cast<uint32_t>(tier);
    if (!Capacity(mode) || t > 2)
    {
        profile.Enabled = false;
        return profile;
    }
    static constexpr uint8_t partyMinimum[] = {10, 15, 20};
    profile.Entry.MinLevel = mode == Mode::Party ? partyMinimum[t] : 80;
    profile.Entry.MaxLevelSpread = tier == Tier::Normal ? 10 : 5;
    profile.Entry.MinAverageReadiness = tier == Tier::Heroic ? 110 : tier == Tier::Mythic ? 125 : 0;
    profile.Entry.MinMemberReadiness = tier == Tier::Heroic ? 95 : tier == Tier::Mythic ? 110 : 0;
    profile.Entry.MinParticipants = mode == Mode::Party ? 1 : Capacity(mode);
    profile.Entry.MinAverageItemLevel = mode == Mode::Party ? 0.0f : float(187 + m * 13 + t * 13);
    profile.HealthMultiplier = 1.0f + t * 0.55f;
    profile.DamageMultiplier = 1.0f + t * 0.25f;
    profile.GearReference = 0; // Admission thresholds never choose the combat reference.
    static constexpr uint16_t minimum[3][3] = {{187, 200, 219}, {200, 219, 239}, {213, 232, 251}};
    static constexpr uint16_t maximum[3][3] = {{200, 219, 232}, {219, 239, 251}, {232, 251, 264}};
    profile.LootMin = minimum[m][t];
    profile.LootMax = maximum[m][t];
    profile.BossDrops = static_cast<uint8_t>(2 + m + t);
    return profile;
}

Snapshot Summarize(std::vector<Member> const& members)
{
    Snapshot snapshot;
    if (members.empty())
        return snapshot;

    snapshot.MinimumLevel = 80;
    snapshot.MinimumItemLevel = std::numeric_limits<float>::max();
    for (auto const& member : members)
    {
        if (!member.Level || member.Level > 80 || !std::isfinite(member.ItemLevel) || member.ItemLevel < 0)
            return {};

        snapshot.AverageLevel += member.Level;
        snapshot.AverageItemLevel += member.ItemLevel;
        snapshot.MinimumLevel = std::min(snapshot.MinimumLevel, member.Level);
        snapshot.MaximumLevel = std::max(snapshot.MaximumLevel, member.Level);
        snapshot.MinimumItemLevel = std::min(snapshot.MinimumItemLevel, member.ItemLevel);
    }
    snapshot.Participants = static_cast<uint32_t>(members.size());
    snapshot.AverageLevel /= snapshot.Participants;
    snapshot.AverageItemLevel /= snapshot.Participants;
    return snapshot;
}

bool ValidateProfile(Profile const& p)
{
    if (!ValidateScalingSettings(p.Scaling))
        return false;

    return ValidateGearGate(p.Entry) && Capacity(p.RunMode) && static_cast<uint32_t>(p.Difficulty) <= 2
        && p.Entry.MinLevel >= 1 && p.Entry.MaxLevel <= 80 && p.Entry.MinLevel <= p.Entry.MaxLevel
        && p.Entry.MinParticipants >= 1 && p.Entry.MinParticipants <= Capacity(p.RunMode)
        && p.Entry.MaxLevelSpread <= 79
        && std::isfinite(p.Entry.MinAverageItemLevel) && p.Entry.MinAverageItemLevel >= 0
        && std::isfinite(p.Entry.MinMemberItemLevel) && p.Entry.MinMemberItemLevel >= 0
        && std::isfinite(p.HealthMultiplier) && p.HealthMultiplier >= 0.1f && p.HealthMultiplier <= 20
        && std::isfinite(p.DamageMultiplier) && p.DamageMultiplier >= 0.1f && p.DamageMultiplier <= 10
        && std::isfinite(p.GearReference) && p.GearReference >= 0
        && std::isfinite(p.GearMin) && std::isfinite(p.GearMax)
        && p.GearMin >= 0.5f && p.GearMin <= 1 && p.GearMax >= 1 && p.GearMax <= 2
        && p.LootMin >= 1 && p.LootMin <= p.LootMax && p.LootMax <= 284
        && p.BossDrops >= 1 && p.BossDrops <= 8 && p.GoldCap <= 100000000;
}

bool EquipmentGuardActive(bool enabled, GearCurve curve, bool activePull, bool returnAllowed, bool insideRun)
{
    return enabled && activePull && curve != GearCurve::Off && (returnAllowed || insideRun);
}

bool ValidateDifficultyOrder(std::array<Profile, 3> const& profiles)
{
    Profile const* previous = nullptr;
    for (uint8_t i = 0; i < profiles.size(); ++i)
    {
        auto const& current = profiles[i];
        if (!current.Enabled)
            continue;

        if (!ValidateProfile(current) || uint8_t(current.Difficulty) != i)
            return false;

        if (previous && (current.HealthMultiplier <= previous->HealthMultiplier
            || current.DamageMultiplier <= previous->DamageMultiplier
            || current.RunMode != previous->RunMode
            || (current.Scaling.Curve == GearCurve::ItemLevel && current.GearReference != previous->GearReference)))
            return false;

        previous = &current;
    }
    return true;
}

bool ValidateGearGate(EntryRule const& rule)
{
    return uint8_t(rule.GearGate) <= uint8_t(GearGateMode::LevelRelative)
        && std::isfinite(rule.MinAverageReadiness) && rule.MinAverageReadiness >= 0
        && rule.MinAverageReadiness <= 500 && std::isfinite(rule.MinMemberReadiness)
        && rule.MinMemberReadiness >= 0 && rule.MinMemberReadiness <= 500;
}

std::string EntryFailure(Profile const& p, Snapshot const& s)
{
    if (!p.Enabled || !ValidateProfile(p) || !ValidateGearGate(p.Entry))
        return "This expedition profile is unavailable.";

    if (!s.Participants)
        return "All participants must be online with valid equipment data.";

    if (s.Participants < p.Entry.MinParticipants || s.Participants > Capacity(p.RunMode))
        return "Your group does not meet this mode's player count.";

    float level = p.Entry.UseAverageLevel ? s.AverageLevel : s.MinimumLevel;
    if (level < p.Entry.MinLevel || s.MaximumLevel > p.Entry.MaxLevel)
        return "Your group does not meet this difficulty's level requirements.";

    if (s.MaximumLevel - s.MinimumLevel > p.Entry.MaxLevelSpread)
        return "The level difference between group members is too large.";

    if (p.Entry.GearGate != GearGateMode::Off)
    {
        if (s.AverageItemLevel < p.Entry.MinAverageItemLevel)
            return "Your group's average equipped item level is too low.";

        if (s.MinimumItemLevel < p.Entry.MinMemberItemLevel)
            return "A group member's equipped item level is too low.";
    }
    if (p.Entry.GearGate == GearGateMode::LevelRelative
        && (p.Entry.MinAverageReadiness > 0 || p.Entry.MinMemberReadiness > 0))
    {
        if (!s.GearValid || !std::isfinite(s.AverageReadiness) || !std::isfinite(s.MinimumReadiness))
            return "Your group's level-relative equipment could not be assessed.";

        if (s.AverageReadiness < p.Entry.MinAverageReadiness)
            return "Your group's average level-relative gear readiness is too low.";

        if (s.MinimumReadiness < p.Entry.MinMemberReadiness)
            return "A group member's level-relative gear readiness is too low.";
    }
    return {};
}

float GearMultiplier(Profile const& p, Snapshot const& s)
{
    if (p.GearReference <= 0 || !std::isfinite(s.AverageItemLevel))
        return 1;

    return std::clamp(s.AverageItemLevel / p.GearReference, p.GearMin, p.GearMax);
}

float HealthMultiplier(Profile const& profile, Snapshot const& snapshot)
{
    uint32_t mode = uint32_t(profile.RunMode);
    if (mode > 2 || !snapshot.Participants)
        return 0;

    float players = profile.Scaling.ModeHealth[mode];
    if (profile.RunMode == Mode::Party)
        players = snapshot.Participants == 1 ? profile.Scaling.SoloHealth
            : players * std::pow(std::min(snapshot.Participants, 5u) / 5.0f, profile.Scaling.PartyHealthExponent);

    return profile.HealthMultiplier * players * HealthGearMultiplier(profile, snapshot);
}

float DamageMultiplier(Profile const& profile, Snapshot const& snapshot)
{
    uint32_t mode = uint32_t(profile.RunMode);
    if (mode > 2 || !snapshot.Participants)
        return 0;

    float players = profile.Scaling.ModeDamage[mode];
    if (profile.RunMode == Mode::Party)
    {
        float levelRatio = std::clamp(snapshot.AverageLevel / 80.0f, 0.0f, 1.0f);
        float solo = profile.Scaling.SoloDamageLowLevel
            + (profile.Scaling.SoloDamage - profile.Scaling.SoloDamageLowLevel)
                * std::pow(levelRatio, profile.Scaling.SoloDamageLevelExponent);
        players = snapshot.Participants == 1 ? solo
            : players * std::pow(std::min(snapshot.Participants, 5u) / 5.0f, profile.Scaling.PartyDamageExponent);
    }

    return profile.DamageMultiplier * players * DamageGearMultiplier(profile, snapshot);
}

LootBand ResolveLootBand(Profile const& p, uint8_t level)
{
    if (!level || level > 80 || !ValidateProfile(p))
        return {};

    if (level == 80)
        return {p.LootMin, p.LootMax};

    uint16_t maximum = level <= 60 ? uint16_t(level * 6 / 5 + 6)
        : level <= 69 ? uint16_t(80 + (level - 60) * 4) : uint16_t(130 + (level - 70) * 6);
    uint16_t bonus = uint16_t((uint8_t(p.RunMode) + uint8_t(p.Difficulty)) * 3);
    maximum = std::min<uint16_t>(199, maximum + bonus);
    return {uint16_t(maximum > 25 ? maximum - 25 : 1), maximum};
}

LootBand ResolveAdaptiveLootBand(Profile const& profile, uint8_t level, float readiness)
{
    auto band = ResolveLootBand(profile, level);
    if (!profile.AdaptiveLoot || !band.Minimum || !std::isfinite(readiness) || readiness < 0)
        return band;

    float fraction = std::clamp((readiness - 80) / 80, 0.0f, 1.0f);
    band.Minimum += uint16_t(std::floor((band.Maximum - band.Minimum) * fraction));
    return band;
}

bool AllowsItem(LootBand band, uint8_t playerLevel, uint32_t requiredLevel, uint32_t itemLevel)
{
    return band.Minimum && band.Minimum <= band.Maximum && requiredLevel <= playerLevel
        && itemLevel >= band.Minimum && itemLevel <= band.Maximum;
}

uint32_t RandomStream::Next(uint32_t upperExclusive)
{
    uint64_t x = _seed + (++_counter) * 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    x ^= x >> 31;
    return upperExclusive ? uint32_t(x % upperExclusive) : 0;
}

BossProfile GenerateBossProfile(uint64_t seed, Tier tier, uint8_t level, Mode mode, bool largeArena)
{
    RandomStream rng(seed, 0x4149424f5353ULL);
    BossProfile boss;
    boss.Archetype = static_cast<uint8_t>(rng.Next(3));
    boss.Abilities.push_back(static_cast<Ability>(boss.Archetype));
    std::vector<Ability> pool = {Ability::Cleave, Ability::Recovery};
    if (largeArena && level >= 20)
        pool.push_back(Ability::Flamestrike);

    if (level >= 30 && mode != Mode::Party)
        pool.push_back(Ability::Reinforcements);

    uint32_t count = std::min<uint32_t>(pool.size(), 1 + static_cast<uint32_t>(tier));
    for (uint32_t i = 0; i < count; ++i)
    {
        uint32_t index = rng.Next(static_cast<uint32_t>(pool.size()));
        boss.Abilities.push_back(pool[index]);
        pool.erase(pool.begin() + index);
    }
    boss.IntervalMs = 8000 + rng.Next(5001);
    boss.PhasePercent = static_cast<uint8_t>(35 + rng.Next(21));
    boss.AddCount = mode == Mode::Raid25 ? 3 : mode == Mode::Raid10 ? 2 : 1;
    return boss;
}

float VisualScaleLimit::Apply(uint32_t displayId, float requested) const
{
    if (!DisplayId || DisplayId != displayId || !std::isfinite(MaximumScale) || MaximumScale < 0.01f)
        return 0;

    return std::isfinite(requested) ? std::clamp(requested, 0.01f, MaximumScale) : MaximumScale;
}

float VisualScaleLimit::BoundingRadius(uint32_t displayId, float scale) const
{
    float applied = Apply(displayId, scale);
    if (!applied || !std::isfinite(MaximumBoundingRadius) || MaximumBoundingRadius <= 0)
        return 0;

    return MaximumBoundingRadius * applied / MaximumScale;
}

ModelExtent ModelExtentFromMetadata(float collisionHeight, float collisionHalfWidth, float factor, ModelExtent visual)
{
    for (float value : {collisionHeight, collisionHalfWidth, factor})
        if (!std::isfinite(value) || value <= 0)
            return {};
    if (!std::isfinite(visual.Height) || !std::isfinite(visual.Width) || visual.Height < 0 || visual.Width < 0)
        return {};

    ModelExtent result{std::max(collisionHeight, visual.Height) * factor,
        std::max(collisionHalfWidth * 2, visual.Width) * factor};
    return std::isfinite(result.Height) && std::isfinite(result.Width) ? result : ModelExtent{};
}

ModelExtent OriginCenteredExtent(std::array<float, 6> const& box)
{
    for (float value : box)
        if (!std::isfinite(value))
            return {};

    if (box[0] > box[3] || box[1] > box[4] || box[2] >= box[5] || box[5] <= 0)
        return {};

    return {std::max({std::abs(box[2]), box[5], box[5] - box[2]}),
        2 * std::hypot(std::max(std::abs(box[0]), std::abs(box[3])),
                       std::max(std::abs(box[1]), std::abs(box[4])))};
}

float FitActorScale(float scale, float height, float width, float roomHeight, float roomWidth,
                    float desiredHeight, float maximumScale)
{
    for (float value : {scale, height, width, roomHeight, roomWidth, desiredHeight, maximumScale})
        if (!std::isfinite(value) || value <= 0)
            return 0;

    float result = scale * std::min({desiredHeight / height, roomHeight * 0.80f / height,
                                    roomWidth * 0.70f / width, maximumScale / scale});
    return result >= 0.025f ? result : 0;
}

std::optional<float> ProbeNearbyFloor(float sourceZ, float maximumDelta,
    std::function<float(float)> const& queryHeight)
{
    if (!std::isfinite(sourceZ) || !std::isfinite(maximumDelta) || maximumDelta <= 0 || !queryHeight)
        return std::nullopt;

    float origin = sourceZ + 2.0f;
    if (!std::isfinite(origin))
        return std::nullopt;

    float floor = queryHeight(origin);
    if (!std::isfinite(floor) || floor > origin || std::abs(floor - sourceZ) > maximumDelta)
        return std::nullopt;

    return floor;
}

std::vector<uint32_t> ChooseBossSlots(std::vector<RoomSlot> const& slots, uint32_t count, float separation)
{
    std::vector<uint32_t> order;
    for (uint32_t i = 0; i < slots.size(); ++i)
        if (std::isfinite(slots[i].X) && std::isfinite(slots[i].Y) && std::isfinite(slots[i].Z)
            && std::isfinite(slots[i].RouteDistance) && slots[i].RouteDistance >= 0)
            order.push_back(i);

    std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b)
    {
        if (slots[a].Encounter != slots[b].Encounter)
            return slots[a].Encounter;

        return slots[a].RouteDistance > slots[b].RouteDistance;
    });
    std::vector<uint32_t> selected;
    if (!std::isfinite(separation) || separation <= 0)
        return selected;

    for (uint32_t candidate : order)
    {
        if (selected.size() >= count)
            break;

        bool available = true;
        for (uint32_t chosen : selected)
        {
            float dx = slots[candidate].X - slots[chosen].X;
            float dy = slots[candidate].Y - slots[chosen].Y;
            float dz = slots[candidate].Z - slots[chosen].Z;
            if (dx*dx + dy*dy + dz*dz < separation*separation)
                available = false;
        }
        if (available)
            selected.push_back(candidate);
    }
    return selected;
}

std::string TeleportFailure(TeleportState const& s)
{
    if (!s.Active || !s.Member)
        return "You do not have an active expedition.";

    if (!s.Alive)
        return "You must be alive to use expedition teleport.";

    if (s.Combat || s.Encounter)
        return "You cannot teleport during combat.";

    if (s.Falling || s.Vehicle || s.Pending)
        return "You cannot teleport while moving, in a vehicle, or already teleporting.";

    return {};
}

bool SameInstance(uint32_t expectedMap, uint32_t expectedInstance, uint32_t map, uint32_t instance)
{
    return expectedInstance && expectedMap == map && expectedInstance == instance;
}

bool EmptyRunExpired(uint64_t now, uint64_t emptySince, uint32_t graceSeconds)
{
    return emptySince && now >= emptySince && now - emptySince >= graceSeconds;
}
}
