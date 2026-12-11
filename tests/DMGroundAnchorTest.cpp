/* mod-dungeon-master — Grounded encounter environment regression, AGPL v3 */
#include "DMMapProfile.h"
#include "DMExpeditionPolicy.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <gtest/gtest.h>

using namespace DungeonMaster::Expedition;
TEST(DMGroundAnchor, TaldaramRequiresTwoDistinctPrisonDevicesBeforeGroundCombat)
{
    auto profile = FindMapProfile(619);
    ASSERT_TRUE(profile);
    ASSERT_EQ(profile->Layouts.size(), 1u);
    EnvironmentDirector director(*profile, profile->Layouts[0], [](uint32_t)
        { return EncounterStatus::NotStarted; });
    EXPECT_FALSE(director.EncounterAvailable(260));
    ASSERT_TRUE(director.GateOpen(193564).has_value());
    EXPECT_FALSE(*director.GateOpen(193564));
    EXPECT_TRUE(director.UseObject(193093).Changed);
    EXPECT_FALSE(director.UseObject(193093).Changed);
    EXPECT_FALSE(director.EncounterAvailable(260));
    EXPECT_FALSE(director.UseObject(193094, false, true).Allowed);
    EXPECT_TRUE(director.UseObject(193094).Changed);
    EXPECT_TRUE(director.EncounterAvailable(260));
    EXPECT_TRUE(*director.GateOpen(193564));
    director.Reset();
    EXPECT_FALSE(director.EncounterAvailable(260));
    EXPECT_FALSE(*director.GateOpen(193564));
}

TEST(DMGroundAnchor, IntroAndFloatingAnchorsUseCombatFloorsWhileUnadaptedSwimmingArenaStaysClosed)
{
    auto botanica = FindMapProfile(553);
    ASSERT_TRUE(botanica);
    auto const& plants = botanica->Layouts[0].Encounters;
    auto laj = std::find_if(plants.begin(), plants.end(), [](auto const& anchor) { return anchor.NativeEntry == 17980; });
    ASSERT_NE(laj, plants.end());
    EXPECT_TRUE(ProbeNearbyFloor(laj->Z, 2, [](float origin)
    {
        return origin >= -14.131847f ? -14.131847f : -100000.0f;
    }));

    auto gundrak = FindMapProfile(604);
    ASSERT_TRUE(gundrak);
    auto const& trolls = gundrak->Layouts[0].Encounters;
    auto eck = std::find_if(trolls.begin(), trolls.end(), [](auto const& anchor) { return anchor.NativeEntry == 29932; });
    ASSERT_NE(eck, trolls.end());
    // Native AI walks/jumps from its intro pipe; generated AI starts in the actual home arena.
    EXPECT_FLOAT_EQ(eck->X, 1642.712f);
    EXPECT_FLOAT_EQ(eck->Y, 934.646f);
    EXPECT_FLOAT_EQ(eck->Z, 107.205f);
    EXPECT_EQ(eck->Prerequisites, (std::vector<uint32_t>{388}));
    EXPECT_TRUE(ProbeNearbyFloor(eck->Z, 2, [](float origin)
    {
        return origin >= 107.205532f ? 107.205532f : -100000.0f;
    }));

    auto maraudon = FindMapProfile(349);
    ASSERT_TRUE(maraudon);
    EXPECT_EQ(maraudon->Status, MapSupport::SourceProfiled);
    EXPECT_FALSE(ChooseMapLayout(*maraudon, 42));
}

TEST(DMGroundAnchor, MaexxnaUsesVerifiedOpenRoomWhileAllRejectedDragonBodiesRemainStrictlyMeasured)
{
    auto profile = FindMapProfile(533);
    ASSERT_TRUE(profile);
    ASSERT_EQ(profile->Layouts.size(), 1u);
    auto const& encounters = profile->Layouts[0].Encounters;
    ASSERT_EQ(encounters.size(), 15u);
    auto arena = std::find_if(encounters.begin(), encounters.end(), [](auto const& anchor)
        { return anchor.EncounterId == 680; });
    ASSERT_NE(arena, encounters.end());
    EXPECT_EQ(arena->NativeEntry, 15952u);
    EXPECT_NEAR(arena->X, 3522.2587f, .001f);
    EXPECT_NEAR(arena->Y, -3882.1697f, .001f);
    EXPECT_NEAR(arena->Z, 294.541046f, .001f);
    EXPECT_NE(arena->Source.find("CircleBoundary"), std::string::npos);
    // The point stays well within the native source room boundary (radius98.3),
    // rather than moving the encounter onto another floor or into a different wing.
    EXPECT_LT(std::hypot(arena->X - 3502.2587f, arena->Y + 3892.1697f), 25);

    struct Body { uint32_t Entry; float Height; float Width; };
    std::array<Body, 8> const rejected = {{{11583, 28.905356f, 88.064238f},
        {12017, 8.737808f, 17.412148f}, {14601, 15.682975f, 31.404809f},
        {15689, 26.014820f, 80.600483f}, {28860, 26.406845f, 80.411205f},
        {30451, 18.095742f, 36.236320f}, {30452, 18.095742f, 36.236320f},
        {36789, 29.340940f, 89.345785f}}};
    GeometrySettings settings;
    settings.NarrowBossHeight *= .85f;
    settings.MediumBossHeight *= .85f;
    settings.LargeBossHeight *= .85f;
    // Independent VMAP/terrain measurements cover all33 points of a1.718m
    // movement circle: these conservative extrema retain the exact fit contract.
    std::vector<GeometrySample> const measured(33, {30, 16.4755f, .139f, true});
    for (auto const& body : rejected)
    {
        SCOPED_TRACE(body.Entry);
        EXPECT_FALSE(FitArenaModel(body.Height, body.Width, 1, 1, 1.7713f, true,
            {{30, 2.7345f, 0, true}}, settings).Fits());
        auto fit = FitArenaModel(body.Height, body.Width, 1, 1, 12.493f, true, measured, settings);
        ASSERT_TRUE(fit.Fits());
        EXPECT_GE(fit.Scale, settings.MinimumScale);
        EXPECT_GE(fit.FinalHeight, fit.DesiredHeight * .55f);
        EXPECT_LE(body.Width * fit.Scale, 16.4755f * settings.WidthMargin + .0001f);
    }
}
