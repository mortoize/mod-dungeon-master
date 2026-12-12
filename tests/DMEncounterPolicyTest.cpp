/* mod-dungeon-master — encounter regression tests, AGPL v3 */
#include "DMEncounterPolicy.h"

#include <algorithm>
#include <array>
#include <gtest/gtest.h>
#include <limits>
#include <set>

using namespace DungeonMaster::Expedition;

TEST(DMEncounterPolicy, MechanicDamageClampsInWideArithmeticBeforeNarrowing)
{
    constexpr int32_t maximum = std::numeric_limits<int32_t>::max();
    EXPECT_EQ(ClampMechanicDamage(49.75, 1.5), 74);
    EXPECT_EQ(ClampMechanicDamage(.2, .5), 1);
    EXPECT_EQ(ClampMechanicDamage(maximum, 1), maximum);
    EXPECT_EQ(ClampMechanicDamage(double(maximum) - 1, 1), maximum - 1);
    EXPECT_EQ(ClampMechanicDamage(double(maximum) + 1, 1), maximum);
    EXPECT_EQ(ClampMechanicDamage(std::numeric_limits<float>::max(), 2), maximum);
    EXPECT_EQ(ClampMechanicDamage(std::numeric_limits<double>::max(), 2), maximum);
    EXPECT_EQ(ClampMechanicDamage(-1, -1), 1);
    EXPECT_EQ(ClampMechanicDamage(0, 5), 1);
    EXPECT_EQ(ClampMechanicDamage(100, 0), 1);
    for (double invalid : {std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()})
    {
        EXPECT_EQ(ClampMechanicDamage(invalid, 2), 1);
        EXPECT_EQ(ClampMechanicDamage(100, invalid), 1);
    }
}

TEST(DMEncounterPolicy, ThresholdsAndLoadoutsRespectTheConfiguredEnvelope)
{
    EncounterSettings settings;
    EncounterContext context;
    context.Participants = 5;
    context.RoomRadius = 20;
    std::set<size_t> seenCounts;
    std::set<uint32_t> seenSchools;
    for (uint64_t seed = 1; seed <= 1000; ++seed)
    {
        context.RunSeed = seed;
        auto plan = GenerateEncounterPlan(context, settings);
        ASSERT_TRUE(plan.IsValid()) << seed << ':' << plan.Failure;
        seenCounts.insert(plan.Phases.size());
        ASSERT_GE(plan.Phases.size(), 1u);
        ASSERT_LE(plan.Phases.size(), 3u);
        for (size_t phase = 0; phase < plan.Phases.size(); ++phase)
        {
            auto const& current = plan.Phases[phase];
            seenSchools.insert(current.SchoolMask);
            EXPECT_GE(current.Mechanics.size(), 2u);
            EXPECT_LE(current.Mechanics.size(), 5u);
            for (size_t left = 0; left < current.Mechanics.size(); ++left)
                for (size_t right = left + 1; right < current.Mechanics.size(); ++right)
                    EXPECT_TRUE(MechanicsCompatible(GetMechanic(current.Mechanics[left]), GetMechanic(current.Mechanics[right])));

            if (!phase)
                continue;

            EXPECT_GE(current.EnterBelowPercent, settings.MinimumThreshold);
            EXPECT_LE(current.EnterBelowPercent, settings.MaximumThreshold);
            EXPECT_NE(current.Mechanics, plan.Phases[phase - 1].Mechanics);
            if (phase > 1)
            {
                EXPECT_GE(plan.Phases[phase - 1].EnterBelowPercent - current.EnterBelowPercent, settings.MinimumThresholdGap);
            }
        }
    }
    EXPECT_EQ(seenCounts, (std::set<size_t>{1, 2, 3}));
    EXPECT_EQ(seenSchools, (std::set<uint32_t>{1, 4, 16, 32}));
}

TEST(DMEncounterPolicy, PlansAreStableAcrossResetAndOtherEncounterGeneration)
{
    EncounterContext context;
    context.RunSeed = 123456789;
    context.EncounterId = 693;
    context.RoomRadius = 25;
    EncounterSettings settings;
    auto first = GenerateEncounterPlan(context, settings);
    context.EncounterId = 706;
    auto other = GenerateEncounterPlan(context, settings);
    context.EncounterId = 693;
    auto replay = GenerateEncounterPlan(context, settings);
    ASSERT_TRUE(first.IsValid());
    ASSERT_TRUE(replay.IsValid());
    EXPECT_NE(first.Seed, other.Seed);
    EXPECT_EQ(first.Seed, replay.Seed);
    ASSERT_EQ(first.Phases.size(), replay.Phases.size());
    for (size_t index = 0; index < first.Phases.size(); ++index)
    {
        EXPECT_EQ(first.Phases[index].EnterBelowPercent, replay.Phases[index].EnterBelowPercent);
        EXPECT_EQ(first.Phases[index].SchoolMask, replay.Phases[index].SchoolMask);
        EXPECT_EQ(first.Phases[index].Mechanics, replay.Phases[index].Mechanics);
    }
}

TEST(DMEncounterPolicy, InvalidSettingsAndInsufficientRuntimePoolsFailClosed)
{
    EncounterSettings settings;
    settings.MinimumThresholdGap = 71;
    EXPECT_FALSE(ValidateEncounterSettings(settings).empty());
    settings.MinimumThresholdGap = 20;
    settings.MaximumPhases = 4;
    EXPECT_FALSE(ValidateEncounterSettings(settings).empty());
    settings.MaximumPhases = 3;
    settings.MinimumActionGapMs = 0;
    EXPECT_FALSE(ValidateEncounterSettings(settings).empty());
    settings.MinimumActionGapMs = 2500;
    EncounterContext context;
    context.AvailableMechanics = {Mechanic::Frostbolt};
    EXPECT_FALSE(GenerateEncounterPlan(context, settings).IsValid());
    context.AvailableMechanics.clear();
    context.RoomRadius = 0;
    EXPECT_FALSE(GenerateEncounterPlan(context, settings).IsValid());
    context.RoomRadius = 12;
    context.Difficulty = static_cast<Tier>(255);
    EXPECT_FALSE(GenerateEncounterPlan(context, settings).IsValid());
    context.Difficulty = Tier::Normal;
    context.RunMode = static_cast<Mode>(255);
    EXPECT_FALSE(GenerateEncounterPlan(context, settings).IsValid());
}

TEST(DMEncounterPolicy, BurstHealingAndDeathNeverRewindOrAvalanchePhases)
{
    EncounterPlan plan;
    plan.EncounterId = 42;
    plan.Phases = {{100, 4, {Mechanic::Firebomb, Mechanic::Cleave}},
        {70, 16, {Mechanic::Frostbolt, Mechanic::MortalStrike}},
        {30, 32, {Mechanic::PhantomBlast, Mechanic::Cleave}}};
    EncounterSettings settings;
    EncounterTimeline timeline(plan, settings);
    timeline.Start(10000);
    EXPECT_FALSE(timeline.Next(12999, false, 0));
    ASSERT_TRUE(timeline.Next(13000, false, 0));
    EXPECT_FALSE(timeline.Next(13000, false, 0));
    EXPECT_TRUE(timeline.Advance(29, true, 14000));
    EXPECT_EQ(timeline.PhaseIndex(), 2u);
    EXPECT_FALSE(timeline.Next(16999, false, 0));
    EXPECT_TRUE(timeline.Next(17000, false, 0));
    EXPECT_FALSE(timeline.Advance(95, true, 18000));
    EXPECT_EQ(timeline.PhaseIndex(), 2u);
    EXPECT_FALSE(timeline.Advance(0, false, 19000));
    EXPECT_FALSE(timeline.IsActive());
    EXPECT_FALSE(timeline.Next(99000, false, 0));
    timeline.Reset();
    EXPECT_EQ(timeline.PhaseIndex(), 0u);
    EXPECT_EQ(timeline.Plan().Phases[1].EnterBelowPercent, 70);
}

TEST(DMEncounterPolicy, ExactHpBoundaryTransitionsAndCastingDefersActions)
{
    EncounterPlan plan;
    plan.Phases = {{100, 4, {Mechanic::Firebomb, Mechanic::Cleave}}, {50, 16, {Mechanic::Frostbolt, Mechanic::Cleave}}};
    EncounterTimeline timeline(plan, {});
    timeline.Start(0);
    EXPECT_FALSE(timeline.Advance(50.01f, true, 1000));
    EXPECT_TRUE(timeline.Advance(50, true, 1000));
    EXPECT_FALSE(timeline.Next(4000, true, 0));
    EXPECT_TRUE(timeline.Next(4000, false, 0));
    EXPECT_FALSE(timeline.Next(4001, false, 0));
}

TEST(DMEncounterPolicy, HazardBudgetDefersGroundCastsWithoutBlockingOtherAbilities)
{
    EncounterPlan plan;
    plan.Phases = {{100, 4, {Mechanic::RainOfFire, Mechanic::Cleave}}};
    EncounterTimeline timeline(plan, {});
    timeline.Start(0);
    EXPECT_FALSE(timeline.Next(3000, false, 1));
    auto attack = timeline.Next(6000, false, 1);
    ASSERT_TRUE(attack);
    EXPECT_EQ(*attack, Mechanic::Cleave);
    auto ground = timeline.Next(9000, false, 0);
    ASSERT_TRUE(ground);
    EXPECT_EQ(*ground, Mechanic::RainOfFire);
    EXPECT_FALSE(timeline.Next(9000, false, 0));
}

TEST(DMEncounterPolicy, ControlNeverCombinesWithMovementAndDependencyRootsStayExcluded)
{
    EXPECT_FALSE(MechanicsCompatible(GetMechanic(Mechanic::IceNova), GetMechanic(Mechanic::RainOfFire)));
    EXPECT_FALSE(MechanicsCompatible(GetMechanic(Mechanic::FrostNova), GetMechanic(Mechanic::FlameBreath)));
    EXPECT_TRUE(MechanicsCompatible(GetMechanic(Mechanic::IceNova), GetMechanic(Mechanic::Frostbolt)));
    EncounterContext arena;
    arena.Level = 80;
    arena.Participants = 5;
    arena.AvailableMechanics = {Mechanic::RainOfFire};
    arena.RoomRadius = 8;
    EXPECT_FALSE(MechanicAllowed(GetMechanic(Mechanic::RainOfFire), arena));
    arena.RoomRadius = 9;
    EXPECT_TRUE(MechanicAllowed(GetMechanic(Mechanic::RainOfFire), arena));
    EncounterContext solo;
    for (Mechanic mechanic : {Mechanic::FrostBlast, Mechanic::WailingSouls, Mechanic::DarkMatter, Mechanic::SharedSuffering})
        EXPECT_FALSE(MechanicAllowed(GetMechanic(mechanic), solo));

    ASSERT_EQ(EncounterMechanics().size(), 33u);
    std::set<uint32_t> roots;
    for (auto const& definition : EncounterMechanics())
    {
        EXPECT_TRUE(roots.insert(definition.RootSpell).second);
        EXPECT_STRNE(definition.Source, "");
        EXPECT_STRNE(definition.Restriction, "");
        if (definition.Ported)
        {
            EXPECT_NE(definition.Scaling, MechanicScaling::AdapterRequired);
        }
    }
}
