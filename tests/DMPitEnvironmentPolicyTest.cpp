/* mod-dungeon-master — generated Pit of Saron environment policy, GPL-2.0-or-later */
#include "DMPitEnvironmentPolicy.h"

#include <gtest/gtest.h>

#include <limits>

using namespace DungeonMaster::Expedition;

namespace
{
PitEnvironmentScope const Scope{73, PitMapId, 42};

PitTunnelObservation ReadyTunnel()
{
    return {true, true, true, true, false, true, false, true};
}
}

TEST(DMPitEnvironment, NativeHelpersRequireExactGeneratedRunAndSummonerProof)
{
    EXPECT_TRUE(CanBindPitHelper(Scope, Scope, true, PitStalkerEntry, true, false, false));
    EXPECT_TRUE(CanBindPitHelper(Scope, Scope, true, PitIcicleEntry, false, false, true));
    EXPECT_FALSE(CanBindPitHelper(Scope, Scope, false, PitStalkerEntry, true, false, false));
    EXPECT_FALSE(CanBindPitHelper(Scope, Scope, true, PitStalkerEntry, false, false, false));
    EXPECT_FALSE(CanBindPitHelper(Scope, Scope, true, PitIcicleEntry, true, false, true));
    EXPECT_FALSE(CanBindPitHelper(Scope, Scope, true, PitIcicleEntry, false, false, false));
    EXPECT_FALSE(CanBindPitHelper(Scope, Scope, true, PitIcicleEntry, false, true, true));
    EXPECT_FALSE(CanBindPitHelper(Scope, Scope, true, 16129, true, false, true));
    for (PitEnvironmentScope invalid : {PitEnvironmentScope{0, 658, 42}, {74, 658, 42},
        {73, 657, 42}, {73, 658, 43}, {73, 658, 0}})
        EXPECT_FALSE(CanBindPitHelper(Scope, invalid, true, PitStalkerEntry, true, false, false));
}

TEST(DMPitEnvironment, BothPrerequisiteBossesAndAnEligibleEntranceCrossingAreRequired)
{
    auto ready = ReadyTunnel();
    EXPECT_EQ(AdvancePitTunnel(PitTunnelStage::Dormant, Scope, Scope, ready), PitTunnelStage::Active);
    for (bool PitTunnelObservation::* missing : {&PitTunnelObservation::GarfrostDone,
        &PitTunnelObservation::IckDone, &PitTunnelObservation::ParticipantAtEntrance,
        &PitTunnelObservation::ParticipantPresent})
    {
        auto denied = ready;
        denied.*missing = false;
        EXPECT_EQ(AdvancePitTunnel(PitTunnelStage::Dormant, Scope, Scope, denied), PitTunnelStage::Dormant);
    }
}

TEST(DMPitEnvironment, PrivateLegacyRunsUseTheirCapturedScopeWhileOrdinaryInstancesStayExcluded)
{
    // Legacy/roguelike sessions have no modern-expedition flag. Their captured
    // run scope and the private-instance registry provide the same authority.
    PitEnvironmentScope const legacyScope{91, PitMapId, 63};
    auto observed = ReadyTunnel();
    ASSERT_TRUE(observed.PrivateInstance);
    EXPECT_TRUE(CanBindPitHelper(legacyScope, legacyScope, observed.PrivateInstance,
        PitStalkerEntry, true, false, false));
    auto stage = AdvancePitTunnel(PitTunnelStage::Dormant, legacyScope, legacyScope, observed);
    EXPECT_EQ(stage, PitTunnelStage::Active);
    EXPECT_TRUE(CanRunPitHazard(stage, legacyScope, legacyScope, observed, true));

    observed.PrivateInstance = false;
    EXPECT_FALSE(CanBindPitHelper(legacyScope, legacyScope, observed.PrivateInstance,
        PitStalkerEntry, true, false, false));
    EXPECT_EQ(AdvancePitTunnel(stage, legacyScope, legacyScope, observed), PitTunnelStage::Finished);
    EXPECT_FALSE(CanRunPitHazard(stage, legacyScope, legacyScope, observed, true));

    observed.PrivateInstance = true;
    PitEnvironmentScope const differentRun{92, PitMapId, 63};
    EXPECT_FALSE(CanBindPitHelper(legacyScope, differentRun, observed.PrivateInstance,
        PitIcicleEntry, false, false, true));
    EXPECT_FALSE(CanRunPitHazard(stage, legacyScope, differentRun, observed, true));
}

TEST(DMPitEnvironment, ExitFinalBossAndTeardownStopTheHazardPermanently)
{
    auto ready = ReadyTunnel();
    for (bool PitTunnelObservation::* stop : {&PitTunnelObservation::ParticipantAtExit,
        &PitTunnelObservation::TyrannusDone})
    {
        auto stopped = ready;
        stopped.*stop = true;
        auto stage = AdvancePitTunnel(PitTunnelStage::Active, Scope, Scope, stopped);
        EXPECT_EQ(stage, PitTunnelStage::Finished);
        EXPECT_EQ(AdvancePitTunnel(stage, Scope, Scope, ready), PitTunnelStage::Finished);
        EXPECT_FALSE(CanRunPitHazard(stage, Scope, Scope, ready, true));
    }
    ready.RunActive = false;
    EXPECT_EQ(AdvancePitTunnel(PitTunnelStage::Active, Scope, Scope, ready), PitTunnelStage::Finished);
    EXPECT_FALSE(CanRunPitHazard(PitTunnelStage::Active, Scope, Scope, ready, true));
}

TEST(DMPitEnvironment, EmptyPresencePausesDamageWithoutRestartingTheTunnel)
{
    auto empty = ReadyTunnel();
    empty.ParticipantPresent = false;
    empty.ParticipantAtEntrance = false;
    auto stage = AdvancePitTunnel(PitTunnelStage::Active, Scope, Scope, empty);
    EXPECT_EQ(stage, PitTunnelStage::Active);
    EXPECT_FALSE(CanRunPitHazard(stage, Scope, Scope, empty, true));
    empty.ParticipantPresent = true;
    EXPECT_EQ(AdvancePitTunnel(stage, Scope, Scope, empty), PitTunnelStage::Active);
    EXPECT_TRUE(CanRunPitHazard(stage, Scope, Scope, empty, true));
}

TEST(DMPitEnvironment, StaleRunWrongInstanceUnregisteredAndOrdinaryMapsCannotDealDamage)
{
    auto ready = ReadyTunnel();
    EXPECT_TRUE(CanRunPitHazard(PitTunnelStage::Active, Scope, Scope, ready, true));
    EXPECT_FALSE(CanRunPitHazard(PitTunnelStage::Dormant, Scope, Scope, ready, true));
    EXPECT_FALSE(CanRunPitHazard(PitTunnelStage::Active, Scope, Scope, ready, false));
    for (PitEnvironmentScope foreign : {PitEnvironmentScope{74, 658, 42}, {73, 658, 43}, {73, 657, 42}})
    {
        EXPECT_FALSE(CanRunPitHazard(PitTunnelStage::Active, Scope, foreign, ready, true));
        EXPECT_EQ(AdvancePitTunnel(PitTunnelStage::Active, Scope, foreign, ready), PitTunnelStage::Finished);
    }
    ready.PrivateInstance = false;
    EXPECT_FALSE(CanRunPitHazard(PitTunnelStage::Active, Scope, Scope, ready, true));
    EXPECT_EQ(AdvancePitTunnel(PitTunnelStage::Active, Scope, Scope, ready), PitTunnelStage::Finished);
}

TEST(DMPitEnvironment, PublicWarningCoversNativeSevenYardsAndParticipantHitboxes)
{
    EXPECT_FLOAT_EQ(PitIcicleWarningRadius(0), 8.5f);
    EXPECT_FLOAT_EQ(PitIcicleWarningRadius(1.5f), 8.5f);
    EXPECT_FLOAT_EQ(PitIcicleWarningRadius(4.0f), 11.0f);
    EXPECT_FLOAT_EQ(PitIcicleWarningRadius(-1), 8.5f);
    EXPECT_FLOAT_EQ(PitIcicleWarningRadius(std::numeric_limits<float>::quiet_NaN()), 8.5f);
    EXPECT_FLOAT_EQ(PitIcicleWarningRadius(std::numeric_limits<float>::infinity()), 8.5f);
}
