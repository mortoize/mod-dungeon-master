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

#ifndef DM_GEAR_ASSESSMENT_H
#define DM_GEAR_ASSESSMENT_H

#include "DMGearPolicy.h"

#include <vector>

class Item;
class Player;
struct ItemTemplate;

namespace DungeonMaster::Gear
{
// World-thread entry points. The startup cache owns only IDs/value DTOs, never player/item pointers.
void LoadGearReferenceCatalog();
void RefreshGearReferenceCatalog();
bool IsGearReferenceCatalogCurrent();
void ResetGearReferenceCache();
// Copies of source minimums for the native builder regression fixture. Empty while stale.
std::vector<uint8_t> GetGearSourceLevelsForTest(uint32_t itemEntry);
Assessment AssessPlayerGear(Player* player, Role requested = Role::Automatic);
Assessment AssessPlayerGearWithReplacement(Player* player, uint8_t slot, Item const* replacement,
    Role requested = Role::Automatic);
RawItemLevelAssessment AssessPlayerRawItemLevelWithReplacement(Player const* player, uint8_t slot,
    Item const* replacement);
bool IsUsefulEquipment(Player const* player, ItemTemplate const* item);
}

#endif
