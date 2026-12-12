#include "DMExpeditionPolicy.h"

#include <gtest/gtest.h>
#include <limits>

using namespace DungeonMaster::Expedition;

namespace
{
Snapshot Prepared(uint8_t level, float average, float minimum)
{
    auto snapshot = Summarize({{level, 23}, {level, 23}});
    snapshot.GearValid = true;
    snapshot.AverageReadiness = average;
    snapshot.MinimumReadiness = minimum;
    return snapshot;
}
}

TEST(DMAdmissionPolicyTest, LowLevelDifficultyDefaultsUseIndependentLevelAndGearRequirements)
{
    auto normal = DefaultProfile(Mode::Party, Tier::Normal);
    auto heroic = DefaultProfile(Mode::Party, Tier::Heroic);
    auto mythic = DefaultProfile(Mode::Party, Tier::Mythic);
    EXPECT_EQ(normal.Entry.MinLevel, 10);
    EXPECT_EQ(heroic.Entry.MinLevel, 15);
    EXPECT_EQ(mythic.Entry.MinLevel, 20);
    EXPECT_FLOAT_EQ(heroic.Entry.MinAverageReadiness, 110);
    EXPECT_FLOAT_EQ(heroic.Entry.MinMemberReadiness, 95);
    EXPECT_FLOAT_EQ(mythic.Entry.MinAverageReadiness, 125);
    EXPECT_FLOAT_EQ(mythic.Entry.MinMemberReadiness, 110);
    EXPECT_EQ(heroic.Entry.MaxLevelSpread, 5);
    EXPECT_EQ(normal.Entry.MaxLevelSpread, 10);
    EXPECT_EQ(normal.GearReference, heroic.GearReference);
    EXPECT_EQ(heroic.GearReference, mythic.GearReference);
}

TEST(DMAdmissionPolicyTest, HeroicAverageBoundaryIsIndependentOfIndividualMinimum)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Heroic);
    EXPECT_EQ(EntryFailure(profile, Prepared(15, 109.9f, 95)),
        "Your group's average level-relative gear readiness is too low.");
    EXPECT_TRUE(EntryFailure(profile, Prepared(15, 110, 95)).empty());
    EXPECT_TRUE(EntryFailure(profile, Prepared(15, 110.1f, 95)).empty());
}

TEST(DMAdmissionPolicyTest, StrongCarryCannotBypassIndividualReadinessBoundary)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Mythic);
    EXPECT_EQ(EntryFailure(profile, Prepared(20, 200, 109.9f)),
        "A group member's level-relative gear readiness is too low.");
    EXPECT_TRUE(EntryFailure(profile, Prepared(20, 125, 110)).empty());
    EXPECT_TRUE(EntryFailure(profile, Prepared(20, 125, 110.1f)).empty());
}

TEST(DMAdmissionPolicyTest, GoodLowLevelGearDoesNotBypassTheMinimumCharacterLevel)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Mythic);
    EXPECT_EQ(EntryFailure(profile, Prepared(19, 300, 300)),
        "Your group does not meet this difficulty's level requirements.");
    EXPECT_TRUE(EntryFailure(profile, Prepared(20, 125, 110)).empty());
    profile.Entry.MinLevel = 10;
    EXPECT_TRUE(EntryFailure(profile, Prepared(10, 125, 110)).empty());
}

TEST(DMAdmissionPolicyTest, UnknownOrNonfiniteReadinessFailsClosedWhenRequired)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Heroic);
    auto snapshot = Prepared(15, 110, 95);
    snapshot.GearValid = false;
    EXPECT_EQ(EntryFailure(profile, snapshot),
        "Your group's level-relative equipment could not be assessed.");
    snapshot.GearValid = true;
    snapshot.AverageReadiness = std::numeric_limits<float>::quiet_NaN();
    EXPECT_EQ(EntryFailure(profile, snapshot),
        "Your group's level-relative equipment could not be assessed.");
}

TEST(DMAdmissionPolicyTest, AbsoluteAndDisabledGearGatesHaveExplicitDifferentSemantics)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Heroic);
    profile.Entry.MinAverageItemLevel = 25;
    profile.Entry.GearGate = GearGateMode::AbsoluteItemLevel;
    auto snapshot = Prepared(15, 0, 0);
    snapshot.GearValid = false;
    EXPECT_EQ(EntryFailure(profile, snapshot), "Your group's average equipped item level is too low.");
    profile.Entry.MinAverageItemLevel = 23;
    EXPECT_TRUE(EntryFailure(profile, snapshot).empty());
    profile.Entry.GearGate = GearGateMode::Off;
    profile.Entry.MinAverageItemLevel = 200;
    profile.Entry.MinMemberItemLevel = 200;
    EXPECT_TRUE(EntryFailure(profile, snapshot).empty());
    snapshot.MaximumLevel = 30;
    EXPECT_FALSE(EntryFailure(profile, snapshot).empty());
}

TEST(DMAdmissionPolicyTest, RelativeGateCanAlsoRequireExplicitRawItemLevel)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Mythic);
    auto snapshot = Prepared(20, 125, 110);
    profile.Entry.MinAverageItemLevel = 24;
    EXPECT_EQ(EntryFailure(profile, snapshot), "Your group's average equipped item level is too low.");
    profile.Entry.MinAverageItemLevel = 23;
    EXPECT_TRUE(EntryFailure(profile, snapshot).empty());
}

TEST(DMAdmissionPolicyTest, InvalidGateConfigurationDisablesTheProfile)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    profile.Entry.MinAverageReadiness = -1;
    EXPECT_FALSE(ValidateProfile(profile));
    EXPECT_EQ(EntryFailure(profile, Prepared(20, 200, 200)), "This expedition profile is unavailable.");
    profile.Entry.MinAverageReadiness = 501;
    EXPECT_FALSE(ValidateProfile(profile));
    profile.Entry.MinAverageReadiness = 100;
    profile.Entry.MinMemberReadiness = std::numeric_limits<float>::infinity();
    EXPECT_FALSE(ValidateProfile(profile));
    profile.Entry.MinMemberReadiness = 100;
    profile.Entry.GearGate = GearGateMode(99);
    EXPECT_FALSE(ValidateProfile(profile));
}

TEST(DMAdmissionPolicyTest, NormalAllowsLevelAppropriateStarterGearWithoutHeroicReadiness)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    EXPECT_TRUE(EntryFailure(profile, Prepared(10, 45, 0)).empty());
    EXPECT_FALSE(EntryFailure(profile, Prepared(9, 300, 300)).empty());
}

TEST(DMAdmissionPolicyTest, BetterGearNarrowsRewardsWithinTierWithoutRaisingTheCeiling)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    auto baseline = ResolveLootBand(profile, 80);
    auto low = ResolveAdaptiveLootBand(profile, 80, 80);
    auto prepared = ResolveAdaptiveLootBand(profile, 80, 120);
    auto overgeared = ResolveAdaptiveLootBand(profile, 80, 500);
    EXPECT_EQ(low.Minimum, baseline.Minimum);
    EXPECT_EQ(prepared.Minimum, 193);
    EXPECT_EQ(prepared.Maximum, 200);
    EXPECT_EQ(overgeared.Minimum, 200);
    EXPECT_EQ(overgeared.Maximum, 200);
    auto leveling = ResolveAdaptiveLootBand(profile, 20, 500);
    EXPECT_LE(leveling.Maximum, 30);
    EXPECT_FALSE(AllowsItem(leveling, 20, 21, leveling.Maximum));
    profile.AdaptiveLoot = false;
    EXPECT_EQ(ResolveAdaptiveLootBand(profile, 80, 500).Minimum, baseline.Minimum);
}

TEST(DMAdmissionPolicyTest, DifficultyConfigurationCannotCancelOrReverseTheTierProgression)
{
    std::array<Profile, 3> profiles{DefaultProfile(Mode::Party, Tier::Normal),
        DefaultProfile(Mode::Party, Tier::Heroic), DefaultProfile(Mode::Party, Tier::Mythic)};
    EXPECT_TRUE(ValidateDifficultyOrder(profiles));
    profiles[2].DamageMultiplier = profiles[1].DamageMultiplier;
    EXPECT_FALSE(ValidateDifficultyOrder(profiles));
    profiles[2] = DefaultProfile(Mode::Party, Tier::Mythic);
    profiles[0].HealthMultiplier = 2;
    EXPECT_FALSE(ValidateDifficultyOrder(profiles));
    profiles[0] = DefaultProfile(Mode::Party, Tier::Normal);
    for (auto& profile : profiles)
        profile.Scaling.Curve = GearCurve::ItemLevel;

    profiles[1].GearReference = 213;
    EXPECT_FALSE(ValidateDifficultyOrder(profiles));
    profiles[1].GearReference = 0;
    EXPECT_TRUE(ValidateDifficultyOrder(profiles));
}

TEST(DMAdmissionPolicyTest, AllEquipmentMutationGuardsRespectTheSameSwitchCurveAndPullPolicy)
{
    EXPECT_TRUE(EquipmentGuardActive(true, GearCurve::EffectivePower, true));
    EXPECT_TRUE(EquipmentGuardActive(true, GearCurve::ItemLevel, true));
    EXPECT_FALSE(EquipmentGuardActive(true, GearCurve::Off, true));
    EXPECT_FALSE(EquipmentGuardActive(false, GearCurve::EffectivePower, true));
    EXPECT_FALSE(EquipmentGuardActive(true, GearCurve::EffectivePower, false));
    EXPECT_FALSE(EquipmentGuardActive(false, GearCurve::Off, false));
}

TEST(DMAdmissionPolicyTest, EquipmentGuardReleasesExcludedCityMembersButProtectsReturnsAndInsideContributors)
{
    EXPECT_FALSE(EquipmentGuardActive(true, GearCurve::EffectivePower, true, false, false));
    EXPECT_TRUE(EquipmentGuardActive(true, GearCurve::EffectivePower, true, true, false));
    EXPECT_TRUE(EquipmentGuardActive(true, GearCurve::EffectivePower, true, false, true));
    EXPECT_TRUE(EquipmentGuardActive(true, GearCurve::EffectivePower, true, true, true));
    EXPECT_FALSE(EquipmentGuardActive(true, GearCurve::Off, true, true, true));
    EXPECT_FALSE(EquipmentGuardActive(true, GearCurve::EffectivePower, false, true, true));
}
