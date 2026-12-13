/* mod-dungeon-master — Shared combat scaling, AGPL v3 */
#include "DMExpeditionPolicy.h"
#include "DMGearPolicy.h"
#include "DMRunPolicy.h"

#include <algorithm>
#include <cmath>

namespace DungeonMaster::Expedition
{
Mode ModeForGroup(bool raid, uint8_t nativeRaidDifficulty)
{
    if (!raid)
        return Mode::Party;

    return nativeRaidDifficulty % 2 ? Mode::Raid25 : Mode::Raid10;
}

bool MapSupportsMode(Mode mode, bool raid, uint32_t maximumPlayers)
{
    return Capacity(mode) && (mode != Mode::Party) == raid && maximumPlayers >= Capacity(mode);
}

static bool InRange(float value, float minimum, float maximum)
{
    return std::isfinite(value) && value >= minimum && value <= maximum;
}

bool ValidateScalingSettings(ScalingSettings const& settings)
{
    if (settings.Version != 3 || uint8_t(settings.Curve) > uint8_t(GearCurve::Off)
        || !InRange(settings.HealthPowerExponent, 0, 4) || !InRange(settings.DamagePowerExponent, 0, 4)
        || !InRange(settings.HealthMinimum, .1f, 1) || !InRange(settings.HealthMaximum, 1, 20)
        || !InRange(settings.DamageMinimum, .1f, 1) || !InRange(settings.DamageMaximum, 1, 10)
        || !InRange(settings.ItemLevelHealthGrowth, 1, 3) || !InRange(settings.ItemLevelDamageGrowth, 1, 3)
        || !InRange(settings.ItemLevelStepMinimum, 1, 100)
        || !InRange(settings.ItemLevelStepMaximum, settings.ItemLevelStepMinimum, 100)
        || !InRange(settings.ItemLevelStepRatio, .001f, 1) || !InRange(settings.BaseArmorMultiplier, 0, 10)
        || !InRange(settings.GroupBossHealthMinimum, .01f, 1)
        || !InRange(settings.GroupBossDamageMinimum, .01f, 1)
        || !InRange(settings.GroupBossLevelExponent, .1f, 4)
        || !InRange(settings.PartyHealthExponent, .1f, 2) || !InRange(settings.PartyDamageExponent, 0, 2)
        || !InRange(settings.SoloHealth, .05f, 5) || !InRange(settings.SoloDamage, .001f, 5)
        || !InRange(settings.SoloDamageLowLevel, .001f, settings.SoloDamage)
        || !InRange(settings.SoloDamageLevelExponent, .1f, 4)
        || !settings.ExpansionTransitionLevels || settings.ExpansionTransitionLevels > 10
        || (settings.CanonicalUnitClass != 1 && settings.CanonicalUnitClass != 2
            && settings.CanonicalUnitClass != 4 && settings.CanonicalUnitClass != 8)
        || !InRange(settings.EnvironmentGearExponent, 0, 2)
        || !InRange(settings.EnvironmentFloorExponent, 0, 2)
        || !InRange(settings.EnvironmentMaximumMultiplier, 1, 10)
        || !InRange(settings.EnvironmentLevelExponent, .1f, 4)
        || !InRange(settings.EnvironmentMinimumLevelScale, .001f, 1)
        || !InRange(settings.EnvironmentHitPercent, .001f, .5f)
        || !InRange(settings.EnvironmentWindowPercent, settings.EnvironmentHitPercent, .8f)
        || settings.EnvironmentWindowMs < 250 || settings.EnvironmentWindowMs > 10000
        || !InRange(settings.PetHitPercent, .01f, 1))
        return false;

    float previousReference = 0;
    for (float reference : settings.ItemLevelReferences)
    {
        if (!InRange(reference, 1, 1000) || reference < previousReference)
            return false;

        previousReference = reference;
    }
    for (uint8_t mode = 0; mode < 3; ++mode)
        if (!InRange(settings.ModeHealth[mode], .1f, 100) || !InRange(settings.ModeDamage[mode], .1f, 20)
            || settings.BossLevelOffsets[mode] > 5 || !InRange(settings.EnvironmentTier[mode], .1f, 5)
            || !InRange(settings.ActorHitPercent[mode], .01f, 1))
            return false;

    return settings.EnvironmentTier[0] < settings.EnvironmentTier[1]
        && settings.EnvironmentTier[1] < settings.EnvironmentTier[2]
        && settings.ActorHitPercent[0] < settings.ActorHitPercent[1]
        && settings.ActorHitPercent[1] < settings.ActorHitPercent[2];
}

static float LevelReference(uint8_t level, ScalingSettings const& settings)
{
    static constexpr std::array<uint8_t, 10> levels{1, 10, 20, 30, 40, 50, 60, 70, 75, 80};
    if (!level || level > 80)
        return 0;

    for (size_t i = 1; i < levels.size(); ++i)
        if (level <= levels[i])
        {
            float fraction = float(level - levels[i - 1]) / float(levels[i] - levels[i - 1]);
            return settings.ItemLevelReferences[i - 1]
                + (settings.ItemLevelReferences[i] - settings.ItemLevelReferences[i - 1]) * fraction;
        }

    return settings.ItemLevelReferences.back();
}

static float LevelStep(float reference, ScalingSettings const& settings)
{
    return std::clamp(reference * settings.ItemLevelStepRatio,
        settings.ItemLevelStepMinimum, settings.ItemLevelStepMaximum);
}

static float GearFactor(Profile const& profile, Snapshot const& snapshot, bool health)
{
    auto const& settings = profile.Scaling;
    if (!ValidateScalingSettings(settings))
        return 0;

    if (!std::isfinite(snapshot.AverageLevel) || snapshot.AverageLevel < 1 || snapshot.AverageLevel > 80)
        return health ? settings.HealthMinimum : settings.DamageMinimum;

    if (settings.Curve == GearCurve::Off)
        return 1;

    float minimum = health ? settings.HealthMinimum : settings.DamageMinimum;
    float maximum = health ? settings.HealthMaximum : settings.DamageMaximum;
    double factor = 1;
    if (settings.Curve == GearCurve::EffectivePower)
    {
        if (!snapshot.GearValid)
            return minimum;

        float power = health ? snapshot.OffensivePower : snapshot.DurabilityPower;
        float exponent = health ? settings.HealthPowerExponent : settings.DamagePowerExponent;
        if (!std::isfinite(power) || power < 0)
            return minimum;

        factor = std::pow(double(power), exponent);
    }
    else
    {
        if (!std::isfinite(snapshot.AverageLevel))
            return minimum;

        uint8_t level = uint8_t(std::clamp(std::round(snapshot.AverageLevel), 1.0f, 80.0f));
        float reference = profile.GearReference > 0 ? profile.GearReference : LevelReference(level, settings);
        float step = LevelStep(reference, settings);
        float growth = health ? settings.ItemLevelHealthGrowth : settings.ItemLevelDamageGrowth;
        if (!std::isfinite(snapshot.AverageItemLevel) || reference <= 0)
            return minimum;

        factor = std::pow(double(growth),
            std::clamp(double(snapshot.AverageItemLevel - reference) / step, -100.0, 100.0));
    }
    return float(std::clamp(factor, double(minimum), double(maximum)));
}

float HealthGearMultiplier(Profile const& profile, Snapshot const& snapshot)
{
    return GearFactor(profile, snapshot, true);
}

float DamageGearMultiplier(Profile const& profile, Snapshot const& snapshot)
{
    return GearFactor(profile, snapshot, false);
}

ScalingContext MakeScalingContext(Profile const& profile, Snapshot const& snapshot, uint64_t epoch)
{
    ScalingContext result;
    result.Version = profile.Scaling.Version;
    if (!ValidateProfile(profile) || !std::isfinite(snapshot.AverageLevel)
        || snapshot.AverageLevel < 1 || snapshot.AverageLevel > 80)
        return result;

    result.Level = uint8_t(std::clamp(std::round(snapshot.AverageLevel), 0.0f, 80.0f));
    result.Participants = snapshot.Participants;
    result.Valid = ValidateProfile(profile) && snapshot.Participants
        && snapshot.Participants <= Capacity(profile.RunMode) && result.Level
        && (snapshot.GearValid || profile.Scaling.Curve != GearCurve::EffectivePower)
        && std::isfinite(snapshot.OffensivePower) && snapshot.OffensivePower >= 0
        && std::isfinite(snapshot.DurabilityPower) && snapshot.DurabilityPower >= 0
        && std::isfinite(snapshot.AverageReadiness) && snapshot.AverageReadiness >= 0
        && std::isfinite(snapshot.MinimumReadiness) && snapshot.MinimumReadiness >= 0
        && std::isfinite(snapshot.AverageItemLevel) && snapshot.AverageItemLevel >= 0;
    result.HealthGear = HealthGearMultiplier(profile, snapshot);
    result.DamageGear = DamageGearMultiplier(profile, snapshot);
    result.Health = HealthMultiplier(profile, snapshot);
    result.Damage = DamageMultiplier(profile, snapshot);
    result.OffensivePower = snapshot.OffensivePower;
    result.DurabilityPower = snapshot.DurabilityPower;
    result.AverageReadiness = snapshot.AverageReadiness;
    result.MinimumReadiness = snapshot.MinimumReadiness;
    result.ReferenceItemLevel = profile.GearReference > 0 ? profile.GearReference
        : LevelReference(result.Level, profile.Scaling);
    result.ItemLevelStep = LevelStep(result.ReferenceItemLevel, profile.Scaling);
    result.Fingerprint = snapshot.GearFingerprint;
    result.Epoch = epoch;
    return result;
}

uint32_t LimitHazardDamage(uint32_t damage, uint32_t maximumHealth, uint64_t now,
    float hitPercent, float windowPercent, uint32_t windowMs, HazardWindow& window)
{
    if (!damage || !maximumHealth || !windowMs || !std::isfinite(hitPercent) || hitPercent <= 0
        || !std::isfinite(windowPercent) || windowPercent <= 0)
        return 0;

    if (!window.Active || now < window.StartedAt || now - window.StartedAt >= windowMs)
    {
        window.Active = true;
        window.StartedAt = now;
        window.Spent = 0;
    }
    uint64_t hit = std::max<uint64_t>(1, uint64_t(maximumHealth * std::min(hitPercent, 1.0f)));
    uint64_t total = std::max<uint64_t>(1, uint64_t(maximumHealth * std::min(windowPercent, 1.0f)));
    uint32_t allowed = uint32_t(std::min<uint64_t>({damage, hit, total > window.Spent ? total - window.Spent : 0}));
    window.Spent += allowed;
    return allowed;
}

uint32_t LimitActorHit(uint32_t damage, uint32_t maximumHealth, float maximumFraction, bool finalDamage)
{
    if (!finalDamage)
        return damage;

    if (!damage || !maximumHealth || !std::isfinite(maximumFraction) || maximumFraction <= 0)
        return 0;

    return uint32_t(std::min<uint64_t>(damage,
        std::max<uint64_t>(1, uint64_t(maximumHealth * std::min(maximumFraction, 1.0f)))));
}

uint32_t RebudgetHealth(uint32_t health, uint32_t previousMaximum, uint32_t maximum, bool freshPull)
{
    if (!health || !maximum)
        return 0;

    return freshPull && health == previousMaximum ? maximum : std::min(health, maximum);
}

float GroupBossLevelFactor(Profile const& profile, Snapshot const& snapshot, bool health)
{
    if (!ValidateScalingSettings(profile.Scaling) || !std::isfinite(snapshot.AverageLevel)
        || snapshot.AverageLevel < 1 || snapshot.AverageLevel > 80)
        return 0;

    if (profile.RunMode == Mode::Party && snapshot.Participants == 1)
        return 1;

    float minimum = health ? profile.Scaling.GroupBossHealthMinimum : profile.Scaling.GroupBossDamageMinimum;
    return minimum + (1 - minimum) * std::pow(snapshot.AverageLevel / 80, profile.Scaling.GroupBossLevelExponent);
}

bool GearReferenceLevelAllowed(uint8_t previous, uint8_t current)
{
    return current && current <= 80 && current >= previous;
}

Gear::Assessment MergeGearHighWater(Gear::Assessment const& previous, Gear::Assessment const& current)
{
    if (!current.Valid)
        return previous;

    if (!previous.Valid || current.Level > previous.Level)
        return current;

    if (!GearReferenceLevelAllowed(previous.Level, current.Level))
        return previous;

    Gear::Assessment result = previous;
    bool changed = current.Level > previous.Level || current.OffensivePower > previous.OffensivePower
        || current.DurabilityPower > previous.DurabilityPower || current.Readiness > previous.Readiness
        || current.RawAverageItemLevel > previous.RawAverageItemLevel
        || current.CombatRole != previous.CombatRole || current.PrimaryTree != previous.PrimaryTree;
    result.Level = std::max(previous.Level, current.Level);
    result.Class = current.Class;
    result.PrimaryTree = current.PrimaryTree;
    result.CombatRole = current.CombatRole;
    result.OffensivePower = std::max(previous.OffensivePower, current.OffensivePower);
    result.DurabilityPower = std::max(previous.DurabilityPower, current.DurabilityPower);
    result.Readiness = std::max(previous.Readiness, current.Readiness);
    result.RawAverageItemLevel = std::max(previous.RawAverageItemLevel, current.RawAverageItemLevel);
    if (changed)
        result.Fingerprint = Gear::MixFingerprint(previous.Fingerprint, current.Fingerprint);

    return result;
}

bool CombatUpgradeAllowed(float currentOffense, float currentDurability, float pullOffense, float pullDurability)
{
    return std::isfinite(currentOffense) && std::isfinite(currentDurability)
        && currentOffense <= pullOffense + .0001f && currentDurability <= pullDurability + .0001f;
}
}
