/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DMGearAssessment.h"
#include "GameEventMgr.h"
#include "SpawnCatalogFixture.h"

using namespace DungeonMaster::Gear;

class DMGearCatalogTest : public SpawnCatalogFixture
{
protected:
    void TearDown() override
    {
        SpawnCatalogFixture::TearDown();
        LoadGearReferenceCatalog();
    }

    void Vendor(uint32 offset, uint32 itemOffset)
    {
        Template(offset);
        Item(itemOffset).RequiredLevel = 10;
        sObjectMgr->AddVendorItem(Entry + offset, Entry + itemOffset, 0, 0, 0, false);
    }
};

TEST_F(DMGearCatalogTest, AlternativeVendorReplacesBaseAndReloadDoesNotAppend)
{
    Vendor(0, 0);
    Vendor(1, 1);
    Creature();
    Entries(SPAWN_TYPE_CREATURE, 0, {{Entry + 1, 0.0f}, {Entry + 1, 1.0f}});
    LoadGearReferenceCatalog();
    ASSERT_TRUE(IsGearReferenceCatalogCurrent());
    EXPECT_TRUE(GetGearSourceLevelsForTest(Entry).empty());
    EXPECT_EQ(GetGearSourceLevelsForTest(Entry + 1), std::vector<uint8_t>{10});
    LoadGearReferenceCatalog();
    EXPECT_EQ(GetGearSourceLevelsForTest(Entry + 1), std::vector<uint8_t>{10});
    sObjectMgr->RemoveVendorItem(Entry + 1, Entry + 1, false);
    EXPECT_FALSE(IsGearReferenceCatalogCurrent());
    EXPECT_TRUE(GetGearSourceLevelsForTest(Entry + 1).empty());
    RefreshGearReferenceCatalog();
    EXPECT_TRUE(GetGearSourceLevelsForTest(Entry + 1).empty());
}

TEST_F(DMGearCatalogTest, GroupUniverseIncludesZeroChanceAndDropsOwnAlternatives)
{
    Vendor(0, 0);
    Vendor(1, 1);
    Vendor(2, 2);
    Creature();
    Entries(SPAWN_TYPE_CREATURE, 0, {{Entry + 1, 1.0f}});
    GroupEntries(SPAWN_TYPE_CREATURE, 0, {{{Entry + 2, 0, 1, 0.0f}}, false});
    LoadGearReferenceCatalog();
    EXPECT_TRUE(GetGearSourceLevelsForTest(Entry).empty());
    EXPECT_TRUE(GetGearSourceLevelsForTest(Entry + 1).empty());
    EXPECT_EQ(GetGearSourceLevelsForTest(Entry + 2), std::vector<uint8_t>{10});
}

TEST_F(DMGearCatalogTest, UnsupportedMapAndDifficultyRemainExcluded)
{
    Vendor(0, 0);
    Vendor(1, 1);
    Creature().mapid = 9999;
    Creature(1, Entry + 1).spawnMask = 2;
    LoadGearReferenceCatalog();
    EXPECT_TRUE(GetGearSourceLevelsForTest(Entry).empty());
    EXPECT_TRUE(GetGearSourceLevelsForTest(Entry + 1).empty());
}
