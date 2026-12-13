/* mod-dungeon-master - account access policy tests, AGPL v3 */
#include <gtest/gtest.h>

#include "DMAccessPolicy.h"

using namespace DungeonMaster::Access;

TEST(DMAccessPolicy, OneEligibleNonLeaderHumanCoversGuests)
{
    EXPECT_TRUE(HasCoverage({{true, true, true, true, true, false}, {true, true, true, true, true, true}}));
    EXPECT_FALSE(HasCoverage({{true, true, true, true, true, false}}));
}

TEST(DMAccessPolicy, BotsAndDisconnectedOrRemovedSponsorsDoNotCover)
{
    EXPECT_FALSE(HasCoverage({{false, true, true, true, true, true}}));
    EXPECT_FALSE(HasCoverage({{true, false, true, true, true, true}}));
    EXPECT_FALSE(HasCoverage({{true, true, true, false, true, true}}));
    EXPECT_FALSE(HasCoverage({{true, true, false, true, true, true}}));
    EXPECT_FALSE(HasCoverage({{true, true, true, true, false, true}}));
    EXPECT_FALSE(HasCoverage({}));
}
