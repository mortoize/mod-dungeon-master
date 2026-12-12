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

#ifndef DM_GEAR_POLICY_H
#define DM_GEAR_POLICY_H

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace DungeonMaster::Gear
{
enum class Role : uint8_t { Automatic, Tank, Healer, MeleeDamage, RangedDamage, SpellDamage };
enum class Layout : uint8_t { TwoHand, DualWield, Shield, OneHandFocus, Ranged, OneHand };
inline constexpr uint8_t SlotCount = 19;

struct Budget
{
    double Offense = 0;
    double Durability = 0;
};

struct Components
{
    double Strength = 0;
    double Agility = 0;
    double Stamina = 0;
    double Intellect = 0;
    double Spirit = 0;
    double AttackPower = 0;
    double RangedAttackPower = 0;
    double SpellPower = 0;
    double ManaRegen = 0;
    double Health = 0;
    double Mana = 0;
    double Armor = 0;
    double WeaponDps = 0;
    double FeralAttackPower = 0;
    double Defense = 0;
    double Dodge = 0;
    double Parry = 0;
    double Block = 0;
    double BlockValue = 0;
    double MeleeHit = 0;
    double RangedHit = 0;
    double SpellHit = 0;
    double MeleeCrit = 0;
    double RangedCrit = 0;
    double SpellCrit = 0;
    double MeleeHaste = 0;
    double RangedHaste = 0;
    double SpellHaste = 0;
    double Expertise = 0;
    double ArmorPenetration = 0;
    double ExtraOffense = 0;
    double ExtraDurability = 0;
};

struct ItemPoint
{
    uint32_t Entry = 0;
    uint64_t Fingerprint = 0;
    Budget Base;
    Budget Enhancement;
    bool Present = false;
    bool Broken = false;
    bool TwoHand = false;
    bool Shield = false;
};

struct ReferencePoint
{
    uint32_t Entry = 0;
    Budget Value;
    double Weight = 1;
    bool Expected = false;
    uint64_t Fingerprint = 0;
};

struct MemberPoints
{
    uint8_t Level = 0;
    uint8_t Class = 0;
    uint8_t PrimaryTree = 0;
    Role CombatRole = Role::Automatic;
    Layout WeaponLayout = Layout::OneHand;
    float RawAverageItemLevel = 0;
    std::array<ItemPoint, SlotCount> Items;
    std::array<ReferencePoint, SlotCount> References;
    // Admission caps purchased enhancements; combat power still observes their full active budget.
    double EnhancementCap = 0.15;
    double PerSlotCap = 3;
    bool CombineWeaponSlots = false;
};

struct Assessment
{
    bool Valid = false;
    uint8_t Level = 0;
    uint8_t Class = 0;
    uint8_t PrimaryTree = 0;
    Role CombatRole = Role::Automatic;
    float Readiness = 0;
    float OffensivePower = 0;
    float DurabilityPower = 0;
    float RawAverageItemLevel = 0;
    uint16_t ExpectedSlots = 0;
    uint16_t EquippedSlots = 0;
    uint64_t Fingerprint = 0;
    std::string Failure;
};

struct AggregateAssessment
{
    bool Valid = false;
    uint32_t Members = 0;
    float AverageReadiness = 0;
    float MinimumReadiness = 0;
    float OffensivePower = 0;
    float DurabilityPower = 0;
    uint64_t Fingerprint = 0;
};

struct GemRule
{
    uint8_t Color = 0;
    uint8_t Comparator = 0;
    uint8_t CompareColor = 0;
    uint32_t Value = 0;
};

struct EquipmentReplacement
{
    bool Valid = false;
    int8_t SourceSlot = -1;
    std::array<uint64_t, SlotCount> Items = {};
};

struct LootProbability
{
    uint8_t Group = 0;
    double Chance = 0;
    bool ModeMatches = true;
    bool DefinitionValid = true;
};

struct RawItemPoint
{
    uint64_t Identity = 0;
    uint32_t ItemLevel = 0;
    bool Heirloom = false;
    bool TwoHand = false;
};

struct RawItemLevelAssessment
{
    bool Valid = false;
    float RawAverageItemLevel = 0;
    int8_t SourceSlot = -1;
    std::string Failure;
};

bool ValidClass(uint8_t playerClass);
bool ValidRole(Role role);
bool ClassSupportsRole(uint8_t playerClass, Role role);
uint8_t RecommendedArmorSubclass(uint8_t playerClass, uint8_t level);
Role ResolveRole(uint8_t playerClass, uint8_t primaryTree, bool bearForm = false, bool tankPresence = false);
Budget ScoreComponents(Components const& value, uint8_t playerClass, Role role, uint8_t slot);
Assessment Assess(MemberPoints const& member);
AggregateAssessment Aggregate(std::vector<Assessment> const& members);
uint64_t MixFingerprint(uint64_t seed, uint64_t value);
bool MetaConditionsMet(std::array<uint32_t, 4> const& colors, std::vector<GemRule> const& rules);
uint32_t EffectiveScalingLevel(uint32_t level, uint32_t maximum);
uint64_t ScalingStatAmount(uint32_t multiplier, uint32_t modifier);
EquipmentReplacement PlanEquipmentReplacement(std::array<uint64_t, SlotCount> const& items,
    uint8_t destination, uint64_t replacement);
std::vector<bool> FirstRollReachability(std::vector<LootProbability> const& entries);
RawItemLevelAssessment AssessRawItemLevelReplacement(uint8_t level,
    std::array<RawItemPoint, SlotCount> const& items, uint8_t destination, RawItemPoint replacement,
    bool canTitanGrip = false);
}

#endif
