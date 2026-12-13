/* mod-dungeon-master — Run policy regressions, AGPL v3 */
#include "DMRunPolicy.h"
#include "DMMapProfile.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <limits>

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

TEST(DMRunPolicy, BossTemplateFallbackIsSeededUniqueBoundedAndUsesFreshClassBudgets)
{
    auto order = BossTemplateOrder({639, 642, 642, 0}, 642, 123456, 164);
    EXPECT_EQ(order, (std::vector<uint32_t>{642, 639}));
    EXPECT_EQ(order, BossTemplateOrder({642, 639}, 642, 123456, 164));
    std::vector<uint32_t> attempts;
    ActorBudget finalBudget;
    uint32_t selected = FirstPreparedBossTemplate(order, [&](uint32_t entry)
    {
        attempts.push_back(entry);
        // Independent source-class fixtures ensure an alternative cannot inherit the first budget.
        ActorBaseStats base = entry == 642 ? ActorBaseStats{true, 1000, 10, 140, 500}
            : ActorBaseStats{true, 500, 20, 28, 200};
        auto budget = BuildActorBudget(80, base, 4, .75f, 1.25f);
        float height = entry == 642 ? 4.8312888f : 2.5558729f;
        float width = entry == 642 ? 9.2175404f : 1.9033194f;
        auto geometry = FindArenaEnvelope(height, width, 1, 1, 1.7692f, true, .5f, .5f, [](float)
        {
            // Actual Smite plank: the broad Shredder is unsafe, while VanCleef's visual fits.
            return std::vector<GeometrySample>(33, {30, 3.9246218f, 0, true});
        });
        if (!budget.Valid || !geometry.Fits())
            return false;

        finalBudget = budget;
        return true;
    });
    EXPECT_EQ(attempts, order);
    EXPECT_EQ(selected, 639u);
    ASSERT_TRUE(finalBudget.Valid);
    EXPECT_EQ(finalBudget.Health, 2000u);
    EXPECT_FLOAT_EQ(finalBudget.DamageMinimum, 33);
    EXPECT_NEAR(finalBudget.DamageMaximum, 37.95f, .00001f);
    EXPECT_EQ(finalBudget.Armor, 250u);
}

TEST(DMRunPolicy, UnfitBossPoolRemainsClosedAndCandidateAttemptsHaveAHardLimit)
{
    uint32_t calls = 0;
    auto unavailable = BossTemplateOrder({642, 642, 0}, 642, 44, 164);
    EXPECT_EQ(FirstPreparedBossTemplate(unavailable, [&](uint32_t)
    {
        ++calls;
        auto fit = FindArenaEnvelope(4.8312888f, 9.2175404f, 1, 1, 1.7692f, true, .5f, .5f, [](float)
        {
            return std::vector<GeometrySample>(33, {30, 3.9246218f, 0, true});
        });
        return fit.Fits();
    }), 0u);
    EXPECT_EQ(calls, 1u);
    EXPECT_TRUE(BossTemplateOrder({639}, 642, 44, 164).empty());
    EXPECT_TRUE(BossTemplateOrder({642}, 642, 44, 164, 0).empty());
    std::vector<uint32_t> large;
    for (uint32_t entry = 1; entry <= 100; ++entry)
        large.push_back(entry);

    auto bounded = BossTemplateOrder(large, 42, 44, 164, 100);
    ASSERT_EQ(bounded.size(), 8u);
    EXPECT_EQ(bounded.front(), 42u);
    EXPECT_EQ(std::set<uint32_t>(bounded.begin(), bounded.end()).size(), bounded.size());
    EXPECT_EQ(bounded, BossTemplateOrder(large, 42, 44, 164, 100));
    EXPECT_NE(bounded, BossTemplateOrder(large, 42, 44, 165, 100));
    calls = 0;
    EXPECT_EQ(FirstPreparedBossTemplate(large, [&](uint32_t) { ++calls; return false; }), 0u);
    EXPECT_EQ(calls, 8u);
}

TEST(DMRunPolicy, ActorBudgetPreservesLevelFallbackAndRejectsNonFiniteTemplateData)
{
    ActorBaseStats warrior{true, 1000, 10, 140, 500};
    auto budget = BuildActorBudget(80, warrior, 4, .75f, 1.25f);
    ASSERT_TRUE(budget.Valid);
    EXPECT_EQ(budget.Health, 4000u);
    EXPECT_FLOAT_EQ(budget.DamageMinimum, 30);
    EXPECT_FLOAT_EQ(budget.DamageMaximum, 34.5f);
    EXPECT_EQ(budget.Armor, 625u);
    auto fallback = BuildActorBudget(10, {}, 2, 3);
    ASSERT_TRUE(fallback.Valid);
    EXPECT_EQ(fallback.Health, 2000u);
    EXPECT_FLOAT_EQ(fallback.DamageMinimum, 30);
    EXPECT_EQ(fallback.Armor, 0u);
    EXPECT_FALSE(BuildActorBudget(0, warrior, 1, 1).Valid);
    EXPECT_FALSE(BuildActorBudget(80, warrior, 0, 1).Valid);
    EXPECT_FALSE(BuildActorBudget(80, warrior, 1, 1, -1).Valid);
    warrior.Damage = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FALSE(BuildActorBudget(80, warrior, 1, 1).Valid);
}

TEST(DMRunPolicy, SourceBossRosterIncludesEventAndResearchOnlyRaidSourcesWithoutDestinationRestrictions)
{
    auto roster = BossSourceRoster();
    EXPECT_GT(roster.size(), 200u);
    std::set<std::pair<uint32_t, uint32_t>> unique(roster.begin(), roster.end());
    EXPECT_EQ(unique.size(), roster.size());
    for (auto source : {std::pair{36u, 639u}, std::pair{36u, 643u}, std::pair{533u, 15990u},
        std::pair{631u, 36597u}, std::pair{658u, 36658u}})
        EXPECT_NE(std::find(roster.begin(), roster.end(), source), roster.end());

    for (auto const& profile : MapProfiles())
    {
        if (profile.Status == MapSupport::Excluded)
        {
            EXPECT_FALSE(std::any_of(roster.begin(), roster.end(), [&](auto const& source)
            {
                return source.first == profile.MapId;
            }));
        }
    }
}

TEST(DMRunPolicy, FullTrashPopulationCannotConsumeRequiredBossSlots)
{
    uint32_t active = 0;
    uint32_t pending = 7;
    while (ActorActivationAllowed(false, 40, active, pending))
        ++active;

    EXPECT_EQ(active, 33u);
    EXPECT_FALSE(ActorActivationAllowed(false, 40, active, pending));
    for (uint32_t boss = 0; boss < 7; ++boss)
    {
        ASSERT_TRUE(ActorActivationAllowed(true, 40, active, pending));
        ++active;
        --pending;
    }
    EXPECT_EQ(active, 40u);
    EXPECT_EQ(pending, 0u);
    EXPECT_FALSE(ActorActivationAllowed(true, 40, active, pending));
    EXPECT_FALSE(ActorActivationAllowed(false, 40, active, pending));
    // Killing one guardian frees its real slot; no combat or damaged trash needs eviction.
    --active;
    EXPECT_TRUE(ActorActivationAllowed(false, 40, active, pending));
    EXPECT_FALSE(ActorActivationAllowed(false, 10, 0, 15));
    EXPECT_TRUE(ActorActivationAllowed(true, 10, 0, 15));
    EXPECT_FALSE(ActorActivationAllowed(true, 0, 0, 0));
}

TEST(DMRunPolicy, DeferredSummonRechecksFactoryClaimsWithoutAdoptingUnownedNativeActors)
{
    DeferredSummon summon;
    summon.Private = true;
    summon.Run = 19;
    summon.Map = 36;
    summon.Instance = 7;
    EXPECT_EQ(ClassifyDeferredSummon(summon), SummonDisposition::Quarantine);
    // OnAddWorld happened before the generated factory registered this actor.
    summon.Identity = {19, 36, 7, 42, 0, ActorRole::Add};
    EXPECT_EQ(ClassifyDeferredSummon(summon), SummonDisposition::Owned);
    summon.Identity.Run = 18;
    EXPECT_EQ(ClassifyDeferredSummon(summon), SummonDisposition::Quarantine);
    summon.Identity.Run = 19;
    summon.Identity.Instance = 8;
    EXPECT_EQ(ClassifyDeferredSummon(summon), SummonDisposition::Quarantine);
    summon.Identity = {};
    summon.VisualHelper = true; // Registry proof applies to expedition and roguelike alike.
    EXPECT_EQ(ClassifyDeferredSummon(summon), SummonDisposition::Visual);
    summon.VisualHelper = false;
    summon.ReviewedEnvironment = true;
    EXPECT_EQ(ClassifyDeferredSummon(summon), SummonDisposition::Environment);
    summon.ReviewedEnvironment = false;
    summon.PlayerControlled = true;
    EXPECT_EQ(ClassifyDeferredSummon(summon), SummonDisposition::External);
    summon.PlayerControlled = false;
    summon.Private = false;
    EXPECT_EQ(ClassifyDeferredSummon(summon), SummonDisposition::External);
    summon.Private = true;
    summon.Run = 0;
    summon.VisualHelper = summon.ReviewedEnvironment = true;
    EXPECT_EQ(ClassifyDeferredSummon(summon), SummonDisposition::Quarantine);
}
