/* mod-dungeon-master — Grounded encounter environment regression, AGPL v3 */
#include "DMMapProfile.h"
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
