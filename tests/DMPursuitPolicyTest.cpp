/* mod-dungeon-master — Pursuit and route-clearance regressions, AGPL v3 */
#include "DMPursuitPolicy.h"

#include <gtest/gtest.h>
#include <limits>

using namespace DungeonMaster::Expedition;

namespace
{
PursuitTargetFacts Eligible(float distance)
{
    return {true, true, true, true, true, true, true, false, true, distance};
}
}

TEST(DMPursuitPolicy, AcquiresAtThirtyYardsButNeverBeyondTheConfiguredBoundary)
{
    PursuitSettings settings;
    EXPECT_TRUE(CanAcquirePursuitTarget(Eligible(30), settings));
    EXPECT_FALSE(CanAcquirePursuitTarget(Eligible(30.001f), settings));
    settings.AcquisitionRadius = 12;
    EXPECT_TRUE(CanAcquirePursuitTarget(Eligible(12), settings));
    EXPECT_FALSE(CanAcquirePursuitTarget(Eligible(12.001f), settings));
    EXPECT_FALSE(CanAcquirePursuitTarget(Eligible(std::numeric_limits<float>::quiet_NaN()), settings));
    EXPECT_FALSE(CanAcquirePursuitTarget(Eligible(-1), settings));
}

TEST(DMPursuitPolicy, RetainsEligibleThreatBeyondBothOldRangesWithoutCurrentLineOfSight)
{
    auto target = Eligible(2000);
    target.LineOfSight = false;
    EXPECT_TRUE(CanRetainPursuitTarget(target));
    EXPECT_FALSE(CanAcquirePursuitTarget(target, {}));
}

TEST(DMPursuitPolicy, SharedEligibilityRejectsUnauthorizedDeadHiddenOrUnattackableTargets)
{
    for (auto member : {&PursuitTargetFacts::OwnedActiveRun, &PursuitTargetFacts::SameMapInstance,
        &PursuitTargetFacts::ParticipantOrControlled, &PursuitTargetFacts::Alive,
        &PursuitTargetFacts::Attackable, &PursuitTargetFacts::Detectable, &PursuitTargetFacts::SamePhase})
    {
        auto target = Eligible(5);
        target.*member = false;
        EXPECT_FALSE(CanAcquirePursuitTarget(target, {}));
        EXPECT_FALSE(CanRetainPursuitTarget(target));
    }
    auto gm = Eligible(5);
    gm.GameMaster = true;
    EXPECT_FALSE(CanAcquirePursuitTarget(gm, {}));
    EXPECT_FALSE(CanRetainPursuitTarget(gm));
    auto wall = Eligible(5);
    wall.LineOfSight = false;
    EXPECT_FALSE(CanAcquirePursuitTarget(wall, {}));
}

TEST(DMPursuitPolicy, PendingGroundAndRandomTargetWarningsCanFollowWhileFixedOrActualCastsStop)
{
    EXPECT_FALSE(PausePursuitForCast(false, false));
    EXPECT_TRUE(PausePursuitForCast(true, false));
    EXPECT_TRUE(PausePursuitForCast(false, true));
    EXPECT_TRUE(PausePursuitForCast(true, true));
}

TEST(DMPursuitPolicy, TravelShrinkFitsTheMostRestrictiveMeasuredCeilingOrDoor)
{
    auto ceiling = FitTravelBody(8, 2, 2, {{4.15f, 20, 0, true}, {10, 20, 0, true}}, {});
    ASSERT_TRUE(ceiling.Fits());
    EXPECT_NEAR(ceiling.Scale, 1, .00001f);
    auto door = FitTravelBody(8, 2, 2, {{20, 1.15f, 0, true}, {20, 5, 0, true}}, {});
    ASSERT_TRUE(door.Fits());
    EXPECT_NEAR(door.Scale, 1, .00001f);
}

TEST(DMPursuitPolicy, WideRoomsNeverIncreaseTheCurrentTravelScale)
{
    auto fit = FitTravelBody(2, .4f, .8f, {{100, 100, 0, true}}, {});
    ASSERT_TRUE(fit.Fits());
    EXPECT_FLOAT_EQ(fit.Scale, .8f);
}

TEST(DMPursuitPolicy, AlreadyTinyActorsFitWithoutAnArtificialHalfYardRoomLeash)
{
    auto fit = FitTravelBody(.4f, .1f, .02f, {{2, .3f, 0, true}}, {});
    ASSERT_TRUE(fit.Fits());
    EXPECT_FLOAT_EQ(fit.Scale, .02f);
    EXPECT_FALSE(FitTravelBody(.4f, .1f, .02f, {{.4f, .3f, 0, true}}, {}).Fits());
}

TEST(DMPursuitPolicy, InvalidFloorOrMissingClearanceNeverPermitsForcedMovement)
{
    EXPECT_FALSE(FitTravelBody(2, .4f, 1, {}, {}).Fits());
    EXPECT_FALSE(FitTravelBody(2, .4f, 1, {{20, 20, 0, false}}, {}).Fits());
    EXPECT_FALSE(FitTravelBody(2, .4f, 1, {{20, 20, 3, true}}, {}).Fits());
    EXPECT_FALSE(FitTravelBody(2, .4f, 1, {{20, .1f, 0, true}}, {}).Fits());
    EXPECT_FALSE(FitTravelBody(2, .4f, 1,
        {{std::numeric_limits<float>::quiet_NaN(), 20, 0, true}}, {}).Fits());
}

TEST(DMPursuitPolicy, ShrinkFloorRejectsAnUnusableBodyRatherThanClippingThroughASealedRoute)
{
    EXPECT_FALSE(FitTravelBody(8, 2, 1, {{.6f, .6f, 0, true}}, {}).Fits());
    PursuitSettings settings;
    settings.MinimumTravelScale = .2f;
    EXPECT_FALSE(FitTravelBody(20, 2, 1, {{2.15f, 20, 0, true}}, settings).Fits());
}

TEST(DMPursuitPolicy, NoPathGraceStartsAtZeroAndRepeatedFailuresDoNotExtendTheDeadline)
{
    PursuitFailureWindow window;
    window.Observe(false, 0);
    EXPECT_FALSE(window.Expired(9999, 10000));
    window.Observe(false, 9999);
    EXPECT_TRUE(window.Expired(10000, 10000));
    window.Observe(true, 10001);
    EXPECT_FALSE(window.Blocked());
    EXPECT_FALSE(window.Expired(50000, 10000));
    window.Observe(false, 60000);
    EXPECT_FALSE(window.Expired(59999, 10000));
    EXPECT_FALSE(window.Expired(69999, 10000));
    EXPECT_TRUE(window.Expired(70000, 10000));
}

TEST(DMPursuitPolicy, AreaMechanicsReserveEscapeSpaceAndSkipUnsafeCorridors)
{
    EXPECT_FLOAT_EQ(FitMechanicRadius(8, 20), 8);
    EXPECT_FLOAT_EQ(FitMechanicRadius(8, 7), 4.5f);
    EXPECT_FLOAT_EQ(FitMechanicRadius(8, 4.5f), 2);
    EXPECT_FLOAT_EQ(FitMechanicRadius(8, 4.49f), 0);
    EXPECT_FLOAT_EQ(FitMechanicRadius(8, std::numeric_limits<float>::infinity()), 0);
}

TEST(DMPursuitPolicy, FearOrCastingPausesTheNoPathClockWithoutDiscardingPreviousBlockedTime)
{
    PursuitFailureWindow window;
    window.Observe(false, 0);
    window.Pause(9000);
    window.Pause(15000); // Repeated controlled ticks must not move the pause's starting time.
    EXPECT_TRUE(window.Paused());
    EXPECT_FALSE(window.Expired(19000, 10000));
    window.Observe(false, 19000);
    EXPECT_FALSE(window.Paused());
    EXPECT_FALSE(window.Expired(19999, 10000));
    EXPECT_TRUE(window.Expired(20000, 10000));
    window.Observe(true, 20001);
    EXPECT_FALSE(window.Blocked());
    window.Pause(20002); // A healthy route must not gain a new failure merely because casting starts.
    EXPECT_FALSE(window.Paused());
    EXPECT_FALSE(window.Expired(90000, 10000));
}

TEST(DMPursuitPolicy, ConfigurationRejectsUnboundedIntervalsAndNonfiniteDimensions)
{
    EXPECT_TRUE(ValidPursuitSettings({}));
    for (auto member : {&PursuitSettings::ScanIntervalMs, &PursuitSettings::RepathIntervalMs,
        &PursuitSettings::NoPathGraceMs})
    {
        PursuitSettings settings;
        settings.*member = std::numeric_limits<uint32_t>::max();
        EXPECT_FALSE(ValidPursuitSettings(settings));
        settings.*member = 0;
        EXPECT_FALSE(ValidPursuitSettings(settings));
    }
    for (auto member : {&PursuitSettings::AcquisitionRadius, &PursuitSettings::SegmentLength,
        &PursuitSettings::SampleSpacing, &PursuitSettings::ClearanceMargin,
        &PursuitSettings::MinimumTravelScale, &PursuitSettings::MinimumBodyHeight})
    {
        PursuitSettings settings;
        settings.*member = std::numeric_limits<float>::quiet_NaN();
        EXPECT_FALSE(ValidPursuitSettings(settings));
        settings.*member = std::numeric_limits<float>::max();
        EXPECT_FALSE(ValidPursuitSettings(settings));
    }
}

TEST(DMPursuitPolicy, SampleSpacingIncludesBothBoundsButRejectsTinyOrNonfiniteValues)
{
    PursuitSettings settings;
    for (float spacing : {.1f, .5f})
    {
        settings.SampleSpacing = spacing;
        EXPECT_TRUE(ValidPursuitSettings(settings)) << spacing;
    }
    for (float spacing : {0.0f, .09999f, .50001f, std::numeric_limits<float>::denorm_min(),
        std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
    {
        settings.SampleSpacing = spacing;
        EXPECT_FALSE(ValidPursuitSettings(settings)) << spacing;
    }
}
