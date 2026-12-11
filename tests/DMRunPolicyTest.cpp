/* mod-dungeon-master — Run policy regressions, AGPL v3 */
#include "DMRunPolicy.h"
#include <gtest/gtest.h>

using namespace DungeonMaster::Expedition;
TEST(DMRunPolicy, OwnershipRequiresRunMapAndInstance)
{
    ActorIdentity actor{17, 36, 90, 1, 0, ActorRole::Trash};
    EXPECT_TRUE(Owns(actor, 17, 36, 90));
    EXPECT_FALSE(Owns(actor, 18, 36, 90));
    EXPECT_FALSE(Owns(actor, 17, 33, 90));
    EXPECT_FALSE(Owns(actor, 17, 36, 91));
    EXPECT_FALSE(Owns(actor, 17, 36, 0));
}
TEST(DMRunPolicy, UnloadedObjectNeverAwardsDeath)
{
    ActorLife state = ActorLife::Unloaded;
    EXPECT_FALSE(ConfirmActorDeath(state, false, true));
    EXPECT_EQ(state, ActorLife::Unloaded);
    EXPECT_FALSE(ConfirmActorDeath(state, true, false));
    EXPECT_TRUE(ConfirmActorDeath(state, true, true));
    EXPECT_EQ(state, ActorLife::DeadConfirmed);
    EXPECT_FALSE(ConfirmActorDeath(state, true, true));
}
TEST(DMRunPolicy, DespawnAndPlannedActorsCannotBecomeKills)
{
    for (ActorLife state : {ActorLife::Planned, ActorLife::Despawned, ActorLife::Cleanup})
        EXPECT_FALSE(ConfirmActorDeath(state, true, true));

    EXPECT_FALSE(Rewardable(ActorRole::Add));
    EXPECT_FALSE(Rewardable(ActorRole::Environment));
    EXPECT_TRUE(Rewardable(ActorRole::Boss));
}
TEST(DMRunPolicy, GlobalMinimumCannotBeBypassedByGroupAverage)
{
    Snapshot snapshot = Summarize({{80, 250}, {9, 0}});
    EXPECT_FALSE(AdmissionFailure(10, snapshot).empty());
    EXPECT_TRUE(AdmissionFailure(9, snapshot).empty());
    EXPECT_FALSE(AdmissionFailure(0, snapshot).empty());
    EXPECT_FALSE(AdmissionFailure(81, snapshot).empty());
}
TEST(DMRunPolicy, EmblemsRequireEffectiveAndRecipientLevels)
{
    EmblemRule rule;
    EXPECT_EQ(EmblemCount(rule, 79, 80, false, false), 0u);
    EXPECT_EQ(EmblemCount(rule, 80, 79, false, false), 0u);
    EXPECT_EQ(EmblemCount(rule, 80, 80, false, false), 1u);
    EXPECT_EQ(EmblemCount(rule, 80, 80, false, true), 2u);
    EXPECT_EQ(EmblemCount(rule, 80, 80, true, true), 0u);
    rule.BotRecipients = true;
    EXPECT_EQ(EmblemCount(rule, 80, 80, true, true), 2u);
    rule.Enabled = false;
    EXPECT_EQ(EmblemCount(rule, 80, 80, false, true), 0u);
}
TEST(DMRunPolicy, DailyCapHandlesBoundaryAndUnlimitedWithoutOverflow)
{
    EXPECT_EQ(ApplyDailyCap(2, 9, 10), 1u);
    EXPECT_EQ(ApplyDailyCap(2, 10, 10), 0u);
    EXPECT_EQ(ApplyDailyCap(2, 11, 10), 0u);
    EXPECT_EQ(ApplyDailyCap(2, UINT32_MAX, 0), 2u);
}

TEST(DMRunPolicy, EmblemDefaultsKeepPartyAndRaidCurrenciesSeparate)
{
    EXPECT_EQ(DefaultEmblemRule(Mode::Party).Item, 47241u);
    EXPECT_EQ(DefaultEmblemRule(Mode::Raid10).Item, 49426u);
    EXPECT_EQ(DefaultEmblemRule(Mode::Raid25).Item, 49426u);
    EXPECT_FALSE(DefaultEmblemRule(Mode(255)).Enabled);
}

TEST(DMRunPolicy, LegacyTerminalRewardsPreserveTierThresholdsAndBoundGold)
{
    auto early = LegacyEndRewards(1, 80);
    EXPECT_EQ(early.Gold, 40000u);
    EXPECT_EQ(early.RareItems, 1);
    EXPECT_EQ(early.EpicItems, 0);
    EXPECT_EQ(LegacyEndRewards(3, 80).UncommonItems, 1);
    EXPECT_EQ(LegacyEndRewards(5, 80).RareItems, 2);
    EXPECT_EQ(LegacyEndRewards(7, 80).EpicItems, 1);
    EXPECT_EQ(LegacyEndRewards(7, 80).BonusEpicChance, 0u);
    EXPECT_EQ(LegacyEndRewards(9, 80).RareItems, 3);
    EXPECT_EQ(LegacyEndRewards(9, 80).BonusEpicChance, 25u);
    EXPECT_EQ(LegacyEndRewards(UINT32_MAX, 80).Gold, 100000000u);
    EXPECT_EQ(LegacyEndRewards(0, 80).RareItems, 0);
    EXPECT_EQ(LegacyEndRewards(1, 81).Gold, 0u);
}
TEST(DMRunPolicy, LegacyFloorGrowthIsFiniteAndPreservesLinearExponentialBoundary)
{
    EXPECT_FLOAT_EQ(LegacyFloorScale(1, .1f, 5, 1.15f), 1);
    EXPECT_NEAR(LegacyFloorScale(5, .1f, 5, 1.15f), 1.4f, .00001f);
    EXPECT_NEAR(LegacyFloorScale(6, .1f, 5, 1.15f), 1.515f, .00001f);
    EXPECT_FLOAT_EQ(LegacyFloorScale(UINT32_MAX, 0, 5, 3), 1);
    EXPECT_FLOAT_EQ(LegacyFloorScale(UINT32_MAX, 10, 5, 3), 1000000);
    EXPECT_FLOAT_EQ(LegacyFloorScale(100, -1, 5, 1.15f), 1);
    EXPECT_FLOAT_EQ(LegacyFloorScale(6, .1f, 0, 1.15f), 1);
}

TEST(DMRunPolicy, OnlyPresentEligibleHumanKeepsPrivateFloorAlive)
{
    ParticipantPresence human{36, 91, true, false, true};
    ParticipantPresence bot{36, 90, true, true, true};
    EXPECT_FALSE(KeepsRunPresent(human, 36, 90)); // Same map, different native/private instance.
    EXPECT_FALSE(KeepsRunPresent(bot, 36, 90));
    EXPECT_FALSE(EmptyRunExpired(1899, 1000, 900));
    EXPECT_TRUE(EmptyRunExpired(1900, 1000, 900));

    human.Instance = 90;
    EXPECT_TRUE(KeepsRunPresent(human, 36, 90));
    human.ReturnAllowed = false; // Rapid leave/reinvite does not restore eligibility.
    EXPECT_FALSE(KeepsRunPresent(human, 36, 90));
    human.ReturnAllowed = true;
    human.Online = false;
    EXPECT_FALSE(KeepsRunPresent(human, 36, 90));
}
TEST(DMRunPolicy, UnconfirmedCompletionCannotAdvanceRoguelikeFloor)
{
    EXPECT_FALSE(CanAdvanceFloor(true, false, 1));
    EXPECT_FALSE(CanAdvanceFloor(true, false, 0));
    EXPECT_FALSE(CanAdvanceFloor(true, true, 1));
    EXPECT_FALSE(CanAdvanceFloor(false, true, 0));
    EXPECT_TRUE(CanAdvanceFloor(true, true, 0));
}
TEST(DMRunPolicy, GeneratedLowLevelBossKeepsNormalizedSpellBudget)
{
    float const normalizedMelee = 200;
    float const mechanicMultiplier = 1.5f;
    for (uint8_t effectiveLevel : {25, 60, 80})
    {
        float adjustment = SpellTemplateAdjustment(true, effectiveLevel, 83, 20, 200, .5f);
        EXPECT_FLOAT_EQ(normalizedMelee * mechanicMultiplier * adjustment, 300);
    }
    // Legacy native-DBC adjustment remains available for an unported native-budget source.
    EXPECT_FLOAT_EQ(SpellTemplateAdjustment(false, 25, 83, 20, 200, .5f), .05f);
    EXPECT_FLOAT_EQ(SpellTemplateAdjustment(false, 80, 80, 20, 200, .5f), 1);
}

TEST(DMRunPolicy, FailedEarlierBossCommitBlocksLaterCompletionButNotOtherRuns)
{
    EncounterCommitOrder order;
    EXPECT_TRUE(order.Enqueue(11, 1));
    EXPECT_TRUE(order.Enqueue(11, 2));
    EXPECT_FALSE(order.Enqueue(11, 1));
    EXPECT_TRUE(order.Enqueue(22, 7));
    EXPECT_TRUE(order.Start(11, 1));
    EXPECT_FALSE(order.Start(11, 2));
    EXPECT_TRUE(order.Start(22, 7));
    EXPECT_FALSE(order.Finish(11, 2, true));
    EXPECT_TRUE(order.Finish(11, 1, false)); // Rollback: first boss remains the head.
    EXPECT_FALSE(order.Start(11, 2));
    EXPECT_TRUE(order.Start(11, 1));
    EXPECT_TRUE(order.Finish(22, 7, true));
    EXPECT_TRUE(order.Finish(11, 1, true));
    EXPECT_TRUE(order.Start(11, 2));
    EXPECT_TRUE(order.Finish(11, 2, true));
    EXPECT_FALSE(order.Finish(11, 2, true));
}
