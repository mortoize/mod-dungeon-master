/* mod-dungeon-master — Grounded encounter environment regression, AGPL v3 */
#include "DMMapProfile.h"
#include "DMExpeditionPolicy.h"
#include <algorithm>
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
