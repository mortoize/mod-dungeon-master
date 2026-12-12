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

#include "DMGearPolicy.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>

namespace DungeonMaster::Gear
{
namespace
{
bool ValidBudget(Budget value)
{
    return std::isfinite(value.Offense) && std::isfinite(value.Durability)
        && value.Offense >= 0 && value.Durability >= 0;
}

double Ratio(double value, double reference, double cap)
{
    return reference > 0 ? std::clamp(value / reference, 0.0, cap) : 0;
}
}

bool ValidClass(uint8_t playerClass)
{
    return playerClass >= 1 && playerClass <= 11 && playerClass != 10;
}

bool ValidRole(Role role)
{
    return role >= Role::Tank && role <= Role::SpellDamage;
}

bool ClassSupportsRole(uint8_t playerClass, Role role)
{
    if (!ValidClass(playerClass) || !ValidRole(role))
        return false;

    switch (role)
    {
        case Role::Tank: return playerClass == 1 || playerClass == 2 || playerClass == 6 || playerClass == 11;
        case Role::Healer: return playerClass == 2 || playerClass == 5 || playerClass == 7 || playerClass == 11;
        case Role::RangedDamage: return playerClass == 3;
        case Role::SpellDamage: return playerClass == 5 || playerClass == 7 || playerClass == 8
            || playerClass == 9 || playerClass == 11;
        case Role::MeleeDamage: return playerClass == 1 || playerClass == 2 || playerClass == 4
            || playerClass == 6 || playerClass == 7 || playerClass == 11;
        default: return false;
    }
}

Role ResolveRole(uint8_t playerClass, uint8_t primaryTree, bool bearForm, bool tankPresence)
{
    if (!ValidClass(playerClass) || primaryTree > 2)
        return Role::Automatic;

    switch (playerClass)
    {
        case 1: return primaryTree == 2 ? Role::Tank : Role::MeleeDamage;
        case 2: return primaryTree == 0 ? Role::Healer : primaryTree == 1 ? Role::Tank : Role::MeleeDamage;
        case 3: return Role::RangedDamage;
        case 4: return Role::MeleeDamage;
        case 5: return primaryTree == 2 ? Role::SpellDamage : Role::Healer;
        case 6: return tankPresence ? Role::Tank : Role::MeleeDamage;
        case 7: return primaryTree == 0 ? Role::SpellDamage : primaryTree == 1 ? Role::MeleeDamage : Role::Healer;
        case 8: case 9: return Role::SpellDamage;
        case 11: return primaryTree == 0 ? Role::SpellDamage : primaryTree == 1
            ? (bearForm ? Role::Tank : Role::MeleeDamage) : Role::Healer;
        default: return Role::Automatic;
    }
}

uint8_t RecommendedArmorSubclass(uint8_t playerClass, uint8_t level)
{
    if (!ValidClass(playerClass) || !level || level > 80)
        return 0;

    switch (playerClass)
    {
        case 1: case 2: return level >= 40 ? 4 : 3;
        case 6: return 4;
        case 3: case 7: return level >= 40 ? 3 : 2;
        case 4: case 11: return 2;
        default: return 1;
    }
}

Budget ScoreComponents(Components const& v, uint8_t playerClass, Role role, uint8_t slot)
{
    Budget result;
    if (!ClassSupportsRole(playerClass, role) || slot >= SlotCount)
        return result;

    for (double component : {v.Strength, v.Agility, v.Stamina, v.Intellect, v.Spirit, v.AttackPower,
        v.RangedAttackPower, v.SpellPower, v.ManaRegen, v.Health, v.Mana, v.Armor, v.WeaponDps,
        v.FeralAttackPower, v.Defense, v.Dodge, v.Parry, v.Block, v.BlockValue, v.MeleeHit, v.RangedHit,
        v.SpellHit, v.MeleeCrit, v.RangedCrit, v.SpellCrit, v.MeleeHaste, v.RangedHaste, v.SpellHaste,
        v.Expertise, v.ArmorPenetration, v.ExtraOffense, v.ExtraDurability})
        if (!std::isfinite(component))
            return {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN()};

    bool const caster = role == Role::Healer || role == Role::SpellDamage;
    bool const ranged = role == Role::RangedDamage;
    bool const strength = playerClass == 1 || playerClass == 2 || playerClass == 6;
    bool const tank = role == Role::Tank;
    if (caster)
        result.Offense = v.SpellPower + v.Intellect * (role == Role::Healer ? 0.8 : 0.55)
            + v.Spirit * (role == Role::Healer ? 0.6 : 0.15) + v.ManaRegen * 2 + v.Mana * 0.025
            + v.SpellHit * (role == Role::Healer ? 0 : 0.75) + v.SpellCrit * 0.5 + v.SpellHaste * 0.65;
    else
        result.Offense = v.Strength * (ranged ? 0 : playerClass == 4 ? 1 : 2)
            + v.Agility * (strength ? 0.75 : 2)
            + v.AttackPower + (ranged ? v.RangedAttackPower : 0)
            + (ranged ? v.RangedHit : v.MeleeHit) * 1.4
            + (ranged ? v.RangedCrit : v.MeleeCrit) + (ranged ? v.RangedHaste : v.MeleeHaste)
            + (ranged ? 0 : v.Expertise * 1.5) + v.ArmorPenetration;

    // Ranged DPS is the hunter's weapon budget; its melee weapons remain stat sticks.
    if ((!caster && !ranged && (slot == 15 || slot == 16)) || (ranged && slot == 17))
        result.Offense += playerClass == 11 ? v.FeralAttackPower : v.WeaponDps * (slot == 16 ? 7 : 14);

    if (role == Role::SpellDamage && slot == 17)
        result.Offense += v.WeaponDps * 7;

    bool const shieldTank = tank && (playerClass == 1 || playerClass == 2);
    result.Durability = v.Stamina * 10 + v.Health + v.Armor * (tank ? 0.18 : 0.08)
        + (tank ? v.Dodge * 5 + (playerClass != 11 ? v.Defense * 7 + v.Parry * 5 : 0) : 0)
        + (shieldTank ? v.Block * 3 + v.BlockValue * 0.6 : 0);
    result.Offense += v.ExtraOffense;
    result.Durability += v.ExtraDurability;
    result.Offense = std::max(result.Offense, 0.0);
    result.Durability = std::max(result.Durability, 0.0);
    return result;
}

uint64_t MixFingerprint(uint64_t seed, uint64_t value)
{
    return (seed ^ value) * 1099511628211ULL;
}

Assessment Assess(MemberPoints const& member)
{
    Assessment result;
    result.Level = member.Level;
    result.Class = member.Class;
    result.PrimaryTree = member.PrimaryTree;
    result.CombatRole = member.CombatRole;
    result.RawAverageItemLevel = member.RawAverageItemLevel;
    auto reject = [&result](char const* reason)
    {
        result.Failure = reason;
        return result;
    };
    if (!member.Level || member.Level > 80 || !ClassSupportsRole(member.Class, member.CombatRole)
        || member.PrimaryTree > 2 || member.WeaponLayout > Layout::OneHand
        || !std::isfinite(member.EnhancementCap) || member.EnhancementCap < 0 || member.EnhancementCap > 0.5
        || !std::isfinite(member.PerSlotCap) || member.PerSlotCap < 1 || member.PerSlotCap > 5
        || !std::isfinite(member.RawAverageItemLevel) || member.RawAverageItemLevel < 0)
        return reject("Invalid character or gear-assessment policy.");

    uint64_t hash = MixFingerprint(1469598103934665603ULL, member.Level);
    hash = MixFingerprint(hash, member.Class);
    hash = MixFingerprint(hash, member.PrimaryTree);
    hash = MixFingerprint(hash, uint8_t(member.CombatRole));
    hash = MixFingerprint(hash, uint8_t(member.WeaponLayout));
    hash = MixFingerprint(hash, std::bit_cast<uint64_t>(member.EnhancementCap));
    hash = MixFingerprint(hash, std::bit_cast<uint64_t>(member.PerSlotCap));
    hash = MixFingerprint(hash, member.CombineWeaponSlots);
    double offense = 0;
    double durability = 0;
    double offenseWeight = 0;
    double durabilityWeight = 0;
    double readiness = 0;
    double readinessWeight = 0;
    bool const baseSpellClass = member.CombatRole == Role::Healer || member.CombatRole == Role::SpellDamage;
    for (uint8_t slot = 0; slot < SlotCount; ++slot)
    {
        auto const& item = member.Items[slot];
        auto const& reference = member.References[slot];
        hash = MixFingerprint(hash, slot);
        hash = MixFingerprint(hash, item.Fingerprint);
        hash = MixFingerprint(hash, item.Entry);
        hash = MixFingerprint(hash, item.Broken);
        hash = MixFingerprint(hash, item.Present);
        hash = MixFingerprint(hash, item.TwoHand);
        hash = MixFingerprint(hash, item.Shield);
        hash = MixFingerprint(hash, std::bit_cast<uint64_t>(item.Base.Offense));
        hash = MixFingerprint(hash, std::bit_cast<uint64_t>(item.Base.Durability));
        hash = MixFingerprint(hash, std::bit_cast<uint64_t>(item.Enhancement.Offense));
        hash = MixFingerprint(hash, std::bit_cast<uint64_t>(item.Enhancement.Durability));
        hash = MixFingerprint(hash, reference.Entry);
        hash = MixFingerprint(hash, reference.Fingerprint);
        hash = MixFingerprint(hash, reference.Expected);
        hash = MixFingerprint(hash, std::bit_cast<uint64_t>(reference.Value.Offense));
        hash = MixFingerprint(hash, std::bit_cast<uint64_t>(reference.Value.Durability));
        if (slot == 3 || slot == 18 || (slot == 16 && member.CombineWeaponSlots) || !reference.Expected)
            continue;

        if (!reference.Entry || !ValidBudget(reference.Value) || !ValidBudget(item.Base)
            || !ValidBudget(item.Enhancement)
            || !std::isfinite(reference.Weight) || reference.Weight <= 0 || reference.Weight > 5
            || reference.Value.Offense + reference.Value.Durability <= 0)
            return reject("Invalid or unavailable slot reference.");

        if (slot == 16 && member.WeaponLayout == Layout::TwoHand)
            continue;

        ++result.ExpectedSlots;
        bool const usable = item.Present && !item.Broken;
        if (usable)
            ++result.EquippedSlots;

        // Enhancements cannot replace a missing/broken item, and cannot dominate a weak item's base budget.
        Budget base = usable ? item.Base : Budget{};
        Budget enhancement = usable ? item.Enhancement : Budget{};
        if (slot == 15 && member.CombineWeaponSlots)
        {
            auto const& offhand = member.Items[16];
            if (!ValidBudget(offhand.Base) || !ValidBudget(offhand.Enhancement))
                return reject("Invalid off-hand item budget.");

            if (offhand.Present && !offhand.Broken)
            {
                base.Offense += offhand.Base.Offense;
                base.Durability += offhand.Base.Durability;
                enhancement.Offense += offhand.Enhancement.Offense;
                enhancement.Durability += offhand.Enhancement.Durability;
            }
        }
        double const actualOffense = base.Offense
            + std::min(enhancement.Offense, base.Offense * member.EnhancementCap);
        double const actualDurability = base.Durability
            + std::min(enhancement.Durability, base.Durability * member.EnhancementCap);
        double const weight = reference.Weight;
        if (reference.Value.Offense > 0)
        {
            offense += Ratio(base.Offense + enhancement.Offense,
                reference.Value.Offense, member.PerSlotCap) * weight;
            offenseWeight += weight;
        }
        if (reference.Value.Durability > 0)
        {
            durability += Ratio(base.Durability + enhancement.Durability,
                reference.Value.Durability, member.PerSlotCap) * weight;
            durabilityWeight += weight;
        }
        readiness += Ratio(actualOffense + actualDurability,
            reference.Value.Offense + reference.Value.Durability, member.PerSlotCap) * weight;
        readinessWeight += weight;
    }
    if (!readinessWeight || (!offenseWeight && !baseSpellClass) || !durabilityWeight)
        return reject("No complete usable level-appropriate gear reference exists.");

    auto const& main = member.Items[15];
    if (!baseSpellClass && member.CombatRole != Role::RangedDamage && (!main.Present || main.Broken))
        return reject("A usable main-hand weapon is required.");

    if (member.WeaponLayout == Layout::TwoHand && !main.TwoHand)
        return reject("The selected weapon layout requires a two-handed weapon.");

    if (member.WeaponLayout == Layout::Shield && (!member.Items[16].Present
        || member.Items[16].Broken || !member.Items[16].Shield))
        return reject("This tank layout requires a usable shield.");

    if ((member.WeaponLayout == Layout::DualWield || (member.WeaponLayout == Layout::OneHandFocus
        && member.References[16].Expected))
        && (!member.Items[16].Present || member.Items[16].Broken))
        return reject("This weapon layout requires a usable off-hand item.");

    if (member.WeaponLayout == Layout::Ranged && (!member.Items[17].Present || member.Items[17].Broken))
        return reject("A hunter requires a usable ranged weapon.");

    result.Valid = true;
    result.Readiness = float(readiness / readinessWeight * 100);
    // A verified caster/healer reference can contain no offensive equipment stats. Native base spells
    // still work at every level; this floor never adds item readiness or hides an available offense reference.
    result.OffensivePower = offenseWeight ? float(offense / offenseWeight) : 1;
    result.DurabilityPower = float(durability / durabilityWeight);
    result.Fingerprint = hash;
    return result;
}

AggregateAssessment Aggregate(std::vector<Assessment> const& members)
{
    AggregateAssessment result;
    if (members.empty())
        return result;

    std::vector<uint64_t> fingerprints;
    result.MinimumReadiness = std::numeric_limits<float>::max();
    double readiness = 0;
    double offense = 0;
    double durability = 0;
    for (auto const& member : members)
    {
        if (!member.Valid || !std::isfinite(member.Readiness) || member.Readiness < 0
            || !std::isfinite(member.OffensivePower) || member.OffensivePower < 0
            || !std::isfinite(member.DurabilityPower) || member.DurabilityPower < 0)
            return {};

        result.MinimumReadiness = std::min(result.MinimumReadiness, member.Readiness);
        readiness += member.Readiness;
        offense += member.OffensivePower;
        durability += member.DurabilityPower;
        fingerprints.push_back(member.Fingerprint);
    }
    std::sort(fingerprints.begin(), fingerprints.end());
    result.Fingerprint = 1469598103934665603ULL;
    for (uint64_t fingerprint : fingerprints)
        result.Fingerprint = MixFingerprint(result.Fingerprint, fingerprint);

    result.Members = uint32_t(members.size());
    result.AverageReadiness = float(readiness / members.size());
    result.OffensivePower = float(offense / members.size());
    result.DurabilityPower = float(durability / members.size());
    result.Valid = true;
    return result;
}

bool MetaConditionsMet(std::array<uint32_t, 4> const& colors, std::vector<GemRule> const& rules)
{
    for (auto const& rule : rules)
    {
        if (!rule.Color)
            continue;

        if (rule.Color > colors.size() || rule.CompareColor > colors.size())
            return false;

        uint32_t const actual = colors[rule.Color - 1];
        uint32_t const expected = rule.CompareColor ? colors[rule.CompareColor - 1] : rule.Value;
        switch (rule.Comparator)
        {
            case 2: if (actual >= expected) return false; break;
            case 3: if (actual <= expected) return false; break;
            case 5: if (actual < expected) return false; break;
            default: return false;
        }
    }
    return true;
}

uint32_t EffectiveScalingLevel(uint32_t level, uint32_t maximum)
{
    return std::min(level, maximum);
}

uint64_t ScalingStatAmount(uint32_t multiplier, uint32_t modifier)
{
    return uint64_t(multiplier) * modifier / 10000;
}

EquipmentReplacement PlanEquipmentReplacement(std::array<uint64_t, SlotCount> const& items,
    uint8_t destination, uint64_t replacement)
{
    EquipmentReplacement result;
    result.Items = items;
    if (destination >= SlotCount)
        return result;

    for (uint8_t slot = 0; slot < SlotCount; ++slot)
        for (uint8_t other = uint8_t(slot + 1); other < SlotCount; ++other)
            if (items[slot] && items[slot] == items[other])
                return result;

    if (replacement)
        for (uint8_t source = 0; source < SlotCount; ++source)
            if (items[source] == replacement)
            {
                result.SourceSlot = int8_t(source);
                if (source != destination)
                {
                    bool const paired = (source == 15 && destination == 16)
                        || (source == 16 && destination == 15) || (source == 10 && destination == 11)
                        || (source == 11 && destination == 10) || (source == 12 && destination == 13)
                        || (source == 13 && destination == 12);
                    if (!paired)
                        return result;

                    result.Items[source] = items[destination];
                }
                break;
            }

    result.Items[destination] = replacement;
    result.Valid = true;
    return result;
}

std::vector<bool> FirstRollReachability(std::vector<LootProbability> const& entries)
{
    std::array<double, 128> totals = {};
    std::array<double, 128> consumed = {};
    for (auto const& entry : entries)
        if (entry.Group && entry.Group < totals.size() && entry.ModeMatches && entry.DefinitionValid
            && std::isfinite(entry.Chance) && entry.Chance > 0)
            totals[entry.Group] += entry.Chance;

    std::vector<bool> result(entries.size(), false);
    for (size_t i = 0; i < entries.size(); ++i)
    {
        auto const& entry = entries[i];
        if (entry.Group >= totals.size() || !entry.ModeMatches || !entry.DefinitionValid
            || !std::isfinite(entry.Chance) || entry.Chance < 0)
            continue;

        if (!entry.Group)
            result[i] = entry.Chance > 0;
        else if (!entry.Chance)
            result[i] = totals[entry.Group] < 100;
        else
        {
            result[i] = consumed[entry.Group] < 100;
            consumed[entry.Group] += entry.Chance;
        }
    }
    return result;
}

RawItemLevelAssessment AssessRawItemLevelReplacement(uint8_t level,
    std::array<RawItemPoint, SlotCount> const& items, uint8_t destination, RawItemPoint replacement,
    bool canTitanGrip)
{
    RawItemLevelAssessment result;
    if (!level || level > 80)
    {
        result.Failure = "The character level is invalid.";
        return result;
    }
    std::array<uint64_t, SlotCount> identities = {};
    for (uint8_t slot = 0; slot < SlotCount; ++slot)
        identities[slot] = items[slot].Identity;

    auto const plan = PlanEquipmentReplacement(identities, destination, replacement.Identity);
    if (!plan.Valid)
    {
        result.Failure = "This equipment replacement has an incompatible source slot.";
        return result;
    }
    std::array<RawItemPoint, SlotCount> proposed = items;
    result.SourceSlot = plan.SourceSlot;
    if (plan.SourceSlot >= 0 && plan.SourceSlot != destination)
        proposed[plan.SourceSlot] = items[destination];

    proposed[destination] = replacement;
    if (proposed[15].Identity && proposed[15].TwoHand && proposed[16].Identity && !canTitanGrip)
    {
        result.Failure = "This replacement requires a second weapon-slot change.";
        return result;
    }
    float sum = 0;
    uint8_t count = 0;
    for (uint8_t slot = 0; slot < SlotCount; ++slot)
    {
        // Player::GetAverageItemLevelForDF deliberately excludes these four slots, even for hunters/tanks.
        if (slot == 3 || slot == 16 || slot == 17 || slot == 18)
            continue;

        if (proposed[slot].Identity)
            sum += proposed[slot].Heirloom ? level * 2.33f : proposed[slot].ItemLevel;

        ++count;
    }
    result.RawAverageItemLevel = sum / count;
    result.Valid = true;
    return result;
}
}
