#include "DMExpeditionPolicy.h"
#include "DMGearPolicy.h"

#include <cmath>
#include <gtest/gtest.h>
#include <limits>

using namespace DungeonMaster::Gear;

namespace
{
MemberPoints Baseline(uint8_t level = 20)
{
    MemberPoints member;
    member.Level = level;
    member.Class = 1;
    member.CombatRole = Role::MeleeDamage;
    member.WeaponLayout = Layout::OneHand;
    member.RawAverageItemLevel = 23;
    member.References[4] = {100, {10, 100}, 1, true};
    member.References[15] = {200, {100, 10}, 2, true};
    member.Items[4] = {100, 1001, {10, 100}, {}, true};
    member.Items[15] = {200, 2001, {100, 10}, {}, true};
    return member;
}

std::array<RawItemPoint, SlotCount> RawBaseline()
{
    std::array<RawItemPoint, SlotCount> result;
    for (uint8_t slot = 0; slot < SlotCount; ++slot)
        result[slot] = {uint64_t(100 + slot), 20};

    return result;
}
}

TEST(DMGearPolicyTest, SourceReferenceLoadoutDefinesOneHundredAndIndependentPowerDimensions)
{
    auto const result = Assess(Baseline());
    ASSERT_TRUE(result.Valid) << result.Failure;
    EXPECT_FLOAT_EQ(result.Readiness, 100);
    EXPECT_FLOAT_EQ(result.OffensivePower, 1);
    EXPECT_FLOAT_EQ(result.DurabilityPower, 1);
    EXPECT_FLOAT_EQ(result.RawAverageItemLevel, 23);
    EXPECT_EQ(result.ExpectedSlots, 2);
    EXPECT_EQ(result.EquippedSlots, 2);
}

TEST(DMGearPolicyTest, SameRawItemLevelCanHaveDifferentEffectiveQuality)
{
    auto common = Baseline();
    auto better = common;
    better.Items[4].Base = {15, 150};
    auto const low = Assess(common);
    auto const high = Assess(better);
    ASSERT_TRUE(low.Valid);
    ASSERT_TRUE(high.Valid);
    EXPECT_FLOAT_EQ(low.RawAverageItemLevel, high.RawAverageItemLevel);
    EXPECT_NEAR(high.Readiness, 116.666667, 0.0001);
    EXPECT_GT(high.OffensivePower, low.OffensivePower);
    EXPECT_GT(high.DurabilityPower, low.DurabilityPower);
}

TEST(DMGearPolicyTest, UnavailableLowLevelSlotsAreExcludedButMissingExpectedSlotsAreZero)
{
    auto member = Baseline(15);
    member.Items[1] = {999, 999, {10000, 10000}, {}, true};
    auto const complete = Assess(member);
    ASSERT_TRUE(complete.Valid);
    EXPECT_FLOAT_EQ(complete.Readiness, 100);
    EXPECT_EQ(complete.ExpectedSlots, 2);
    member.Items[4] = {};
    auto const missing = Assess(member);
    ASSERT_TRUE(missing.Valid);
    EXPECT_NEAR(missing.Readiness, 66.666667, 0.0001);
    EXPECT_EQ(missing.EquippedSlots, 1);
    EXPECT_LT(missing.DurabilityPower, complete.DurabilityPower);
}

TEST(DMGearPolicyTest, LevelProgressionUsesItsOwnReferenceAndDoesNotCompareGroupRawItemLevels)
{
    auto low = Baseline(20);
    auto high = Baseline(80);
    high.RawAverageItemLevel = 200;
    for (uint8_t slot : {4, 15})
    {
        high.Items[slot].Base.Offense *= 10;
        high.Items[slot].Base.Durability *= 10;
        high.References[slot].Value = high.Items[slot].Base;
    }
    auto const mixed = Aggregate({Assess(low), Assess(high)});
    ASSERT_TRUE(mixed.Valid);
    EXPECT_FLOAT_EQ(mixed.AverageReadiness, 100);
    EXPECT_FLOAT_EQ(mixed.MinimumReadiness, 100);
    EXPECT_FLOAT_EQ(mixed.OffensivePower, 1);
    for (uint8_t slot : {4, 15})
    {
        low.References[slot].Value.Offense *= 2;
        low.References[slot].Value.Durability *= 2;
    }
    low.Level = 40;
    EXPECT_FLOAT_EQ(Assess(low).Readiness, 50);
}

TEST(DMGearPolicyTest, EnhancementsAreCappedForAdmissionButFullActivePowerStillDetectsUpgrades)
{
    auto member = Baseline();
    member.Items[4].Enhancement = {100000, 100000};
    auto const enhanced = Assess(member);
    ASSERT_TRUE(enhanced.Valid);
    EXPECT_FLOAT_EQ(enhanced.Readiness, 105);
    EXPECT_NEAR(enhanced.OffensivePower, 1.666667, 0.0001);
    EXPECT_NEAR(enhanced.DurabilityPower, 1.666667, 0.0001);
    member.EnhancementCap = 0;
    auto const capped = Assess(member);
    ASSERT_TRUE(capped.Valid);
    EXPECT_FLOAT_EQ(capped.Readiness, 100);
    EXPECT_FLOAT_EQ(capped.OffensivePower, enhanced.OffensivePower);
}

TEST(DMGearPolicyTest, BrokenItemsAndTheirEnchantmentsGiveNoBudget)
{
    auto member = Baseline();
    member.Items[4].Broken = true;
    member.Items[4].Enhancement = {100000, 100000};
    auto const result = Assess(member);
    ASSERT_TRUE(result.Valid);
    EXPECT_NEAR(result.Readiness, 66.666667, 0.0001);
    EXPECT_NEAR(result.OffensivePower, 0.666667, 0.0001);
    member.Items[15].Broken = true;
    EXPECT_FALSE(Assess(member).Valid);
}

TEST(DMGearPolicyTest, OneExtremeSlotCannotHideEveryMissingArmorSlot)
{
    auto member = Baseline();
    for (uint8_t slot = 0; slot < 15; ++slot)
        if (slot != 3)
        {
            member.References[slot] = {uint32_t(100 + slot), {10, 100}, 1, true};
            member.Items[slot] = {};
        }
    member.Items[15].Base = {1000000, 1000000};
    auto const result = Assess(member);
    ASSERT_TRUE(result.Valid);
    EXPECT_FLOAT_EQ(result.Readiness, 37.5f);
    EXPECT_FLOAT_EQ(result.OffensivePower, 0.375f);
    EXPECT_LT(result.Readiness, 95);
    EXPECT_EQ(result.EquippedSlots, 1);
    EXPECT_EQ(result.ExpectedSlots, 15);
}

TEST(DMGearPolicyTest, CanonicalWeaponPackageTreatsTwoHandAndDualWieldEquallyWithoutDoubleCounting)
{
    auto dual = Baseline();
    dual.CombineWeaponSlots = true;
    dual.WeaponLayout = Layout::DualWield;
    dual.References[15].Value = {150, 15};
    dual.References[16] = {300, {50, 5}, 1, true};
    dual.Items[16] = {300, 3001, {50, 5}, {}, true};
    auto twoHand = dual;
    twoHand.WeaponLayout = Layout::TwoHand;
    twoHand.Items[15].Base = {150, 15};
    twoHand.Items[15].TwoHand = true;
    twoHand.Items[16] = {};
    auto const a = Assess(dual);
    auto const b = Assess(twoHand);
    ASSERT_TRUE(a.Valid);
    ASSERT_TRUE(b.Valid);
    EXPECT_FLOAT_EQ(a.Readiness, 100);
    EXPECT_FLOAT_EQ(b.Readiness, 100);
    EXPECT_FLOAT_EQ(a.OffensivePower, b.OffensivePower);
    EXPECT_FLOAT_EQ(a.DurabilityPower, b.DurabilityPower);
    EXPECT_EQ(a.ExpectedSlots, 2);
    EXPECT_EQ(b.ExpectedSlots, 2);
}

TEST(DMGearPolicyTest, RemovingOffhandCannotShrinkCanonicalDenominatorAndImproveReadiness)
{
    auto member = Baseline();
    member.CombineWeaponSlots = true;
    member.References[15].Value = {150, 15};
    member.Items[16] = {300, 3001, {50, 5}, {}, true};
    auto const withOffhand = Assess(member);
    member.Items[16] = {};
    auto const without = Assess(member);
    ASSERT_TRUE(withOffhand.Valid);
    ASSERT_TRUE(without.Valid);
    EXPECT_FLOAT_EQ(withOffhand.Readiness, 100);
    EXPECT_NEAR(without.Readiness, 77.777778, 0.0001);
    EXPECT_LT(without.OffensivePower, withOffhand.OffensivePower);
    EXPECT_LT(without.DurabilityPower, withOffhand.DurabilityPower);
}

TEST(DMGearPolicyTest, ShieldTankRequiresShieldWhileBearAndDeathKnightDoNot)
{
    auto member = Baseline();
    member.CombatRole = Role::Tank;
    member.WeaponLayout = Layout::Shield;
    EXPECT_FALSE(Assess(member).Valid);
    member.Items[16] = {300, 3001, {0, 30}, {}, true, false, false, true};
    EXPECT_TRUE(Assess(member).Valid);
    member.Items[16].Broken = true;
    EXPECT_FALSE(Assess(member).Valid);
    for (uint8_t playerClass : {6, 11})
    {
        member.Class = playerClass;
        member.WeaponLayout = Layout::TwoHand;
        member.Items[15].TwoHand = true;
        member.Items[16] = {};
        EXPECT_TRUE(Assess(member).Valid) << unsigned(playerClass);
    }
}

TEST(DMGearPolicyTest, HunterRequiresRangedAndDoesNotUseMeleeWeaponDpsAsItsPrimaryPower)
{
    Components weapon;
    weapon.WeaponDps = 10;
    EXPECT_DOUBLE_EQ(ScoreComponents(weapon, 3, Role::RangedDamage, 15).Offense, 0);
    EXPECT_DOUBLE_EQ(ScoreComponents(weapon, 3, Role::RangedDamage, 17).Offense, 140);
    weapon.Strength = 100;
    EXPECT_DOUBLE_EQ(ScoreComponents(weapon, 3, Role::RangedDamage, 17).Offense, 140);
    EXPECT_DOUBLE_EQ(ScoreComponents(weapon, 1, Role::MeleeDamage, 15).Offense, 340);
    EXPECT_DOUBLE_EQ(ScoreComponents(weapon, 1, Role::MeleeDamage, 16).Offense, 270);
    auto member = Baseline();
    member.Class = 3;
    member.CombatRole = Role::RangedDamage;
    member.WeaponLayout = Layout::Ranged;
    EXPECT_FALSE(Assess(member).Valid);
    member.Items[17] = {400, 4001, {140, 0}, {}, true};
    member.References[17] = {400, {140, 0}, 2, true};
    EXPECT_TRUE(Assess(member).Valid);
    member.Items[17].Broken = true;
    EXPECT_FALSE(Assess(member).Valid);
}

TEST(DMGearPolicyTest, WandIsMinorUtilityAndFeralUsesNativeFeralAttackPowerRatherThanRawWeaponDps)
{
    Components weapon;
    weapon.WeaponDps = 100;
    weapon.FeralAttackPower = 40;
    EXPECT_DOUBLE_EQ(ScoreComponents(weapon, 11, Role::MeleeDamage, 15).Offense, 40);
    EXPECT_DOUBLE_EQ(ScoreComponents(weapon, 8, Role::SpellDamage, 17).Offense, 700);
    EXPECT_DOUBLE_EQ(ScoreComponents(weapon, 5, Role::Healer, 17).Offense, 0);
    auto member = Baseline();
    member.Class = 8;
    member.CombatRole = Role::SpellDamage;
    member.References[17] = {400, {700, 0}, 0.25, true};
    member.Items[17] = {400, 4001, {700000, 0}, {}, true};
    auto const result = Assess(member);
    ASSERT_TRUE(result.Valid);
    EXPECT_NEAR(result.Readiness, 115.384615, 0.0001);
}

TEST(DMGearPolicyTest, RoleBudgetsRejectOffSpecStrengthForHealersAndRetainUsefulCasterStats)
{
    Components value;
    value.Strength = 20;
    value.SpellPower = 10;
    value.Intellect = 10;
    value.Spirit = 5;
    value.Stamina = 3;
    value.Armor = 1000;
    auto const heal = ScoreComponents(value, 2, Role::Healer, 4);
    auto const melee = ScoreComponents(value, 1, Role::MeleeDamage, 4);
    EXPECT_DOUBLE_EQ(heal.Offense, 21);
    EXPECT_DOUBLE_EQ(heal.Durability, 110);
    EXPECT_DOUBLE_EQ(melee.Offense, 40);
    value.Strength = 20000;
    EXPECT_DOUBLE_EQ(ScoreComponents(value, 2, Role::Healer, 4).Offense, heal.Offense);
}

TEST(DMGearPolicyTest, NegativeNativeItemStatsReduceBudgetRatherThanDisappearing)
{
    Components value;
    value.Strength = 10;
    value.Agility = -5;
    value.Stamina = 10;
    value.Health = -20;
    auto const cursed = ScoreComponents(value, 1, Role::MeleeDamage, 4);
    EXPECT_DOUBLE_EQ(cursed.Offense, 16.25);
    EXPECT_DOUBLE_EQ(cursed.Durability, 80);
    value.Agility = 0;
    value.Health = 0;
    auto const ordinary = ScoreComponents(value, 1, Role::MeleeDamage, 4);
    EXPECT_LT(cursed.Offense, ordinary.Offense);
    EXPECT_LT(cursed.Durability, ordinary.Durability);
    value.Strength = -100;
    value.Stamina = -100;
    EXPECT_DOUBLE_EQ(ScoreComponents(value, 1, Role::MeleeDamage, 4).Offense, 0);
    EXPECT_DOUBLE_EQ(ScoreComponents(value, 1, Role::MeleeDamage, 4).Durability, 0);
}

TEST(DMGearPolicyTest, BearExcludesDefenseParryAndBlockWhileDeathKnightExcludesOnlyBlock)
{
    Components value;
    value.Defense = 10;
    value.Parry = 10;
    value.Block = 10;
    value.BlockValue = 10;
    value.Dodge = 10;
    EXPECT_DOUBLE_EQ(ScoreComponents(value, 11, Role::Tank, 4).Durability, 50);
    EXPECT_DOUBLE_EQ(ScoreComponents(value, 6, Role::Tank, 4).Durability, 170);
    EXPECT_DOUBLE_EQ(ScoreComponents(value, 1, Role::Tank, 4).Durability, 206);
    EXPECT_DOUBLE_EQ(ScoreComponents(value, 2, Role::Tank, 4).Durability, 206);
}

TEST(DMGearPolicyTest, TalentRoleMappingAndExplicitFrostPresenceCoverEveryDeathKnightTree)
{
    EXPECT_EQ(ResolveRole(1, 2), Role::Tank);
    EXPECT_EQ(ResolveRole(2, 0), Role::Healer);
    EXPECT_EQ(ResolveRole(2, 1), Role::Tank);
    EXPECT_EQ(ResolveRole(2, 2), Role::MeleeDamage);
    EXPECT_EQ(ResolveRole(3, 0), Role::RangedDamage);
    EXPECT_EQ(ResolveRole(5, 2), Role::SpellDamage);
    EXPECT_EQ(ResolveRole(7, 2), Role::Healer);
    EXPECT_EQ(ResolveRole(11, 1), Role::MeleeDamage);
    EXPECT_EQ(ResolveRole(11, 1, true), Role::Tank);
    for (uint8_t tree = 0; tree < 3; ++tree)
    {
        EXPECT_EQ(ResolveRole(6, tree), Role::MeleeDamage);
        EXPECT_EQ(ResolveRole(6, tree, false, true), Role::Tank);
    }
    EXPECT_EQ(ResolveRole(10, 0), Role::Automatic);
    EXPECT_EQ(ResolveRole(1, 3), Role::Automatic);
}

TEST(DMGearPolicyTest, ArmorReferenceTracksNativeLevelFortyTrainingBoundaryAndClassRestrictions)
{
    EXPECT_EQ(RecommendedArmorSubclass(1, 39), 3);
    EXPECT_EQ(RecommendedArmorSubclass(1, 40), 4);
    EXPECT_EQ(RecommendedArmorSubclass(2, 39), 3);
    EXPECT_EQ(RecommendedArmorSubclass(2, 40), 4);
    EXPECT_EQ(RecommendedArmorSubclass(3, 39), 2);
    EXPECT_EQ(RecommendedArmorSubclass(3, 40), 3);
    EXPECT_EQ(RecommendedArmorSubclass(7, 39), 2);
    EXPECT_EQ(RecommendedArmorSubclass(7, 40), 3);
    EXPECT_EQ(RecommendedArmorSubclass(6, 55), 4);
    EXPECT_EQ(RecommendedArmorSubclass(11, 80), 2);
    EXPECT_EQ(RecommendedArmorSubclass(8, 80), 1);
    EXPECT_EQ(RecommendedArmorSubclass(10, 80), 0);
    EXPECT_EQ(RecommendedArmorSubclass(1, 0), 0);
    EXPECT_EQ(RecommendedArmorSubclass(1, 81), 0);
}

TEST(DMGearPolicyTest, UnknownClassImpossibleRoleAndInvalidLevelsFailClosed)
{
    for (uint8_t playerClass : {0, 10, 12, 255})
    {
        auto member = Baseline();
        member.Class = playerClass;
        EXPECT_FALSE(Assess(member).Valid) << unsigned(playerClass);
    }
    auto member = Baseline();
    for (uint8_t level : {0, 81, 255})
    {
        member.Level = level;
        EXPECT_FALSE(Assess(member).Valid);
    }
    member = Baseline();
    member.Class = 8;
    member.CombatRole = Role::Tank;
    EXPECT_FALSE(Assess(member).Valid);
    member.CombatRole = Role::Automatic;
    EXPECT_FALSE(Assess(member).Valid);
}

TEST(DMGearPolicyTest, NonFiniteNegativeAndMissingReferencesFailClosed)
{
    auto member = Baseline();
    member.References = {};
    EXPECT_FALSE(Assess(member).Valid);
    member = Baseline();
    member.Items[4].Base.Offense = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(Assess(member).Valid);
    member = Baseline();
    member.References[4].Value.Durability = -1;
    EXPECT_FALSE(Assess(member).Valid);
    member = Baseline();
    member.RawAverageItemLevel = std::numeric_limits<float>::infinity();
    EXPECT_FALSE(Assess(member).Valid);
    member = Baseline();
    member.EnhancementCap = 0.51;
    EXPECT_FALSE(Assess(member).Valid);
    member = Baseline();
    member.PerSlotCap = 0.99;
    EXPECT_FALSE(Assess(member).Valid);
    Components hostile;
    hostile.Spirit = std::numeric_limits<double>::quiet_NaN();
    EXPECT_TRUE(std::isnan(ScoreComponents(hostile, 1, Role::MeleeDamage, 4).Offense));
}

TEST(DMGearPolicyTest, CasterWithoutOffensiveReferenceUsesInnatePowerAtEverySupportedLevel)
{
    for (uint8_t level : {1, 9, 10, 20, 60, 80})
        for (uint8_t playerClass : {2, 5, 7, 8, 9, 11})
        {
            auto member = Baseline(level);
            member.Class = playerClass;
            member.CombatRole = playerClass == 2 || playerClass == 5 || playerClass == 11
                ? Role::Healer : Role::SpellDamage;
            for (uint8_t slot : {4, 15})
            {
                member.Items[slot].Base.Offense = 0;
                member.References[slot].Value.Offense = 0;
            }
            auto const result = Assess(member);
            ASSERT_TRUE(result.Valid) << unsigned(level) << ":" << unsigned(playerClass) << ":" << result.Failure;
            EXPECT_FLOAT_EQ(result.Readiness, 100);
            EXPECT_FLOAT_EQ(result.OffensivePower, 1);
        }
}

TEST(DMGearPolicyTest, StarterCastersRemainValidWithoutStatGearOrWandButDoNotGainHeroicReadiness)
{
    for (uint8_t level : {10, 20})
        for (uint8_t playerClass : {5, 8, 9})
        {
            auto member = Baseline(level);
            member.Class = playerClass;
            member.CombatRole = playerClass == 5 ? Role::Healer : Role::SpellDamage;
            member.Items[4].Base = {0, 10};
            member.Items[15].Base = {0, 0};
            ASSERT_FALSE(member.Items[17].Present);
            auto const availableOffense = Assess(member);
            ASSERT_TRUE(availableOffense.Valid) << availableOffense.Failure;
            EXPECT_FLOAT_EQ(availableOffense.OffensivePower, 0);
            EXPECT_NEAR(availableOffense.Readiness, 3.030303, 0.0001);
            auto snapshot = DungeonMaster::Expedition::Summarize({{level, member.RawAverageItemLevel}});
            snapshot.GearValid = availableOffense.Valid;
            snapshot.AverageReadiness = availableOffense.Readiness;
            snapshot.MinimumReadiness = availableOffense.Readiness;
            auto normal = DungeonMaster::Expedition::DefaultProfile(DungeonMaster::Expedition::Mode::Party,
                DungeonMaster::Expedition::Tier::Normal);
            EXPECT_TRUE(DungeonMaster::Expedition::EntryFailure(normal, snapshot).empty());
            if (level == 20)
                for (auto tier : {DungeonMaster::Expedition::Tier::Heroic, DungeonMaster::Expedition::Tier::Mythic})
                {
                    auto gated = DungeonMaster::Expedition::DefaultProfile(
                        DungeonMaster::Expedition::Mode::Party, tier);
                    EXPECT_EQ(DungeonMaster::Expedition::EntryFailure(gated, snapshot),
                        "Your group's average level-relative gear readiness is too low.");
                }
            for (uint8_t slot : {4, 15})
                member.References[slot].Value.Offense = 0;

            auto const noOffenseReference = Assess(member);
            ASSERT_TRUE(noOffenseReference.Valid) << noOffenseReference.Failure;
            EXPECT_FLOAT_EQ(noOffenseReference.OffensivePower, 1);
            EXPECT_NEAR(noOffenseReference.Readiness, 3.333333, 0.0001);
            EXPECT_LT(noOffenseReference.Readiness, 95);
            EXPECT_LT(noOffenseReference.Readiness, 110);
            member.Items[4] = {};
            member.Items[15] = {};
            auto const naked = Assess(member);
            ASSERT_TRUE(naked.Valid) << naked.Failure;
            EXPECT_FLOAT_EQ(naked.Readiness, 0);
            EXPECT_FLOAT_EQ(naked.OffensivePower, 1);
        }
}

TEST(DMGearPolicyTest, InnateCasterPowerNeverReplacesMissingOrInvalidReferenceSources)
{
    auto member = Baseline(20);
    member.Class = 8;
    member.CombatRole = Role::SpellDamage;
    for (uint8_t slot : {4, 15})
        member.References[slot].Value.Offense = 0;

    ASSERT_TRUE(Assess(member).Valid);
    auto invalid = member;
    invalid.References = {};
    EXPECT_FALSE(Assess(invalid).Valid);
    invalid = member;
    invalid.References[4].Entry = 0;
    EXPECT_FALSE(Assess(invalid).Valid);
    invalid = member;
    invalid.References[4].Value.Durability = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(Assess(invalid).Valid);
    for (uint8_t level : {1, 10, 20, 80})
    {
        auto physical = member;
        physical.Class = 1;
        physical.CombatRole = Role::MeleeDamage;
        physical.Level = level;
        EXPECT_FALSE(Assess(physical).Valid);
    }
}

TEST(DMGearPolicyTest, AggregateRetainsWeakestMemberAndIsDeterministicAcrossRosterOrder)
{
    auto a = Assess(Baseline());
    auto b = a;
    a.Readiness = 90;
    a.OffensivePower = 0.8f;
    a.DurabilityPower = 1.1f;
    b.Readiness = 130;
    b.OffensivePower = 1.4f;
    b.DurabilityPower = 0.9f;
    b.Fingerprint++;
    auto const group = Aggregate({a, b});
    auto const reversed = Aggregate({b, a});
    ASSERT_TRUE(group.Valid);
    EXPECT_EQ(group.Members, 2);
    EXPECT_FLOAT_EQ(group.AverageReadiness, 110);
    EXPECT_FLOAT_EQ(group.MinimumReadiness, 90);
    EXPECT_FLOAT_EQ(group.OffensivePower, 1.1f);
    EXPECT_FLOAT_EQ(group.DurabilityPower, 1);
    EXPECT_EQ(group.Fingerprint, reversed.Fingerprint);
    EXPECT_FLOAT_EQ(group.AverageReadiness, reversed.AverageReadiness);
    b.Valid = false;
    EXPECT_FALSE(Aggregate({a, b}).Valid);
    EXPECT_FALSE(Aggregate({}).Valid);
    b.Valid = true;
    b.Readiness = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FALSE(Aggregate({a, b}).Valid);
}

TEST(DMGearPolicyTest, FingerprintTracksItemEnhancementRoleReferenceAndPolicyWithoutMutatingInputs)
{
    auto member = Baseline();
    auto const original = Assess(member);
    ASSERT_TRUE(original.Valid);
    EXPECT_EQ(original.Fingerprint, Assess(member).Fingerprint);
    auto changed = member;
    changed.Items[4].Fingerprint++;
    EXPECT_NE(original.Fingerprint, Assess(changed).Fingerprint);
    changed = member;
    changed.Items[4].Enhancement.Offense = 1;
    EXPECT_NE(original.Fingerprint, Assess(changed).Fingerprint);
    changed = member;
    changed.PrimaryTree = 1;
    EXPECT_NE(original.Fingerprint, Assess(changed).Fingerprint);
    changed = member;
    changed.References[4].Value.Durability++;
    EXPECT_NE(original.Fingerprint, Assess(changed).Fingerprint);
    changed = member;
    changed.EnhancementCap = 0.1;
    EXPECT_NE(original.Fingerprint, Assess(changed).Fingerprint);
    EXPECT_EQ(member.Items[4].Fingerprint, 1001u);
    EXPECT_DOUBLE_EQ(member.Items[4].Enhancement.Offense, 0);
}

TEST(DMGearPolicyTest, NativeMetaConditionsHonorAbsoluteAndRelativeBoundaryComparisons)
{
    EXPECT_TRUE(MetaConditionsMet({0, 1, 0, 0}, {{2, 2, 0, 2}}));
    EXPECT_FALSE(MetaConditionsMet({0, 2, 0, 0}, {{2, 2, 0, 2}}));
    EXPECT_TRUE(MetaConditionsMet({0, 2, 0, 0}, {{2, 3, 0, 1}}));
    EXPECT_FALSE(MetaConditionsMet({0, 1, 0, 0}, {{2, 3, 0, 1}}));
    EXPECT_TRUE(MetaConditionsMet({0, 1, 0, 0}, {{2, 5, 0, 1}}));
    EXPECT_FALSE(MetaConditionsMet({0, 0, 0, 0}, {{2, 5, 0, 1}}));
    EXPECT_TRUE(MetaConditionsMet({0, 3, 0, 2}, {{2, 3, 4, 0}}));
    EXPECT_FALSE(MetaConditionsMet({0, 2, 0, 2}, {{2, 3, 4, 0}}));
    EXPECT_FALSE(MetaConditionsMet({0, 3, 0, 2}, {{2, 9, 0, 1}}));
    EXPECT_FALSE(MetaConditionsMet({0, 3, 0, 2}, {{5, 5, 0, 1}}));
    EXPECT_TRUE(MetaConditionsMet({}, {{0, 0, 0, 0}}));
}

TEST(DMGearPolicyTest, ScalingUsesNativeMaximumLevelAndWideTruncatedStatArithmetic)
{
    EXPECT_EQ(EffectiveScalingLevel(20, 80), 20u);
    EXPECT_EQ(EffectiveScalingLevel(80, 60), 60u);
    EXPECT_EQ(EffectiveScalingLevel(60, 60), 60u);
    EXPECT_EQ(ScalingStatAmount(3000, 8000), 2400u);
    EXPECT_EQ(ScalingStatAmount(12345, 6000), 7407u);
    EXPECT_EQ(ScalingStatAmount(0, 6000), 0u);
    EXPECT_EQ(ScalingStatAmount(1000000, 1000000), 100000000u);
}

TEST(DMGearPolicyTest, AtomicWeaponSwapPreservesBothIdentitiesAndNeverDuplicatesTheReplacement)
{
    std::array<uint64_t, SlotCount> items = {};
    items[15] = 1001;
    items[16] = 2001;
    auto const plan = PlanEquipmentReplacement(items, 16, 1001);
    ASSERT_TRUE(plan.Valid);
    EXPECT_EQ(plan.SourceSlot, 15);
    EXPECT_EQ(plan.Items[15], 2001u);
    EXPECT_EQ(plan.Items[16], 1001u);
    EXPECT_EQ(items[15], 1001u);
    EXPECT_EQ(items[16], 2001u);
    auto const reverse = PlanEquipmentReplacement(plan.Items, 15, 1001);
    ASSERT_TRUE(reverse.Valid);
    EXPECT_EQ(reverse.Items, items);
}

TEST(DMGearPolicyTest, AtomicRingAndTrinketSwapsPreserveLoadoutWhileInventoryReplacementReplacesOnlyDestination)
{
    for (uint8_t slot : {10, 12})
    {
        std::array<uint64_t, SlotCount> items = {};
        items[slot] = 1001;
        items[slot + 1] = 2001;
        auto const swap = PlanEquipmentReplacement(items, slot, 2001);
        ASSERT_TRUE(swap.Valid);
        EXPECT_EQ(swap.Items[slot], 2001u);
        EXPECT_EQ(swap.Items[slot + 1], 1001u);
        auto const inventory = PlanEquipmentReplacement(items, slot, 3001);
        ASSERT_TRUE(inventory.Valid);
        EXPECT_EQ(inventory.SourceSlot, -1);
        EXPECT_EQ(inventory.Items[slot], 3001u);
        EXPECT_EQ(inventory.Items[slot + 1], 2001u);
        auto const unchanged = PlanEquipmentReplacement(items, slot, 1001);
        ASSERT_TRUE(unchanged.Valid);
        EXPECT_EQ(unchanged.Items, items);
    }
}

TEST(DMGearPolicyTest, ReplacementRejectsCrossSlotMovesDuplicateIdentitiesAndInvalidDestination)
{
    std::array<uint64_t, SlotCount> items = {};
    items[0] = 1001;
    EXPECT_FALSE(PlanEquipmentReplacement(items, 1, 1001).Valid);
    EXPECT_FALSE(PlanEquipmentReplacement(items, 19, 1001).Valid);
    items[1] = 1001;
    EXPECT_FALSE(PlanEquipmentReplacement(items, 0, 2001).Valid);
    items[1] = 0;
    auto const remove = PlanEquipmentReplacement(items, 0, 0);
    ASSERT_TRUE(remove.Valid);
    EXPECT_EQ(remove.Items[0], 0u);
    EXPECT_EQ(remove.SourceSlot, -1);
}

TEST(DMGearPolicyTest, LootSourceZeroChanceRequiresAGroupWithRemainingExplicitProbability)
{
    auto const result = FirstRollReachability({{0, 0}, {0, 1}, {1, 99}, {1, 0}, {2, 100}, {2, 0}});
    ASSERT_EQ(result.size(), 6);
    EXPECT_FALSE(result[0]);
    EXPECT_TRUE(result[1]);
    EXPECT_TRUE(result[2]);
    EXPECT_TRUE(result[3]);
    EXPECT_TRUE(result[4]);
    EXPECT_FALSE(result[5]);
}

TEST(DMGearPolicyTest, LootSourceReachabilityHonorsNativeExplicitOrderModeAndMissingDefinitions)
{
    auto const result = FirstRollReachability({{1, 100}, {1, 25}, {1, 0},
        {2, 100, false}, {2, 0}, {3, 100, true, false}, {3, 0}, {4, 60}, {4, 40}, {4, 0}});
    ASSERT_EQ(result.size(), 10);
    EXPECT_TRUE(result[0]);
    EXPECT_FALSE(result[1]);
    EXPECT_FALSE(result[2]);
    EXPECT_FALSE(result[3]);
    EXPECT_TRUE(result[4]);
    EXPECT_FALSE(result[5]);
    EXPECT_TRUE(result[6]);
    EXPECT_TRUE(result[7]);
    EXPECT_TRUE(result[8]);
    EXPECT_FALSE(result[9]);
    EXPECT_EQ(FirstRollReachability({{128, 1}, {0, -1}, {0, std::numeric_limits<double>::quiet_NaN()}}),
        (std::vector<bool>{false, false, false}));
}

TEST(DMGearPolicyTest, RawReplacementUsesNativeFifteenSlotsAndHeirloomScalingWithoutSourceReferences)
{
    auto items = RawBaseline();
    for (uint8_t slot : {3, 16, 17, 18})
        items[slot].ItemLevel = 9000;

    auto const unchanged = AssessRawItemLevelReplacement(20, items, 4, items[4]);
    ASSERT_TRUE(unchanged.Valid);
    EXPECT_FLOAT_EQ(unchanged.RawAverageItemLevel, 20);
    auto const upgraded = AssessRawItemLevelReplacement(20, items, 4, {2000, 35});
    ASSERT_TRUE(upgraded.Valid);
    EXPECT_FLOAT_EQ(upgraded.RawAverageItemLevel, 21);
    auto const heirloom = AssessRawItemLevelReplacement(20, items, 15, {2000, 999, true});
    ASSERT_TRUE(heirloom.Valid);
    EXPECT_NEAR(heirloom.RawAverageItemLevel, 21.773333, 0.0001);
    auto const leveled = AssessRawItemLevelReplacement(40, items, 15, {2000, 999, true});
    ASSERT_TRUE(leveled.Valid);
    EXPECT_NEAR(leveled.RawAverageItemLevel, 24.88, 0.0001);
    auto const sparse = AssessRawItemLevelReplacement(20, {}, 15, {2000, 30});
    ASSERT_TRUE(sparse.Valid);
    EXPECT_FLOAT_EQ(sparse.RawAverageItemLevel, 2);
    EXPECT_EQ(items[4].ItemLevel, 20u);
}

TEST(DMGearPolicyTest, RawAtomicWeaponAndJewelrySwapsNeverDoubleCountTheMovedItem)
{
    auto items = RawBaseline();
    items[15].ItemLevel = 30;
    items[16].ItemLevel = 10;
    auto const swapped = AssessRawItemLevelReplacement(20, items, 16, items[15]);
    ASSERT_TRUE(swapped.Valid);
    EXPECT_EQ(swapped.SourceSlot, 15);
    EXPECT_NEAR(swapped.RawAverageItemLevel, 19.333333, 0.0001);
    EXPECT_EQ(items[15].ItemLevel, 30u);
    EXPECT_EQ(items[16].ItemLevel, 10u);
    for (uint8_t slot : {10, 12})
    {
        items[slot].ItemLevel = 10;
        items[slot + 1].ItemLevel = 30;
        auto const jewelry = AssessRawItemLevelReplacement(20, items, slot, items[slot + 1]);
        ASSERT_TRUE(jewelry.Valid);
        EXPECT_EQ(jewelry.SourceSlot, slot + 1);
        EXPECT_NEAR(jewelry.RawAverageItemLevel, 20.666667, 0.0001);
    }
}

TEST(DMGearPolicyTest, RawReplacementRejectsInvalidLevelsCrossSlotsDuplicateIdentitiesAndTwoHandConflicts)
{
    auto items = RawBaseline();
    EXPECT_FALSE(AssessRawItemLevelReplacement(0, items, 4, items[4]).Valid);
    EXPECT_FALSE(AssessRawItemLevelReplacement(81, items, 4, items[4]).Valid);
    EXPECT_FALSE(AssessRawItemLevelReplacement(20, items, 19, items[4]).Valid);
    EXPECT_FALSE(AssessRawItemLevelReplacement(20, items, 1, items[0]).Valid);
    EXPECT_FALSE(AssessRawItemLevelReplacement(20, items, 15, {2000, 50, false, true}).Valid);
    EXPECT_TRUE(AssessRawItemLevelReplacement(20, items, 15, {2000, 50, false, true}, true).Valid);
    items[11].Identity = items[10].Identity;
    EXPECT_FALSE(AssessRawItemLevelReplacement(20, items, 4, items[4]).Valid);
}
