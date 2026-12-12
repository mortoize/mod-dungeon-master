#include "DMExpeditionPolicy.h"
#include "DMMapProfile.h"

#include <cmath>
#include <gtest/gtest.h>
#include <limits>
#include <set>

using namespace DungeonMaster::Expedition;

TEST(DMExpeditionPolicyTest, ModesHaveIndependentCapacitiesAndRejectUnknownMode)
{
    EXPECT_EQ(Capacity(Mode::Party), 5u);
    EXPECT_EQ(Capacity(Mode::Raid10), 10u);
    EXPECT_EQ(Capacity(Mode::Raid25), 25u);
    EXPECT_EQ(Capacity(Mode(99)), 0u);
    EXPECT_FALSE(DefaultProfile(Mode(99), Tier::Normal).Enabled);
}

TEST(DMExpeditionPolicyTest, AverageEquipmentIsWeightedPerMemberAndRejectsInvalidData)
{
    auto snapshot = Summarize({{20, 10}, {40, 100}, {60, 10}});
    EXPECT_FLOAT_EQ(snapshot.AverageLevel, 40);
    EXPECT_FLOAT_EQ(snapshot.AverageItemLevel, 40);
    EXPECT_FLOAT_EQ(snapshot.MinimumItemLevel, 10);
    EXPECT_EQ(snapshot.MinimumLevel, 20);
    EXPECT_EQ(snapshot.MaximumLevel, 60);
    EXPECT_EQ(Summarize({}).Participants, 0u);
    EXPECT_EQ(Summarize({{0, 100}}).Participants, 0u);
    EXPECT_EQ(Summarize({{80, std::numeric_limits<float>::quiet_NaN()}}).Participants, 0u);
    EXPECT_EQ(Summarize({{81, 200}}).Participants, 0u);
}

TEST(DMExpeditionPolicyTest, LevelAndEquipmentGatesRequireEveryConfiguredCondition)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Heroic);
    profile.Entry.MinLevel = 80;
    profile.Entry.GearGate = GearGateMode::AbsoluteItemLevel;
    profile.Entry.MinAverageItemLevel = 213;
    profile.Entry.MinMemberItemLevel = 200;
    EXPECT_EQ(EntryFailure(profile, Summarize({{80, 200}, {80, 226}})), "");
    EXPECT_EQ(EntryFailure(profile, Summarize({{80, 200}, {80, 225}})),
        "Your group's average equipped item level is too low.");
    EXPECT_EQ(EntryFailure(profile, Summarize({{80, 199}, {80, 230}})),
        "A group member's equipped item level is too low.");
    EXPECT_EQ(EntryFailure(profile, Summarize({{79, 200}, {80, 226}})),
        "Your group does not meet this difficulty's level requirements.");
    EXPECT_EQ(EntryFailure(profile, Summarize({{80, 201}, {80, 227}})), "");
}

TEST(DMExpeditionPolicyTest, AverageLevelPolicyAndMaximumSpreadAreIndependent)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    profile.Entry.MinLevel = 20;
    profile.Entry.MaxLevelSpread = 79;
    auto group = Summarize({{10, 0}, {30, 0}});
    EXPECT_NE(EntryFailure(profile, group), "");
    profile.Entry.UseAverageLevel = true;
    EXPECT_EQ(EntryFailure(profile, group), "");
    profile.Entry.MaxLevelSpread = 19;
    EXPECT_EQ(EntryFailure(profile, group), "The level difference between group members is too large.");
    profile.Entry.MaxLevelSpread = 20;
    EXPECT_EQ(EntryFailure(profile, group), "");
    profile.Entry.MaxLevel = 29;
    EXPECT_NE(EntryFailure(profile, group), "");
}

TEST(DMExpeditionPolicyTest, RaidsRequireTheirConfiguredRosterAndNeverBecomeSoloBudget)
{
    auto profile = DefaultProfile(Mode::Raid25, Tier::Normal);
    auto solo = Summarize({{80, 240}});
    EXPECT_EQ(EntryFailure(profile, solo), "Your group does not meet this mode's player count.");
    profile.Entry.MinParticipants = 1;
    profile.GearReference = 0;
    profile.Scaling.Curve = GearCurve::Off;
    EXPECT_EQ(EntryFailure(profile, solo), "");
    EXPECT_FLOAT_EQ(HealthMultiplier(profile, solo), 11);
    EXPECT_NEAR(DamageMultiplier(profile, solo), 3.4f, 0.0001f);
    EXPECT_EQ(HealthMultiplier(profile, Summarize(std::vector<Member>(25, {80, 240}))),
        HealthMultiplier(profile, solo));
    EXPECT_NE(EntryFailure(profile, Summarize(std::vector<Member>(26, {80, 240}))), "");
}

TEST(DMExpeditionPolicyTest, InvalidProfilesFailClosedAndGearScalingIsBounded)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    profile.GearReference = 200;
    EXPECT_FLOAT_EQ(GearMultiplier(profile, Summarize({{80, 0}})), 0.9f);
    EXPECT_FLOAT_EQ(GearMultiplier(profile, Summarize({{80, 200}})), 1);
    EXPECT_FLOAT_EQ(GearMultiplier(profile, Summarize({{80, 400}})), 1.15f);
    profile.HealthMultiplier = std::numeric_limits<float>::infinity();
    EXPECT_FALSE(ValidateProfile(profile));
    EXPECT_EQ(EntryFailure(profile, Summarize({{80, 200}})), "This expedition profile is unavailable.");
    profile = DefaultProfile(Mode::Party, Tier::Normal);
    profile.LootMin = 250;
    profile.LootMax = 200;
    EXPECT_FALSE(ValidateProfile(profile));
    profile.LootMin = 187;
    profile.Entry.MinParticipants = 0;
    EXPECT_FALSE(ValidateProfile(profile));
}

TEST(DMExpeditionPolicyTest, LootBandsRespectExpansionBoundariesAndModeTierCaps)
{
    auto profile = DefaultProfile(Mode::Party, Tier::Normal);
    struct Case { uint8_t Level; uint16_t Maximum; };
    for (auto value : {Case{10, 18}, {60, 78}, {61, 84}, {69, 116}, {70, 130}, {79, 184}, {80, 200}})
        EXPECT_EQ(ResolveLootBand(profile, value.Level).Maximum, value.Maximum) << int(value.Level);

    auto raid = DefaultProfile(Mode::Raid25, Tier::Mythic);
    EXPECT_EQ(ResolveLootBand(raid, 80).Minimum, 251);
    EXPECT_EQ(ResolveLootBand(raid, 80).Maximum, 264);
    EXPECT_EQ(ResolveLootBand(raid, 40).Maximum, 66);
    EXPECT_EQ(ResolveLootBand(raid, 0).Maximum, 0);
}

TEST(DMExpeditionPolicyTest, EveryEquipmentItemMustFitLevelAndItemLevelIncludingZeroRequiredLevel)
{
    LootBand band{200, 219};
    EXPECT_TRUE(AllowsItem(band, 80, 80, 200));
    EXPECT_TRUE(AllowsItem(band, 80, 0, 219));
    EXPECT_FALSE(AllowsItem(band, 80, 80, 220));
    EXPECT_FALSE(AllowsItem(band, 80, 0, 220));
    EXPECT_FALSE(AllowsItem(band, 79, 80, 210));
    EXPECT_FALSE(AllowsItem(band, 80, 0, 199));
    EXPECT_FALSE(AllowsItem({}, 80, 0, 200));
}

TEST(DMExpeditionPolicyTest, SeededStreamsReproduceChoicesWithoutCouplingLootToContent)
{
    RandomStream content(123, 1), replay(123, 1), loot(123, 2), independentLoot(123, 2);
    std::set<uint32_t> distinct;
    for (uint32_t i = 0; i < 100; ++i)
    {
        uint32_t choice = content.Next(1000);
        EXPECT_EQ(choice, replay.Next(1000));
        EXPECT_LT(choice, 1000u);
        distinct.insert(choice);
        EXPECT_EQ(loot.Next(1000), independentLoot.Next(1000));
        content.Next(0);
        replay.Next(0);
    }
    EXPECT_GT(distinct.size(), 80u);
}

TEST(DMExpeditionPolicyTest, BossProfilesVaryButRespectRoomLevelAndPartyConstraints)
{
    std::set<uint32_t> signatures;
    for (uint64_t seed = 1; seed <= 64; ++seed)
    {
        auto boss = GenerateBossProfile(seed, Tier::Mythic, 80, Mode::Party, false);
        auto replay = GenerateBossProfile(seed, Tier::Mythic, 80, Mode::Party, false);
        EXPECT_EQ(boss.Abilities, replay.Abilities);
        EXPECT_EQ(boss.IntervalMs, replay.IntervalMs);
        std::set<Ability> unique(boss.Abilities.begin(), boss.Abilities.end());
        EXPECT_EQ(unique.size(), boss.Abilities.size());
        EXPECT_EQ(unique.count(Ability::Flamestrike), 0u);
        EXPECT_EQ(unique.count(Ability::Reinforcements), 0u);
        EXPECT_GE(boss.PhasePercent, 35);
        EXPECT_LE(boss.PhasePercent, 55);
        signatures.insert(boss.IntervalMs);
    }
    EXPECT_GT(signatures.size(), 50u);
    auto low = GenerateBossProfile(10, Tier::Normal, 10, Mode::Party, true);
    EXPECT_EQ(low.Abilities.size(), 2u);
}

TEST(DMExpeditionPolicyTest, LargeModelsShrinkToFitAndLargeRoomsAllowLargerBosses)
{
    float tight = FitActorScale(1.3f, 15.84f, 9.53f, 4, 3, 3.2f);
    EXPECT_NEAR(tight, 1.3f * 3.2f / 15.84f, 0.0001f);
    float hall = FitActorScale(1.3f, 15.84f, 9.53f, 30, 30, 8);
    EXPECT_NEAR(hall, 1.3f * 8 / 15.84f, 0.0001f);
    EXPECT_GT(hall, tight);
    EXPECT_LE(15.84f * tight / 1.3f, 3.2f);
}

TEST(DMExpeditionPolicyTest, MissingModelOrImpossibleGeometryIsRejected)
{
    EXPECT_EQ(FitActorScale(1, 0, 1, 4, 4, 2.4f), 0);
    EXPECT_EQ(FitActorScale(1, 2, 0, 4, 4, 2.4f), 0);
    EXPECT_EQ(FitActorScale(1, 2, 1, -1, 4, 2.4f), 0);
    EXPECT_EQ(FitActorScale(1, 1000, 1, 4, 4, 2.4f), 0);
    EXPECT_EQ(FitActorScale(1, 2, 1, std::numeric_limits<float>::quiet_NaN(), 4, 2.4f), 0);
}

TEST(DMExpeditionPolicyTest, TeleportRequiresActiveMembershipAliveAndNoCombatOrPendingMove)
{
    TeleportState state;
    EXPECT_EQ(TeleportFailure(state), "");
    state.Alive = false;
    EXPECT_EQ(TeleportFailure(state), "You must be alive to use expedition teleport.");
    state.Alive = true;
    state.Encounter = true;
    EXPECT_EQ(TeleportFailure(state), "You cannot teleport during combat.");
    state.Encounter = false;
    state.Combat = true;
    EXPECT_EQ(TeleportFailure(state), "You cannot teleport during combat.");
    state.Combat = false;
    state.Pending = true;
    EXPECT_EQ(TeleportFailure(state),
        "You cannot teleport while moving, in a vehicle, or already teleporting.");
    state.Pending = false;
    state.Member = false;
    EXPECT_EQ(TeleportFailure(state), "You do not have an active expedition.");
}

TEST(DMExpeditionPolicyTest, TeleportAndWipeMustUseExactInstanceNotJustMap)
{
    EXPECT_TRUE(SameInstance(36, 100, 36, 100));
    EXPECT_FALSE(SameInstance(36, 100, 36, 101));
    EXPECT_FALSE(SameInstance(36, 100, 33, 100));
    EXPECT_FALSE(SameInstance(36, 0, 36, 0));
}

TEST(DMExpeditionPolicyTest, EmptyRunLeaseStartsOnExitAndExpiresAtConfiguredBoundary)
{
    EXPECT_FALSE(EmptyRunExpired(2000, 0, 900));
    EXPECT_FALSE(EmptyRunExpired(1899, 1000, 900));
    EXPECT_TRUE(EmptyRunExpired(1900, 1000, 900));
    EXPECT_TRUE(EmptyRunExpired(1901, 1000, 900));
    EXPECT_FALSE(EmptyRunExpired(999, 1000, 900));
}

TEST(DMExpeditionPolicyTest, BossSlotsPreferEncountersAndReserveSeparateReachableRooms)
{
    std::vector<RoomSlot> rooms = {{0, 0, 0, 100, true}, {1, 0, 0, 101, true},
        {60, 0, 0, 200, false}, {30, 0, 0, 120, true}};
    EXPECT_EQ(ChooseBossSlots(rooms, 3, 25), (std::vector<uint32_t>{3, 1, 2}));
    EXPECT_EQ(ChooseBossSlots(rooms, 0, 25).size(), 0u);
    EXPECT_EQ(ChooseBossSlots({}, 3, 25).size(), 0u);
    EXPECT_EQ(ChooseBossSlots(rooms, 3, 0).size(), 0u);
    rooms.push_back({0, 0, 0, std::numeric_limits<float>::infinity(), true});
    EXPECT_EQ(ChooseBossSlots(rooms, 1, 25), (std::vector<uint32_t>{3}));
}

TEST(DMExpeditionPolicyTest, WidthCeilingAndMaximumScaleEachConstrainIndependently)
{
    EXPECT_NEAR(FitActorScale(1.3f, 15.84f, 9.53f, 30, 1, 8), 1.3f * 0.7f / 9.53f, 0.0001f);
    EXPECT_NEAR(FitActorScale(1.3f, 15.84f, 9.53f, 2, 30, 8), 1.3f * 1.6f / 15.84f, 0.0001f);
    EXPECT_FLOAT_EQ(FitActorScale(1, 0.2f, 0.1f, 30, 30, 8, 2), 2);
    EXPECT_NEAR(FitActorScale(1, 96, 1, 30, 30, 2.4f), 0.025f, 0.000001f);
    EXPECT_EQ(FitActorScale(1, 97, 1, 30, 30, 2.4f), 0);
}

TEST(DMExpeditionPolicyTest, VisualBoundsIncludeOffCentreAndHoveringExtents)
{
    auto box = OriginCenteredExtent({-2, -1, 5, 6, 3, 10});
    EXPECT_FLOAT_EQ(box.Height, 10);
    EXPECT_NEAR(box.Width, 13.41640786f, 0.00001f);
    auto below = OriginCenteredExtent({-1, -1, -3, 1, 1, 2});
    EXPECT_FLOAT_EQ(below.Height, 5);
    EXPECT_NEAR(below.Width, 2.82842712f, 0.00001f);
    EXPECT_FLOAT_EQ(OriginCenteredExtent({-1, -1, -5, 1, 1, -1}).Height, 0);
    EXPECT_FLOAT_EQ(OriginCenteredExtent({2, -1, 0, 1, 1, 2}).Height, 0);
    EXPECT_FLOAT_EQ(OriginCenteredExtent({0, 0, 0, 1, 1,
        std::numeric_limits<float>::quiet_NaN()}).Height, 0);
}

TEST(DMExpeditionPolicyTest, EveryTeleportDenialAndGatePrecedenceIsEnforced)
{
    auto denied = "You cannot teleport while moving, in a vehicle, or already teleporting.";
    TeleportState state;
    state.Falling = true;
    EXPECT_EQ(TeleportFailure(state), denied);
    state.Falling = false;
    state.Vehicle = true;
    EXPECT_EQ(TeleportFailure(state), denied);
    state.Vehicle = false;
    state.Active = false;
    state.Alive = false;
    EXPECT_EQ(TeleportFailure(state), "You do not have an active expedition.");
    state.Active = true;
    state.Combat = true;
    EXPECT_EQ(TeleportFailure(state), "You must be alive to use expedition teleport.");
    state.Alive = true;
    EXPECT_EQ(TeleportFailure(state), "You cannot teleport during combat.");
    state.Combat = false;
    EXPECT_EQ(TeleportFailure(state), "");
}

TEST(DMExpeditionPolicyTest, GeneratedAbilityLoadoutsChangeAndRespectRaidAndLevelGates)
{
    std::set<std::vector<Ability>> loadouts;
    bool sawAdds = false;
    bool sawFlames = false;
    for (uint64_t seed = 0; seed < 100; ++seed)
    {
        auto boss = GenerateBossProfile(seed, Tier::Mythic, 80, Mode::Raid25, true);
        loadouts.insert(boss.Abilities);
        for (auto ability : boss.Abilities)
        {
            sawAdds |= ability == Ability::Reinforcements;
            sawFlames |= ability == Ability::Flamestrike;
        }
        auto low = GenerateBossProfile(seed, Tier::Mythic, 19, Mode::Raid25, true);
        for (auto ability : low.Abilities)
        {
            EXPECT_NE(ability, Ability::Flamestrike);
            EXPECT_NE(ability, Ability::Reinforcements);
        }
    }
    EXPECT_GT(loadouts.size(), 25u);
    EXPECT_TRUE(sawAdds);
    EXPECT_TRUE(sawFlames);
}

TEST(DMExpeditionPolicyTest, EncounterSpacingAcceptsExactBoundaryAndRejectsAdjacentOverlap)
{
    EXPECT_EQ(ChooseBossSlots({{0, 0, 0, 100, true}, {25, 0, 0, 90, true}}, 2, 25),
        (std::vector<uint32_t>{0, 1}));
    EXPECT_EQ(ChooseBossSlots({{0, 0, 0, 100, true}, {24.99f, 0, 0, 90, true}}, 2, 25),
        (std::vector<uint32_t>{0}));
}

TEST(DMExpeditionPolicyTest, EveryModeDifficultyHasItsOwnDefaultUnlockAndRewardBand)
{
    uint16_t minimum[3][3] = {{187, 200, 219}, {200, 219, 239}, {213, 232, 251}};
    uint16_t maximum[3][3] = {{200, 219, 232}, {219, 239, 251}, {232, 251, 264}};
    uint8_t level[3][3] = {{10, 15, 20}, {80, 80, 80}, {80, 80, 80}};
    for (uint32_t mode = 0; mode < 3; ++mode)
        for (uint32_t tier = 0; tier < 3; ++tier)
        {
            auto profile = DefaultProfile(Mode(mode), Tier(tier));
            EXPECT_TRUE(ValidateProfile(profile));
            EXPECT_EQ(profile.Entry.MinLevel, level[mode][tier]);
            EXPECT_EQ(profile.LootMin, minimum[mode][tier]);
            EXPECT_EQ(profile.LootMax, maximum[mode][tier]);
            EXPECT_EQ(profile.BossDrops, 2 + mode + tier);
            profile.Enabled = false;
            EXPECT_EQ(EntryFailure(profile, Summarize({{80, 250}})), "This expedition profile is unavailable.");
        }
}

TEST(DMExpeditionPolicyTest, VisualScaleCapRejectsNativeGrowthAllowsShrinkAndRefitsChangedModels)
{
    VisualScaleLimit limit{100, 0.1f, 3.5f};
    EXPECT_FLOAT_EQ(limit.Apply(100, 1.0f), 0.1f);
    EXPECT_FLOAT_EQ(limit.Apply(100, 0.05f), 0.05f);
    EXPECT_FLOAT_EQ(limit.Apply(100, 0.001f), 0.01f);
    EXPECT_FLOAT_EQ(limit.Apply(101, 1.0f), 0);
    EXPECT_FLOAT_EQ(limit.Apply(100, std::numeric_limits<float>::quiet_NaN()), 0.1f);
    EXPECT_FLOAT_EQ(VisualScaleLimit{}.Apply(100, 1.0f), 0);
}

TEST(DMExpeditionPolicyTest, LevelingRewardsRiseWithDifficultyButCannotReachEndgame)
{
    auto normal = DefaultProfile(Mode::Party, Tier::Normal);
    auto heroic = DefaultProfile(Mode::Party, Tier::Heroic);
    auto mythic = DefaultProfile(Mode::Raid25, Tier::Mythic);
    EXPECT_EQ(ResolveLootBand(normal, 40).Maximum, 54);
    EXPECT_EQ(ResolveLootBand(heroic, 40).Maximum, 57);
    EXPECT_EQ(ResolveLootBand(mythic, 40).Maximum, 66);
    for (uint8_t level = 10; level < 80; ++level)
    {
        EXPECT_LT(ResolveLootBand(mythic, level).Maximum, 200);
        EXPECT_LT(ResolveLootBand(normal, level).Maximum, ResolveLootBand(heroic, level).Maximum);
        EXPECT_LE(ResolveLootBand(heroic, level).Maximum, ResolveLootBand(mythic, level).Maximum);
    }
}

TEST(DMExpeditionPolicyTest, RoundedAnchorFindsNearbyCollisionFloorWithoutAcceptingOtherStories)
{
    // Deadmines source entrance rounds 0.315 mm below its actual WMO triangle.
    float const sourceZ = 61.78f;
    float const triangleZ = 61.780315f;
    auto downwardRay = [&](float origin)
    {
        return origin >= triangleZ ? triangleZ : -100000.0f;
    };
    EXPECT_LT(downwardRay(sourceZ), -99999);
    auto floor = ProbeNearbyFloor(sourceZ, 5, downwardRay);
    ASSERT_TRUE(floor);
    EXPECT_FLOAT_EQ(*floor, triangleZ);
    EXPECT_TRUE(ProbeNearbyFloor(10, 2, [](float) { return 12.0f; }));
    EXPECT_TRUE(ProbeNearbyFloor(10, 2, [](float) { return 8.0f; }));
    EXPECT_FALSE(ProbeNearbyFloor(10, 2, [](float) { return 12.01f; }));
    EXPECT_FALSE(ProbeNearbyFloor(10, 2, [](float) { return 7.99f; }));
    EXPECT_FALSE(ProbeNearbyFloor(10, 5, [](float) { return 13.0f; })); // Above the ray origin.
    EXPECT_FALSE(ProbeNearbyFloor(10, 5, [](float) { return -100000.0f; }));
    EXPECT_FALSE(ProbeNearbyFloor(10, 5, [](float) { return std::numeric_limits<float>::infinity(); }));
    EXPECT_FALSE(ProbeNearbyFloor(std::numeric_limits<float>::quiet_NaN(), 5, downwardRay));
    EXPECT_FALSE(ProbeNearbyFloor(10, 0, downwardRay));
    EXPECT_FALSE(ProbeNearbyFloor(10, 2, {}));
}

TEST(DMExpeditionPolicyTest, RenderedBodyIgnoresInflatedTemplateHitboxAndRestoresScaledOwnedBounds)
{
    auto visual = OriginCenteredExtent({-1.070695f, -.868184f, -.010933f, .987776f, .858508f, 2.248724f});
    auto body = ModelExtentFromMetadata(1.653f, .5903f, 1.2f, visual);
    EXPECT_NEAR(body.Height, 2.7115885f, .00001f);
    EXPECT_NEAR(body.Width, 3.3082861f, .00001f);
    auto measure = [](float) { return std::vector<GeometrySample>(33, {30, 3.755f, 0, true}); };
    auto proper = FindArenaEnvelope(body.Height, body.Width, 1, 1, 1.131f, true, .5f, .5f, measure);
    ASSERT_TRUE(proper.Fits()) << proper.Fit.Reason;
    EXPECT_GT(proper.Fit.FinalHeight, 2.2f);
    auto gameplayHitbox = FindArenaEnvelope(body.Height, 4.86f, 1, 1, 1.131f, true, .5f, .5f, measure);
    EXPECT_FALSE(gameplayHitbox.Fits()); // Exact actual pre-fix failure: a DB radius masqueraded as model width.
    VisualScaleLimit limit{2026, proper.Fit.Scale, proper.Fit.CombatReach, proper.MovementRadius,
        body.Width * proper.Fit.Scale * .5f};
    EXPECT_NEAR(limit.BoundingRadius(2026, proper.Fit.Scale), body.Width * proper.Fit.Scale * .5f, .00001f);
    EXPECT_NEAR(limit.BoundingRadius(2026, proper.Fit.Scale * .5f), limit.MaximumBoundingRadius * .5f, .00001f);
    EXPECT_FLOAT_EQ(limit.BoundingRadius(2026, 100), limit.MaximumBoundingRadius);
    EXPECT_FLOAT_EQ(limit.BoundingRadius(999, proper.Fit.Scale), 0);
    EXPECT_EQ(ModelExtentFromMetadata(0, .5f, 1, {}).Height, 0);
    EXPECT_EQ(ModelExtentFromMetadata(1, .5f, std::numeric_limits<float>::infinity(), {}).Width, 0);
}
