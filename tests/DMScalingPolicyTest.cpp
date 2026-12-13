/* mod-dungeon-master — Shared scaling regressions, AGPL v3 */
#include "DMExpeditionPolicy.h"
#include "DMRunPolicy.h"

#include <cmath>
#include <gtest/gtest.h>
#include <limits>

using namespace DungeonMaster;
using namespace DungeonMaster::Expedition;

static Snapshot ReadyGroup(uint32_t members = 5, float offense = 1, float durability = 1, uint8_t level = 80)
{
    Snapshot snapshot = Summarize(std::vector<Member>(members, {level, 200}));
    snapshot.GearValid = true;
    snapshot.OffensivePower = offense;
    snapshot.DurabilityPower = durability;
    return snapshot;
}

TEST(DMScalingPolicy, TargetLevelSelectsExpansionAndBlendsBothBoundaries)
{
    std::array<float, 3> health{5342, 9215, 12600};
    std::array<float, 3> damage{47.2377f, 131.186f, 164.924f};
    EXPECT_FLOAT_EQ(TargetLevelBaseStats(60, health, damage, 642, 9729, 5).Health, 5342);
    EXPECT_NEAR(TargetLevelBaseStats(61, health, damage, 642, 9729, 5).Health, 6116.6, .01);
    EXPECT_FLOAT_EQ(TargetLevelBaseStats(65, health, damage, 642, 9729, 5).Health, 9215);
    EXPECT_FLOAT_EQ(TargetLevelBaseStats(70, health, damage, 642, 9729, 5).Health, 9215);
    EXPECT_FLOAT_EQ(TargetLevelBaseStats(71, health, damage, 642, 9729, 5).Health, 9892);
    auto wrath = TargetLevelBaseStats(80, health, damage, 642, 9729, 5);
    EXPECT_FLOAT_EQ(wrath.Health, 12600);
    EXPECT_FLOAT_EQ(wrath.Damage, 164.924f);
    EXPECT_EQ(wrath.Armor, 9729u);
    for (uint8_t level = 1; level <= 80; ++level)
        EXPECT_TRUE(TargetLevelBaseStats(level, health, damage, 642, 9729, 5).Available) << uint32_t(level);

    EXPECT_FALSE(TargetLevelBaseStats(0, health, damage, 642, 9729, 5).Available);
    EXPECT_FALSE(TargetLevelBaseStats(80, {}, damage, 642, 9729, 5).Available);
}

TEST(DMScalingPolicy, FullGroupsHaveExplicitModeBudgetsAndSoloKeepsItsOwnBudget)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    EXPECT_FLOAT_EQ(HealthMultiplier(profile, ReadyGroup()), 2);
    EXPECT_FLOAT_EQ(DamageMultiplier(profile, ReadyGroup()), 1.4f);
    EXPECT_FLOAT_EQ(HealthMultiplier(profile, ReadyGroup(1)), .15f);
    profile.RunMode = Mode::Raid10;
    EXPECT_FLOAT_EQ(HealthMultiplier(profile, ReadyGroup(10)), 4.5f);
    EXPECT_FLOAT_EQ(HealthMultiplier(profile, ReadyGroup(1)), 4.5f);
    profile.RunMode = Mode::Raid25;
    EXPECT_FLOAT_EQ(HealthMultiplier(profile, ReadyGroup(25)), 11);
    EXPECT_FLOAT_EQ(DamageMultiplier(profile, ReadyGroup(1)), 3.4f);
}

TEST(DMScalingPolicy, OffenseRaisesEnemyHealthAndDurabilityRaisesEnemyDamageIndependently)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    auto offensive = ReadyGroup(5, 2, 1);
    auto durable = ReadyGroup(5, 1, 2);
    EXPECT_NEAR(HealthGearMultiplier(profile, offensive), 2.549121, .0001);
    EXPECT_FLOAT_EQ(DamageGearMultiplier(profile, offensive), 1);
    EXPECT_FLOAT_EQ(HealthGearMultiplier(profile, durable), 1);
    EXPECT_NEAR(DamageGearMultiplier(profile, durable), 1.515717, .0001);
}

TEST(DMScalingPolicy, PowerCapsAndInvalidAssessmentsCannotBecomeRawItemLevelFallback)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    EXPECT_FLOAT_EQ(HealthGearMultiplier(profile, ReadyGroup(5, 100, 100)), 4);
    EXPECT_FLOAT_EQ(DamageGearMultiplier(profile, ReadyGroup(5, 100, 100)), 3);
    EXPECT_FLOAT_EQ(HealthGearMultiplier(profile, ReadyGroup(5, 0, 0)), .75f);
    auto invalid = ReadyGroup();
    invalid.GearValid = false;
    invalid.AverageItemLevel = 284;
    EXPECT_FALSE(MakeScalingContext(profile, invalid).Valid);
    EXPECT_FLOAT_EQ(HealthGearMultiplier(profile, invalid), .75f);
    EXPECT_FLOAT_EQ(DamageGearMultiplier(profile, invalid), .9f);
}

TEST(DMScalingPolicy, ItemLevelCurveHasSeparateGrowthAndOneReferenceAcrossDifficulties)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    profile.Scaling.Curve = GearCurve::ItemLevel;
    profile.GearReference = 200;
    auto group = ReadyGroup();
    group.AverageItemLevel = 213;
    EXPECT_NEAR(HealthGearMultiplier(profile, group), 1.2, .0001);
    EXPECT_NEAR(DamageGearMultiplier(profile, group), 1.08, .0001);
    group.AverageItemLevel = 274.2f;
    EXPECT_NEAR(HealthGearMultiplier(profile, group), 2.831015, .0001);
    EXPECT_NEAR(DamageGearMultiplier(profile, group), 1.551574, .0001);
    profile.Scaling.Curve = GearCurve::Off;
    EXPECT_FLOAT_EQ(HealthGearMultiplier(profile, group), 1);
    EXPECT_FLOAT_EQ(DamageGearMultiplier(profile, group), 1);
}

TEST(DMScalingPolicy, EveryLevelHasAUsableSmoothReferenceAndStrictDifficultyProgression)
{
    for (uint8_t level = 1; level <= 80; ++level)
    {
        auto group = ReadyGroup(5, 1.3f, 1.2f, level);
        auto normal = MakeScalingContext(DefaultProfile(Mode::Party, Tier::Normal), group);
        auto heroic = MakeScalingContext(DefaultProfile(Mode::Party, Tier::Heroic), group);
        auto mythic = MakeScalingContext(DefaultProfile(Mode::Party, Tier::Mythic), group);
        EXPECT_GT(normal.ReferenceItemLevel, 0);
        EXPECT_LT(normal.Health, heroic.Health);
        EXPECT_LT(heroic.Health, mythic.Health);
        EXPECT_LT(normal.Damage, heroic.Damage);
        EXPECT_LT(heroic.Damage, mythic.Damage);
        EXPECT_FLOAT_EQ(normal.ReferenceItemLevel, heroic.ReferenceItemLevel);
        EXPECT_FLOAT_EQ(normal.ReferenceItemLevel, mythic.ReferenceItemLevel);
    }
}

TEST(DMScalingPolicy, BossUsesWrathBaselineOnceAndDoesNotApplyGearAgainAtSpellLayer)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    auto group = ReadyGroup();
    auto base = TargetLevelBaseStats(80, {5342, 9215, 12600}, {47.2377f, 131.186f, 164.924f}, 642, 9729, 5);
    auto boss = BuildActorBudget(80, base, HealthMultiplier(profile, group) * 24,
        DamageMultiplier(profile, group) * 8);
    ASSERT_TRUE(boss.Valid);
    EXPECT_EQ(boss.Health, 604800u);
    EXPECT_NEAR(boss.DamageMinimum, 4721.4976, .01);
    EXPECT_FLOAT_EQ(SpellTemplateAdjustment(true, 80, 19, 421, 3, .5f), 1);
}

TEST(DMScalingPolicy, HighWaterSurvivesDowngradeOfflineAssessmentAndRoleChanges)
{
    Gear::Assessment original;
    original.Valid = true;
    original.Level = 20;
    original.Readiness = 120;
    original.OffensivePower = 1.3f;
    original.DurabilityPower = 1.2f;
    original.Fingerprint = 10;
    auto lower = original;
    lower.OffensivePower = .4f;
    lower.DurabilityPower = .3f;
    lower.Readiness = 40;
    lower.Fingerprint = 20;
    auto preserved = MergeGearHighWater(original, lower);
    EXPECT_FLOAT_EQ(preserved.OffensivePower, 1.3f);
    EXPECT_FLOAT_EQ(preserved.DurabilityPower, 1.2f);
    EXPECT_EQ(preserved.Fingerprint, 10u);
    EXPECT_EQ(MergeGearHighWater(original, {}).Fingerprint, 10u);
    lower.DurabilityPower = 1.5f;
    auto raised = MergeGearHighWater(original, lower);
    EXPECT_EQ(raised.Level, 20);
    EXPECT_FLOAT_EQ(raised.OffensivePower, 1.3f);
    EXPECT_FLOAT_EQ(raised.DurabilityPower, 1.5f);
}

TEST(DMScalingPolicy, ActivePullAllowsUtilitySidegradesButRejectsEitherPowerUpgrade)
{
    EXPECT_TRUE(CombatUpgradeAllowed(1.2f, 1.1f, 1.2f, 1.1f));
    EXPECT_TRUE(CombatUpgradeAllowed(1, .9f, 1.2f, 1.1f));
    EXPECT_FALSE(CombatUpgradeAllowed(1.21f, 1, 1.2f, 1.1f));
    EXPECT_FALSE(CombatUpgradeAllowed(1, 1.2f, 1.2f, 1.1f));
    EXPECT_FALSE(CombatUpgradeAllowed(std::numeric_limits<float>::quiet_NaN(), 1, 1.2f, 1.1f));
}

TEST(DMScalingPolicy, RebudgetingCannotHealADamagedActorOrReviveADeadActor)
{
    EXPECT_EQ(RebudgetHealth(100, 100, 200, true), 200u);
    EXPECT_EQ(RebudgetHealth(60, 100, 200, true), 60u);
    EXPECT_EQ(RebudgetHealth(100, 100, 200, false), 100u);
    EXPECT_EQ(RebudgetHealth(0, 100, 200, true), 0u);
    EXPECT_EQ(RebudgetHealth(60, 100, 40, false), 40u);
}

TEST(DMScalingPolicy, OverlappingHazardsShareAWindowBudgetAndRecoverAfterExpiry)
{
    HazardWindow window;
    EXPECT_EQ(LimitHazardDamage(9999, 1000, 100, .03f, .12f, 1000, window), 30u);
    EXPECT_EQ(LimitHazardDamage(9999, 1000, 200, .03f, .12f, 1000, window), 30u);
    EXPECT_EQ(LimitHazardDamage(9999, 1000, 300, .03f, .12f, 1000, window), 30u);
    EXPECT_EQ(LimitHazardDamage(9999, 1000, 400, .03f, .12f, 1000, window), 30u);
    EXPECT_EQ(LimitHazardDamage(9999, 1000, 500, .03f, .12f, 1000, window), 0u);
    EXPECT_EQ(LimitHazardDamage(9999, 1000, 1100, .03f, .12f, 1000, window), 30u);
}

TEST(DMScalingPolicy, InvalidSettingsFailClosedInsteadOfSilentlyChangingFormulaVersion)
{
    ScalingSettings settings;
    EXPECT_TRUE(ValidateScalingSettings(settings));
    settings.Version = 2;
    EXPECT_FALSE(ValidateScalingSettings(settings));
    settings = {};
    settings.HealthMaximum = std::numeric_limits<float>::infinity();
    EXPECT_FALSE(ValidateScalingSettings(settings));
    settings = {};
    settings.EnvironmentTier = {1, 1, 1};
    EXPECT_FALSE(ValidateScalingSettings(settings));
}

TEST(DMScalingPolicy, ActorHitSafetyIsTieredAndIdempotentWithoutChargingTheSameTickTwice)
{
    EXPECT_EQ(LimitActorHit(9999, 1000, .20f), 200u);
    EXPECT_EQ(LimitActorHit(9999, 1000, .30f), 300u);
    EXPECT_EQ(LimitActorHit(9999, 1000, .40f), 400u);
    EXPECT_EQ(LimitActorHit(LimitActorHit(9999, 1000, .20f), 1000, .20f), 200u);
    EXPECT_EQ(LimitActorHit(12, 1000, .20f), 12u);
}

TEST(DMScalingPolicy, SoloMeleePressureRisesSmoothlyRatherThanUsingAFullGroupLowLevelDamageBudget)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    EXPECT_NEAR(DamageMultiplier(profile, ReadyGroup(1, 1, 1, 10)), .0334375, .000001);
    EXPECT_NEAR(DamageMultiplier(profile, ReadyGroup(1, 1, 1, 40)), .085, .000001);
    EXPECT_FLOAT_EQ(DamageMultiplier(profile, ReadyGroup(1, 1, 1, 80)), .25f);
    float previous = 0;
    for (uint8_t level = 1; level <= 80; ++level)
    {
        float damage = DamageMultiplier(profile, ReadyGroup(1, 1, 1, level));
        EXPECT_GT(damage, previous);
        previous = damage;
    }
}

TEST(DMScalingPolicy, PreliminaryDamageRemainsUncappedUntilTheFinalCriticalOutcomeIsKnown)
{
    uint32_t beforeArmorAndCrit = LimitActorHit(900, 1000, .20f, false);
    EXPECT_EQ(beforeArmorAndCrit, 900u);
    uint32_t criticalOutcome = beforeArmorAndCrit * 2;
    EXPECT_EQ(LimitActorHit(criticalOutcome, 1000, .20f, true), 200u);
}

TEST(DMScalingPolicy, FullGroupBaselineCannotOneShotLevelSpecificNakedPlayerHealth)
{
    // Human warrior player_class_stats baselines (base HP + native stamina), no gear/buffs.
    std::array<uint32_t, 6> playerHealth{227, 449, 1189, 2609, 5594, 9531};
    std::array<uint32_t, 6> expectedNormal{45, 89, 237, 521, 1118, 1906};
    std::array<uint32_t, 6> incoming{146, 329, 627, 1164, 2828, 4721};
    for (size_t i = 0; i < playerHealth.size(); ++i)
    {
        EXPECT_EQ(LimitActorHit(incoming[i], playerHealth[i], .20f), expectedNormal[i]);
        EXPECT_LT(LimitActorHit(incoming[i] * 2, playerHealth[i], .40f), playerHealth[i]);
    }
}

TEST(DMScalingPolicy, LegitimateLevelUpStartsANewReferenceButAnotherFloorDoesNot)
{
    Gear::Assessment twink;
    twink.Valid = true;
    twink.Level = 10;
    twink.OffensivePower = 3;
    twink.DurabilityPower = 2;
    twink.Readiness = 250;
    auto nextFloor = twink;
    nextFloor.OffensivePower = 1;
    nextFloor.DurabilityPower = 1;
    nextFloor.Readiness = 100;
    EXPECT_FLOAT_EQ(MergeGearHighWater(twink, nextFloor).OffensivePower, 3);
    nextFloor.Level = 20;
    auto newReference = MergeGearHighWater(twink, nextFloor);
    EXPECT_EQ(newReference.Level, 20);
    EXPECT_FLOAT_EQ(newReference.OffensivePower, 1);
    EXPECT_FLOAT_EQ(newReference.DurabilityPower, 1);
    EXPECT_FALSE(GearReferenceLevelAllowed(20, 19));
    EXPECT_EQ(MergeGearHighWater(newReference, twink).Level, 20);
}

TEST(DMScalingPolicy, ANewSpecUsesItsCurrentRoleWithThePreservedNumericBudget)
{
    Gear::Assessment melee;
    melee.Valid = true;
    melee.Level = 80;
    melee.CombatRole = Gear::Role::MeleeDamage;
    melee.OffensivePower = 1.4f;
    melee.DurabilityPower = 1.3f;
    auto healer = melee;
    healer.CombatRole = Gear::Role::Healer;
    healer.PrimaryTree = 1;
    healer.OffensivePower = 1;
    auto preserved = MergeGearHighWater(melee, healer);
    EXPECT_EQ(preserved.CombatRole, Gear::Role::Healer);
    EXPECT_EQ(preserved.PrimaryTree, 1);
    EXPECT_FLOAT_EQ(preserved.OffensivePower, 1.4f);
}

TEST(DMScalingPolicy, ExplicitOffAndItemLevelModesDoNotRequireSourceBackedGearReferences)
{
    auto group = Summarize({{80, 213}});
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    EXPECT_FALSE(MakeScalingContext(profile, group).Valid);
    profile.Scaling.Curve = GearCurve::Off;
    auto fixed = MakeScalingContext(profile, group);
    EXPECT_TRUE(fixed.Valid);
    EXPECT_FLOAT_EQ(fixed.HealthGear, 1);
    profile.Scaling.Curve = GearCurve::ItemLevel;
    auto itemLevel = MakeScalingContext(profile, group);
    EXPECT_TRUE(itemLevel.Valid);
    EXPECT_NEAR(itemLevel.HealthGear, 1.2, .0001);
    EXPECT_NEAR(itemLevel.DamageGear, 1.08, .0001);
}

TEST(DMScalingPolicy, MalformedSnapshotsFailClosedBeforeAnyLevelCastOrUnsafeClamp)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    for (float level : {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(), 0.0f, 81.0f, 1.e30f})
    {
        auto snapshot = ReadyGroup();
        snapshot.AverageLevel = level;
        EXPECT_FALSE(MakeScalingContext(profile, snapshot).Valid);
        EXPECT_FLOAT_EQ(HealthGearMultiplier(profile, snapshot), .75f);
    }
    auto invalid = ReadyGroup();
    invalid.OffensivePower = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FALSE(MakeScalingContext(profile, invalid).Valid);
    invalid = ReadyGroup();
    invalid.DurabilityPower = -1;
    EXPECT_FALSE(MakeScalingContext(profile, invalid).Valid);
    invalid = ReadyGroup();
    invalid.MinimumReadiness = std::numeric_limits<float>::infinity();
    EXPECT_FALSE(MakeScalingContext(profile, invalid).Valid);
    profile.Scaling.ItemLevelStepMinimum = 20;
    profile.Scaling.ItemLevelStepMaximum = 13;
    EXPECT_FALSE(MakeScalingContext(profile, ReadyGroup()).Valid);
    EXPECT_FLOAT_EQ(HealthGearMultiplier(profile, ReadyGroup()), 0);
}

TEST(DMScalingPolicy, GroupBossLowLevelBudgetIsSmoothWhileSoloAndEndgameKeepTheirOwnBaselines)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    EXPECT_NEAR(GroupBossLevelFactor(profile, ReadyGroup(5, 1, 1, 10), true), .31185193, .000001);
    EXPECT_NEAR(GroupBossLevelFactor(profile, ReadyGroup(5, 1, 1, 40), false), .57645646, .000001);
    EXPECT_FLOAT_EQ(GroupBossLevelFactor(profile, ReadyGroup(5, 1, 1, 80), true), 1);
    EXPECT_FLOAT_EQ(GroupBossLevelFactor(profile, ReadyGroup(1, 1, 1, 10), true), 1);
    float previous = 0;
    for (uint8_t level = 1; level <= 80; ++level)
    {
        float value = GroupBossLevelFactor(profile, ReadyGroup(5, 1, 1, level), true);
        EXPECT_GT(value, previous);
        previous = value;
    }
    profile.Scaling.GroupBossHealthMinimum = .5f;
    EXPECT_NEAR(GroupBossLevelFactor(profile, ReadyGroup(5, 1, 1, 10), true), .54123462, .000001);
}

TEST(DMScalingPolicy, GroupModeMapsBothNormalAndHeroicNativeRaidSizesConsistently)
{
    EXPECT_EQ(ModeForGroup(false, 0), Mode::Party);
    EXPECT_EQ(ModeForGroup(false, 1), Mode::Party);
    EXPECT_EQ(ModeForGroup(true, 0), Mode::Raid10);
    EXPECT_EQ(ModeForGroup(true, 1), Mode::Raid25);
    EXPECT_EQ(ModeForGroup(true, 2), Mode::Raid10);
    EXPECT_EQ(ModeForGroup(true, 3), Mode::Raid25);
}

TEST(DMScalingPolicy, CapturedRaidModeCannotSelectAPartyMapOrAnUndersizedRaidLayout)
{
    EXPECT_TRUE(MapSupportsMode(Mode::Party, false, 5));
    EXPECT_TRUE(MapSupportsMode(Mode::Raid10, true, 10));
    EXPECT_TRUE(MapSupportsMode(Mode::Raid25, true, 25));
    EXPECT_TRUE(MapSupportsMode(Mode::Raid25, true, 40));
    EXPECT_FALSE(MapSupportsMode(Mode::Party, true, 40));
    EXPECT_FALSE(MapSupportsMode(Mode::Raid10, false, 5));
    EXPECT_FALSE(MapSupportsMode(Mode::Raid25, true, 10));
    EXPECT_FALSE(MapSupportsMode(Mode::Raid25, false, 25));
}

TEST(DMScalingPolicy, BossLevelsFollowHighestParticipantAndTierWithoutRaisingTrash)
{
    ScalingSettings settings;
    for (auto tier : {Tier::Normal, Tier::Heroic, Tier::Mythic})
    {
        EXPECT_EQ(GeneratedActorLevel(78, 80, tier, true, settings), 83u + uint32_t(tier));
        EXPECT_EQ(GeneratedActorLevel(78, 80, tier, false, settings), 78u);
        EXPECT_EQ(GeneratedActorLevel(1, 1, tier, true, settings), 4u + uint32_t(tier));
    }
    EXPECT_EQ(GeneratedActorLevel(0, 80, Tier::Normal, true, settings), 0);
    EXPECT_EQ(GeneratedActorLevel(80, 81, Tier::Normal, true, settings), 0);
    EXPECT_EQ(GeneratedActorLevel(80, 80, Tier(3), true, settings), 0);
    settings.BossLevelOffsets[1] = 6;
    EXPECT_FALSE(ValidateScalingSettings(settings));
    EXPECT_EQ(GeneratedActorLevel(80, 80, Tier::Heroic, true, settings), 0);
}

TEST(DMScalingPolicy, HigherBossStatsContinueWrathCurveAndRejectPlaceholderOrMissingAnchors)
{
    auto at80 = TargetLevelBaseStats(80, {5342, 9215, 12600}, {47.2377f, 131.186f, 164.924f}, 642, 9729, 5);
    auto at83 = TargetLevelBaseStats(83, {5808, 11570, 13945}, {49.2375f, 136.562f, 177.074f}, 805, 10643, 5);
    auto at84 = ExtendBossBaseStats(84, at80, at83);
    auto at85 = ExtendBossBaseStats(85, at80, at83);
    ASSERT_TRUE(at84.Available);
    ASSERT_TRUE(at85.Available);
    EXPECT_NEAR(at84.Health, 14424.3f, 1);
    EXPECT_GT(at85.Health, at84.Health);
    EXPECT_GT(at85.Damage, at84.Damage);
    EXPECT_GT(at85.AttackPower, at84.AttackPower);
    EXPECT_GT(at85.Armor, at84.Armor);
    EXPECT_TRUE(BuildActorBudget(85, at85, 24, 8).Valid);
    EXPECT_FALSE(BuildActorBudget(85, {}, 24, 8).Valid);
    EXPECT_FALSE(BuildActorBudget(86, at85, 24, 8).Valid);
    EXPECT_FALSE(ExtendBossBaseStats(83, at80, at83).Available);
    EXPECT_FALSE(ExtendBossBaseStats(86, at80, at83).Available);
    EXPECT_FALSE(ExtendBossBaseStats(84, {}, at83).Available);
    auto broken = at83;
    broken.Health = 1;
    EXPECT_FALSE(ExtendBossBaseStats(84, at80, broken).Available);
    broken = at83;
    broken.Armor = 1;
    EXPECT_FALSE(ExtendBossBaseStats(84, at80, broken).Available);
    broken = at83;
    broken.Damage = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FALSE(ExtendBossBaseStats(84, at80, broken).Available);
    broken = at83;
    broken.Available = false;
    EXPECT_FALSE(ExtendBossBaseStats(84, at80, broken).Available);
}

TEST(DMScalingPolicy, TierDamageUsesDurabilityBudgetOnceAndPreservesSoloAndHitCaps)
{
    auto group = ReadyGroup(5, 1, 100);
    auto normal = DefaultProfile(Mode::Party, Tier::Normal);
    auto heroic = DefaultProfile(Mode::Party, Tier::Heroic);
    auto mythic = DefaultProfile(Mode::Party, Tier::Mythic);
    EXPECT_NEAR(DamageMultiplier(normal, group), 4.2f, .0001f);
    EXPECT_NEAR(DamageMultiplier(heroic, group), 8.4f, .0001f);
    EXPECT_NEAR(DamageMultiplier(mythic, group), 12.6f, .0001f);
    EXPECT_NEAR(DamageMultiplier(heroic, ReadyGroup(1)), .5f, .0001f);
    EXPECT_EQ(LimitActorHit(50000, 40000, heroic.Scaling.ActorHitPercent[1]), 12000u);
    EXPECT_EQ(GeneratedActorLevel(80, 80, Tier::Heroic, true, heroic.Scaling), 84);
    auto context = MakeScalingContext(heroic, group);
    EXPECT_TRUE(context.Valid);
    EXPECT_EQ(context.Level, 80);
    EXPECT_FLOAT_EQ(context.ReferenceItemLevel, 200);
}

TEST(DMScalingPolicy, AverageItemLevelAndParticipantCountDriveIndependentCombatBudgets)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Heroic);
    profile.Scaling.Curve = GearCurve::ItemLevel;
    profile.Scaling.ItemLevelHealthGrowth = 1.20f;
    profile.Scaling.ItemLevelDamageGrowth = 1.20f;
    auto group = ReadyGroup();
    EXPECT_NEAR(HealthMultiplier(profile, group), 3.1f, .0001f);
    EXPECT_NEAR(DamageMultiplier(profile, group), 2.8f, .0001f);
    group.AverageItemLevel = 226;
    EXPECT_NEAR(HealthMultiplier(profile, group), 4.464f, .0001f);
    EXPECT_NEAR(DamageMultiplier(profile, group), 4.032f, .0001f);
    group.Participants = 2;
    EXPECT_NEAR(HealthMultiplier(profile, group), 4.464f * std::pow(.4f, .85f), .0001f);
    EXPECT_NEAR(DamageMultiplier(profile, group), 4.032f * std::pow(.4f, .30f), .0001f);
    group.Participants = 1;
    EXPECT_NEAR(HealthMultiplier(profile, group), .3348f, .0001f);
    EXPECT_NEAR(DamageMultiplier(profile, group), .72f, .0001f);
    group.Participants = 5;
    group.AverageItemLevel = 277;
    EXPECT_NEAR(DamageGearMultiplier(profile, group), 2.9445f, .001f);
    group.AverageItemLevel = 400;
    EXPECT_FLOAT_EQ(HealthGearMultiplier(profile, group), 4);
    EXPECT_FLOAT_EQ(DamageGearMultiplier(profile, group), 3);
}

TEST(DMScalingPolicy, EqualMeanItemLevelHasEqualBudgetsRegardlessOfDistributionOrPowerScores)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Heroic);
    profile.Scaling.Curve = GearCurve::ItemLevel;
    profile.Scaling.ItemLevelDamageGrowth = 1.20f;
    auto mixed = Summarize({{80, 200}, {80, 277}});
    auto balanced = Summarize({{80, 226}, {80, 251}});
    mixed.OffensivePower = 10;
    mixed.DurabilityPower = 20;
    balanced.OffensivePower = 1;
    balanced.DurabilityPower = 1;
    EXPECT_FLOAT_EQ(mixed.AverageItemLevel, 238.5f);
    EXPECT_FLOAT_EQ(balanced.AverageItemLevel, 238.5f);
    EXPECT_FLOAT_EQ(HealthMultiplier(profile, mixed), HealthMultiplier(profile, balanced));
    EXPECT_FLOAT_EQ(DamageMultiplier(profile, mixed), DamageMultiplier(profile, balanced));
}
