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

#include "DBCStores.h"
#include "GameEventMgr.h"
#include "Item.h"
#include "Log.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include "Trainer.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>

namespace DungeonMaster::Gear
{
namespace
{
struct Source
{
    uint8 Level = 1;
    uint32 Classes = 0;
    uint32 Races = 0;
};

// Derived solely from loaded native stores. Reference item IDs, not templates or player pointers, survive calls.
using SourceCatalog = std::unordered_map<uint32, std::vector<Source>>;
SourceCatalog Sources;
using ReferenceKey = std::array<uint64_t, 9>;
std::map<ReferenceKey, std::array<ReferencePoint, SlotCount>> References;
bool CatalogLoaded = false;
uint64 CatalogRevision = 0;
std::array<uint32, 32> WeaponSkills = {};
std::array<uint32, 32> ArmorSkills = {};

void AddSource(SourceCatalog& sourceCatalog, uint32 entry, uint32 level, uint32 classes = 0, uint32 races = 0)
{
    if (!entry || level > 80 || !sObjectMgr->GetItemTemplate(entry))
        return;

    auto& sources = sourceCatalog[entry];
    for (auto& source : sources)
        if (source.Classes == classes && source.Races == races)
        {
            source.Level = uint8(std::min<uint32>(source.Level, std::max(level, 1u)));
            return;
        }

    sources.push_back({uint8(std::max(level, 1u)), classes, races});
}

void ReadLoot(SourceCatalog& sourceCatalog, LootStore const& store, uint32 lootId, uint32 minimumLevel,
              std::set<uint64>& path, uint8 depth = 0)
{
    auto const* loot = store.GetLootFor(lootId);
    uint64 const key = uint64(&store == &LootTemplates_Reference ? 1
        : &store == &LootTemplates_Gameobject ? 2 : 3) << 32 | lootId;
    if (!loot || depth >= 16 || !path.insert(key).second)
        return;

    std::vector<LootStoreItem const*> entries;
    std::vector<LootProbability> probabilities;
    loot->ForEachEntry([&](LootStoreItem const& item)
    {
        entries.push_back(&item);
        // A missing reference still consumes its native explicit group chance before Process fails.
        probabilities.push_back({item.groupid, item.chance, (item.lootmode & 1) != 0,
            item.reference || sObjectMgr->GetItemTemplate(item.itemid)});
    });
    auto const reachable = FirstRollReachability(probabilities);
    for (size_t i = 0; i < entries.size(); ++i)
    {
        auto const& item = *entries[i];
        if (!reachable[i] || (item.needs_quest && !item.reference) || !item.conditions.empty())
            continue;

        if (item.reference)
        {
            // Native Process truncates the reference multiplicator to an integer.
            if (item.maxcount * sWorld->getRate(RATE_DROP_ITEM_REFERENCED_AMOUNT) < 1)
                continue;

            if (!item.groupid && item.chance < 100 && store.IsRatesAllowed()
                && sWorld->getRate(RATE_DROP_ITEM_REFERENCED) <= 0)
                continue;

            int64 const reference = item.reference;
            ReadLoot(sourceCatalog, LootTemplates_Reference, uint32(reference < 0 ? -reference : reference),
                     minimumLevel, path, uint8(depth + 1));
        }
        else
        {
            auto const* itemTemplate = sObjectMgr->GetItemTemplate(item.itemid);
            static std::array<ServerConfigs, 7> const rates = {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL,
                RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE, RATE_DROP_ITEM_EPIC, RATE_DROP_ITEM_LEGENDARY,
                RATE_DROP_ITEM_ARTIFACT};
            if (itemTemplate && !item.groupid && item.chance < 100 && store.IsRatesAllowed()
                && itemTemplate->Quality < rates.size() && sWorld->getRate(rates[itemTemplate->Quality]) <= 0)
                continue;

            AddSource(sourceCatalog, item.itemid, minimumLevel);
        }
    }
    path.erase(key);
}

bool PrecedingMap(uint32 mapId)
{
    auto const* map = sMapStore.LookupEntry(mapId);
    return map && !map->IsRaid() && !map->IsBattlegroundOrArena() && map->Expansion() <= 2;
}

uint32 MapMinimum(std::unordered_map<uint32, uint32> const& mapMinimums, uint32 mapId)
{
    auto const found = mapMinimums.find(mapId);
    return found == mapMinimums.end() ? 1 : found->second;
}

uint32 QuestMinimum(Quest const* quest, uint8 depth = 0)
{
    if (!quest || depth >= 16 || quest->IsRaidQuest(RAID_DIFFICULTY_10MAN_NORMAL)
        || quest->IsSeasonal() || quest->GetEventIdForQuest())
        return 81;

    uint32 minimum = std::max(quest->GetMinLevel(), 1u);
    if (quest->GetQuestLevel() > 5)
        minimum = std::max(minimum, uint32(quest->GetQuestLevel() - 5));

    int64 const previous = quest->GetPrevQuestId();
    if (previous)
        minimum = std::max(minimum, QuestMinimum(
            sObjectMgr->GetQuestTemplate(uint32(previous < 0 ? -previous : previous)), uint8(depth + 1)));

    return minimum;
}

void AddQuest(SourceCatalog& sourceCatalog, uint32 questId, uint32 starterLevel)
{
    auto const* quest = sObjectMgr->GetQuestTemplate(questId);
    uint32 const minimum = std::max(QuestMinimum(quest), starterLevel);
    if (!quest || minimum > 80 || quest->GetRequiredSkill())
        return;

    for (uint32 entry : quest->RewardItemId)
        AddSource(sourceCatalog, entry, minimum, quest->GetRequiredClasses(), quest->GetAllowableRaces());

    for (uint32 entry : quest->RewardChoiceItemId)
        AddSource(sourceCatalog, entry, minimum, quest->GetRequiredClasses(), quest->GetAllowableRaces());
}

void ReadCraftSpell(SourceCatalog& sourceCatalog, uint32 spellId, std::set<uint32>& path, uint8 depth = 0)
{
    auto const* spell = sSpellMgr->GetSpellInfo(spellId);
    if (!spell || depth >= 4 || !path.insert(spellId).second)
        return;

    for (auto const& effect : spell->GetEffects())
    {
        if ((effect.Effect == SPELL_EFFECT_CREATE_ITEM || effect.Effect == SPELL_EFFECT_CREATE_ITEM_2)
            && effect.ItemType > 0)
            if (auto const* item = sObjectMgr->GetItemTemplate(effect.ItemType))
                AddSource(sourceCatalog, item->ItemId, std::max(item->RequiredLevel, 1u));

        if (effect.Effect == SPELL_EFFECT_LEARN_SPELL && effect.TriggerSpell)
            ReadCraftSpell(sourceCatalog, effect.TriggerSpell, path, uint8(depth + 1));
    }
    path.erase(spellId);
}

void AddStat(Components& c, uint32 type, double value)
{
    if (!std::isfinite(value) || value == 0)
        return;

    switch (type)
    {
        case ITEM_MOD_MANA: c.Mana += value; break;
        case ITEM_MOD_HEALTH: c.Health += value; break;
        case ITEM_MOD_AGILITY: c.Agility += value; break;
        case ITEM_MOD_STRENGTH: c.Strength += value; break;
        case ITEM_MOD_INTELLECT: c.Intellect += value; break;
        case ITEM_MOD_SPIRIT: c.Spirit += value; break;
        case ITEM_MOD_STAMINA: c.Stamina += value; break;
        case ITEM_MOD_DEFENSE_SKILL_RATING: c.Defense += value; break;
        case ITEM_MOD_DODGE_RATING: c.Dodge += value; break;
        case ITEM_MOD_PARRY_RATING: c.Parry += value; break;
        case ITEM_MOD_BLOCK_RATING: c.Block += value; break;
        case ITEM_MOD_HIT_MELEE_RATING: c.MeleeHit += value; break;
        case ITEM_MOD_HIT_RANGED_RATING: c.RangedHit += value; break;
        case ITEM_MOD_HIT_SPELL_RATING: c.SpellHit += value; break;
        case ITEM_MOD_CRIT_MELEE_RATING: c.MeleeCrit += value; break;
        case ITEM_MOD_CRIT_RANGED_RATING: c.RangedCrit += value; break;
        case ITEM_MOD_CRIT_SPELL_RATING: c.SpellCrit += value; break;
        case ITEM_MOD_HASTE_MELEE_RATING: c.MeleeHaste += value; break;
        case ITEM_MOD_HASTE_RANGED_RATING: c.RangedHaste += value; break;
        case ITEM_MOD_HASTE_SPELL_RATING: c.SpellHaste += value; break;
        case ITEM_MOD_HIT_RATING: c.MeleeHit += value; c.RangedHit += value; c.SpellHit += value; break;
        case ITEM_MOD_CRIT_RATING: c.MeleeCrit += value; c.RangedCrit += value; c.SpellCrit += value; break;
        case ITEM_MOD_HASTE_RATING: c.MeleeHaste += value; c.RangedHaste += value; c.SpellHaste += value; break;
        case ITEM_MOD_EXPERTISE_RATING: c.Expertise += value; break;
        case ITEM_MOD_ATTACK_POWER: c.AttackPower += value; break;
        case ITEM_MOD_RANGED_ATTACK_POWER: c.RangedAttackPower += value; break;
        case ITEM_MOD_SPELL_HEALING_DONE: case ITEM_MOD_SPELL_DAMAGE_DONE:
        case ITEM_MOD_SPELL_POWER: c.SpellPower += value; break;
        case ITEM_MOD_MANA_REGENERATION: c.ManaRegen += value; break;
        case ITEM_MOD_ARMOR_PENETRATION_RATING: c.ArmorPenetration += value; break;
        case ITEM_MOD_BLOCK_VALUE: c.BlockValue += value; break;
        default: break;
    }
}

void AddRating(Components& c, uint32 mask, double value)
{
    static std::array<std::pair<CombatRating, uint32>, 14> const ratings = {{{CR_DEFENSE_SKILL,
        ITEM_MOD_DEFENSE_SKILL_RATING}, {CR_DODGE, ITEM_MOD_DODGE_RATING}, {CR_PARRY, ITEM_MOD_PARRY_RATING},
        {CR_BLOCK, ITEM_MOD_BLOCK_RATING}, {CR_HIT_MELEE, ITEM_MOD_HIT_MELEE_RATING},
        {CR_HIT_RANGED, ITEM_MOD_HIT_RANGED_RATING}, {CR_HIT_SPELL, ITEM_MOD_HIT_SPELL_RATING},
        {CR_CRIT_MELEE, ITEM_MOD_CRIT_MELEE_RATING}, {CR_CRIT_RANGED, ITEM_MOD_CRIT_RANGED_RATING},
        {CR_CRIT_SPELL, ITEM_MOD_CRIT_SPELL_RATING}, {CR_HASTE_MELEE, ITEM_MOD_HASTE_MELEE_RATING},
        {CR_HASTE_RANGED, ITEM_MOD_HASTE_RANGED_RATING}, {CR_HASTE_SPELL, ITEM_MOD_HASTE_SPELL_RATING},
        {CR_EXPERTISE, ITEM_MOD_EXPERTISE_RATING}}};
    for (auto const& [rating, stat] : ratings)
        if (mask & (1u << rating))
            AddStat(c, stat, value);
}

void ReadSpell(Components& c, uint32 spellId, Role role, double uptime = 1, uint8 depth = 0)
{
    auto const* spell = sSpellMgr->GetSpellInfo(spellId);
    if (!spell || depth >= 4)
        return;

    bool const caster = role == Role::Healer || role == Role::SpellDamage;
    for (auto const& effect : spell->GetEffects())
    {
        double const value = effect.CalcValue() * uptime;
        switch (effect.ApplyAuraName)
        {
            case SPELL_AURA_MOD_STAT:
                if (effect.MiscValue < 0)
                    for (uint32 stat : {ITEM_MOD_STRENGTH, ITEM_MOD_AGILITY, ITEM_MOD_STAMINA,
                        ITEM_MOD_INTELLECT, ITEM_MOD_SPIRIT})
                        AddStat(c, stat, value);
                else
                {
                    static std::array<uint32, 5> const stats = {ITEM_MOD_STRENGTH, ITEM_MOD_AGILITY,
                        ITEM_MOD_STAMINA, ITEM_MOD_INTELLECT, ITEM_MOD_SPIRIT};
                    if (uint32(effect.MiscValue) < stats.size())
                        AddStat(c, stats[effect.MiscValue], value);
                }
                break;
            case SPELL_AURA_MOD_RATING: AddRating(c, uint32(effect.MiscValue), value); break;
            case SPELL_AURA_MOD_ATTACK_POWER: c.AttackPower += value; break;
            case SPELL_AURA_MOD_RANGED_ATTACK_POWER: c.RangedAttackPower += value; break;
            case SPELL_AURA_MOD_HEALING_DONE: if (role == Role::Healer) c.SpellPower += value; break;
            case SPELL_AURA_MOD_DAMAGE_DONE:
                if (caster && (effect.MiscValue & SPELL_SCHOOL_MASK_MAGIC)) c.SpellPower += value;
                break;
            case SPELL_AURA_MOD_INCREASE_HEALTH: c.Health += value; break;
            case SPELL_AURA_MOD_INCREASE_ENERGY: if (effect.MiscValue == POWER_MANA) c.Mana += value; break;
            case SPELL_AURA_MOD_POWER_REGEN: if (effect.MiscValue == POWER_MANA) c.ManaRegen += value; break;
            case SPELL_AURA_MOD_RESISTANCE:
                if (effect.MiscValue & SPELL_SCHOOL_MASK_NORMAL) c.Armor += value;
                break;
            case SPELL_AURA_MOD_SHIELD_BLOCKVALUE: c.BlockValue += value; break;
            default: break;
        }
        if (effect.Effect == SPELL_EFFECT_SCHOOL_DAMAGE && role != Role::Healer)
            c.ExtraOffense += std::clamp(value, 0.0, 5000.0) * 0.1;

        if (effect.Effect == SPELL_EFFECT_HEAL && role == Role::Healer)
            c.ExtraOffense += std::clamp(value, 0.0, 5000.0) * 0.1;

        if (effect.TriggerSpell)
            ReadSpell(c, effect.TriggerSpell, role, uptime * 0.2, uint8(depth + 1));
    }
}

Components TemplateComponents(ItemTemplate const& item, uint8 level, Role role)
{
    Components c;
    auto const* distribution = sScalingStatDistributionStore.LookupEntry(item.ScalingStatDistribution);
    uint32 const effectiveLevel = distribution ? EffectiveScalingLevel(level, distribution->MaxLevel) : level;
    auto const* scaling = item.ScalingStatValue ? sScalingStatValuesStore.LookupEntry(effectiveLevel) : nullptr;
    if ((item.ScalingStatDistribution && (!distribution || !distribution->MaxLevel))
        || (item.ScalingStatValue && !scaling))
    {
        c.ExtraOffense = std::numeric_limits<double>::quiet_NaN();
        return c;
    }
    if (scaling && distribution)
    {
        for (uint8 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
            if (distribution->StatMod[i] >= 0)
                AddStat(c, uint32(distribution->StatMod[i]),
                    ScalingStatAmount(scaling->getssdMultiplier(item.ScalingStatValue), distribution->Modifier[i]));
    }
    else
        for (uint8 i = 0; i < std::min<uint32>(item.StatsCount, MAX_ITEM_PROTO_STATS); ++i)
            AddStat(c, item.ItemStat[i].ItemStatType, item.ItemStat[i].ItemStatValue);

    c.Armor = item.Armor;
    if (scaling && scaling->getArmorMod(item.ScalingStatValue))
        c.Armor = scaling->getArmorMod(item.ScalingStatValue);

    c.BlockValue = item.Block;
    c.WeaponDps = scaling && scaling->getDPSMod(item.ScalingStatValue)
        ? scaling->getDPSMod(item.ScalingStatValue) : item.getDPS();
    c.FeralAttackPower = item.getFeralBonus(scaling ? scaling->getDPSMod(item.ScalingStatValue) : 0);
    if (scaling)
        c.FeralAttackPower += scaling->getFeralBonus(item.ScalingStatValue);
    if (scaling)
        c.SpellPower += scaling->getSpellBonus(item.ScalingStatValue);

    for (auto const& spell : item.Spells)
        if (spell.SpellId > 0)
        {
            double const uptime = spell.SpellTrigger == ITEM_SPELLTRIGGER_ON_EQUIP ? 1
                : spell.SpellTrigger == ITEM_SPELLTRIGGER_CHANCE_ON_HIT ? 0.15
                : spell.SpellTrigger == ITEM_SPELLTRIGGER_ON_USE ? 0.1 : 0;
            if (uptime)
                ReadSpell(c, uint32(spell.SpellId), role, uptime);
        }

    return c;
}

uint32 EnchantmentAmount(Item const& item, SpellItemEnchantmentEntry const& enchant, uint8 effect)
{
    if (enchant.amount[effect] || item.GetItemRandomPropertyId() >= 0)
        return enchant.amount[effect];

    int64 const property = item.GetItemRandomPropertyId();
    auto const* suffix = sItemRandomSuffixStore.LookupEntry(uint32(-property));
    if (suffix)
        for (uint8 i = 0; i < MAX_ITEM_ENCHANTMENT_EFFECTS; ++i)
            if (suffix->Enchantment[i] == enchant.ID)
                return uint32(uint64(suffix->AllocationPct[i]) * item.GetItemSuffixFactor() / 10000);

    return 0;
}

std::array<uint32, 4> CountGemColors(std::array<Item const*, SlotCount> const& items)
{
    std::array<uint32, 4> colors = {};
    for (Item const* item : items)
        if (item && !item->IsBroken())
            for (uint8 slot = SOCK_ENCHANTMENT_SLOT; slot <= SOCK_ENCHANTMENT_SLOT_3; ++slot)
            {
                auto const* enchant = sSpellItemEnchantmentStore.LookupEntry(
                    item->GetEnchantmentId(EnchantmentSlot(slot)));
                auto const* gem = enchant ? sObjectMgr->GetItemTemplate(enchant->GemID) : nullptr;
                auto const* properties = gem ? sGemPropertiesStore.LookupEntry(gem->GemProperties) : nullptr;
                if (properties)
                    for (uint8 color = 0; color < colors.size(); ++color)
                        if (properties->color & (1u << color))
                            ++colors[color];
            }

    return colors;
}

bool FitsMeta(uint32 conditionId, std::array<uint32, 4> const& colors)
{
    if (!conditionId)
        return true;

    auto const* condition = sSpellItemEnchantmentConditionStore.LookupEntry(conditionId);
    if (!condition)
        return false;

    std::vector<GemRule> rules;
    for (uint8 i = 0; i < 5; ++i)
        rules.push_back({condition->Color[i], condition->Comparator[i], condition->CompareColor[i],
            condition->Value[i]});

    return MetaConditionsMet(colors, rules);
}

void ReadEnchantment(Components& c, Item const& item, SpellItemEnchantmentEntry const& enchant, Role role)
{
    for (uint8 i = 0; i < MAX_SPELL_ITEM_ENCHANTMENT_EFFECTS; ++i)
    {
        double const amount = EnchantmentAmount(item, enchant, i);
        switch (enchant.type[i])
        {
            case ITEM_ENCHANTMENT_TYPE_STAT: AddStat(c, enchant.spellid[i], amount); break;
            case ITEM_ENCHANTMENT_TYPE_DAMAGE:
                if (item.GetTemplate()->Delay) c.WeaponDps += amount * 1000 / item.GetTemplate()->Delay;
                break;
            case ITEM_ENCHANTMENT_TYPE_RESISTANCE: if (!enchant.spellid[i]) c.Armor += amount; break;
            case ITEM_ENCHANTMENT_TYPE_EQUIP_SPELL: ReadSpell(c, enchant.spellid[i], role); break;
            case ITEM_ENCHANTMENT_TYPE_COMBAT_SPELL: ReadSpell(c, enchant.spellid[i], role, 0.15); break;
            default: break;
        }
    }
}

bool EnchantmentUsable(Player const& player, Item const& item, uint8 slot,
    SpellItemEnchantmentEntry const& enchant, std::array<uint32, 4> const& colors)
{
    if (enchant.requiredLevel > player.GetLevel()
        || (enchant.requiredSkill && player.GetSkillValue(enchant.requiredSkill) < enchant.requiredSkillValue)
        || !FitsMeta(enchant.EnchantmentCondition, colors))
        return false;

    if (slot >= SOCK_ENCHANTMENT_SLOT && slot <= SOCK_ENCHANTMENT_SLOT_3
        && !item.GetTemplate()->Socket[slot - SOCK_ENCHANTMENT_SLOT].Color)
    {
        auto const* prismatic = sSpellItemEnchantmentStore.LookupEntry(
            item.GetEnchantmentId(PRISMATIC_ENCHANTMENT_SLOT));
        if (!prismatic || (prismatic->requiredSkill
            && player.GetSkillValue(prismatic->requiredSkill) < prismatic->requiredSkillValue))
            return false;
    }
    return true;
}

ItemPoint ReadItem(Player const& player, Item const* item, uint8 slot, Role role,
    std::array<uint32, 4> const& colors)
{
    ItemPoint point;
    if (!item || !item->GetTemplate())
        return point;

    auto const& proto = *item->GetTemplate();
    point.Entry = item->GetEntry();
    point.Present = true;
    point.Broken = item->IsBroken();
    point.TwoHand = proto.InventoryType == INVTYPE_2HWEAPON;
    point.Shield = proto.InventoryType == INVTYPE_SHIELD;
    Components base = TemplateComponents(proto, player.GetLevel(), role);
    Components enhancement;
    uint64 hash = MixFingerprint(1469598103934665603ULL, item->GetGUID().GetRawValue());
    hash = MixFingerprint(hash, uint32(item->GetItemRandomPropertyId()));
    hash = MixFingerprint(hash, item->GetItemSuffixFactor());
    for (uint8 enchantSlot = 0; enchantSlot < MAX_ENCHANTMENT_SLOT; ++enchantSlot)
    {
        if (enchantSlot == TEMP_ENCHANTMENT_SLOT)
            continue;

        uint32 const id = item->GetEnchantmentId(EnchantmentSlot(enchantSlot));
        hash = MixFingerprint(hash, id);
        auto const* enchant = sSpellItemEnchantmentStore.LookupEntry(id);
        if (!enchant || !EnchantmentUsable(player, *item, enchantSlot, *enchant, colors))
            continue;

        // Native random-property slots form the item itself, not the capped purchased enhancements.
        ReadEnchantment(enchantSlot >= PROP_ENCHANTMENT_SLOT_0 ? base : enhancement, *item, *enchant, role);
    }
    point.Base = ScoreComponents(base, player.getClass(), role, slot);
    point.Enhancement = ScoreComponents(enhancement, player.getClass(), role, slot);
    point.Fingerprint = hash;
    return point;
}

Layout ResolveLayout(Player const& player, std::array<Item const*, SlotCount> const& items, Role role)
{
    if (role == Role::RangedDamage)
        return Layout::Ranged;

    if (role == Role::Tank && (player.getClass() == 1 || player.getClass() == 2))
        return Layout::Shield;

    if (items[15] && items[15]->GetTemplate()->InventoryType == INVTYPE_2HWEAPON
        && !(player.CanTitanGrip() && items[16]))
        return Layout::TwoHand;

    if (role == Role::SpellDamage || role == Role::Healer)
        return Layout::OneHandFocus;

    if (player.CanDualWield())
        return Layout::DualWield;

    return Layout::OneHand;
}

bool MatchesSlot(ItemTemplate const& item, uint8 slot, Layout layout, Player const& player)
{
    if (slot == EQUIPMENT_SLOT_MAINHAND)
    {
        if (layout == Layout::TwoHand)
            return item.InventoryType == INVTYPE_2HWEAPON;

        if (layout == Layout::DualWield && player.CanTitanGrip() && item.InventoryType == INVTYPE_2HWEAPON)
            return item.SubClass == ITEM_SUBCLASS_WEAPON_AXE2 || item.SubClass == ITEM_SUBCLASS_WEAPON_MACE2
                || item.SubClass == ITEM_SUBCLASS_WEAPON_SWORD2;

        return item.InventoryType == INVTYPE_WEAPON || item.InventoryType == INVTYPE_WEAPONMAINHAND
            || (layout == Layout::Ranged && item.InventoryType == INVTYPE_2HWEAPON);
    }
    if (slot == EQUIPMENT_SLOT_OFFHAND)
    {
        if (layout == Layout::TwoHand || layout == Layout::OneHand)
            return false;

        if (layout == Layout::Shield)
            return item.InventoryType == INVTYPE_SHIELD;

        if (layout == Layout::DualWield || (layout == Layout::Ranged && player.CanDualWield()))
            return item.InventoryType == INVTYPE_WEAPON || item.InventoryType == INVTYPE_WEAPONOFFHAND
                || (player.CanTitanGrip() && item.InventoryType == INVTYPE_2HWEAPON
                    && (item.SubClass == ITEM_SUBCLASS_WEAPON_AXE2 || item.SubClass == ITEM_SUBCLASS_WEAPON_MACE2
                        || item.SubClass == ITEM_SUBCLASS_WEAPON_SWORD2));

        return item.InventoryType == INVTYPE_HOLDABLE || item.InventoryType == INVTYPE_SHIELD;
    }
    if (slot == EQUIPMENT_SLOT_RANGED)
        return item.InventoryType == INVTYPE_RANGED || item.InventoryType == INVTYPE_RANGEDRIGHT
            || item.InventoryType == INVTYPE_THROWN || item.InventoryType == INVTYPE_RELIC;

    static std::array<uint32, 15> const types = {INVTYPE_HEAD, INVTYPE_NECK, INVTYPE_SHOULDERS, INVTYPE_BODY,
        INVTYPE_CHEST, INVTYPE_WAIST, INVTYPE_LEGS, INVTYPE_FEET, INVTYPE_WRISTS, INVTYPE_HANDS,
        INVTYPE_FINGER, INVTYPE_FINGER, INVTYPE_TRINKET, INVTYPE_TRINKET, INVTYPE_CLOAK};
    return slot < types.size() && (item.InventoryType == types[slot]
        || (slot == EQUIPMENT_SLOT_CHEST && item.InventoryType == INVTYPE_ROBE));
}

bool Available(ItemTemplate const& item, Player const& player)
{
    if (item.RequiredLevel > player.GetLevel() || item.Quality < ITEM_QUALITY_NORMAL
        || item.Quality > ITEM_QUALITY_RARE || item.ScalingStatDistribution || item.RequiredHonorRank
        || item.RequiredCityRank || item.RequiredReputationFaction || item.RequiredSkill || item.RequiredSpell
        || item.HolidayId || item.Map || item.Area || item.Duration || item.HasFlag(ITEM_FLAG_CONJURED)
        || item.HasFlag(ITEM_FLAG_DEPRECATED)
        || item.RandomProperty || item.RandomSuffix || player.CanUseItem(&item) != EQUIP_ERR_OK
        || (item.GetSkill() && !player.HasSkill(item.GetSkill())))
        return false;

    // Reference precedes the generated difficulty: ordinary leveling equipment, then normal level-80 gear.
    uint32 const ceiling = player.GetLevel() == 80 ? 200 : player.GetLevel() < 58 ? player.GetLevel() + 15
        : player.GetLevel() <= 60 ? 90 : player.GetLevel() < 68 ? 120
        : player.GetLevel() <= 70 ? 170 : 200;
    if (item.ItemLevel > ceiling)
        return false;

    auto const sources = Sources.find(item.ItemId);
    if (sources == Sources.end())
        return false;

    uint32 const classMask = 1u << (player.getClass() - 1);
    uint32 const raceMask = 1u << (player.getRace() - 1);
    for (auto const& source : sources->second)
        if (source.Level <= player.GetLevel() && (!source.Classes || (source.Classes & classMask))
            && (!source.Races || (source.Races & raceMask)))
            return true;

    return false;
}

uint8 SupportedArmor(Player const& player)
{
    uint8 armor = RecommendedArmorSubclass(player.getClass(), player.GetLevel());
    while (armor > 1 && ArmorSkills[armor] && !player.HasSkill(ArmorSkills[armor]))
        --armor;

    return armor;
}

bool ArmorPiece(ItemTemplate const& item)
{
    return item.Class == ITEM_CLASS_ARMOR && item.SubClass >= ITEM_SUBCLASS_ARMOR_CLOTH
        && item.SubClass <= ITEM_SUBCLASS_ARMOR_PLATE && item.InventoryType != INVTYPE_CLOAK
        && item.InventoryType != INVTYPE_SHIELD && item.InventoryType != INVTYPE_HOLDABLE;
}

ReferenceKey MakeReferenceKey(Player const& player, uint8 tree, Role role, Layout layout)
{
    uint32 weapons = 0;
    uint32 armor = 0;
    for (uint8 subclass = 0; subclass < 32; ++subclass)
    {
        if (!WeaponSkills[subclass] || player.HasSkill(WeaponSkills[subclass])) weapons |= 1u << subclass;
        if (!ArmorSkills[subclass] || player.HasSkill(ArmorSkills[subclass])) armor |= 1u << subclass;
    }

    return {player.GetLevel(), player.getClass(), player.getRace(), tree, uint8(role), uint8(layout),
        weapons, armor, player.CanTitanGrip()};
}

std::array<ReferencePoint, SlotCount> const& ReferenceFor(Player const& player, uint8 tree, Role role, Layout layout)
{
    ReferenceKey const key = MakeReferenceKey(player, tree, role, layout);
    if (auto found = References.find(key); found != References.end())
        return found->second;

    std::array<ReferencePoint, SlotCount> reference;
    std::array<std::vector<std::pair<uint32, Budget>>, SlotCount> candidates;
    uint32 const minimum = player.GetLevel() > 10 ? player.GetLevel() - 10 : 0;
    for (auto const& [entry, source] : Sources)
    {
        auto const* item = sObjectMgr->GetItemTemplate(entry);
        if (!item || !Available(*item, player))
            continue;

        for (uint8 slot = 0; slot < SlotCount; ++slot)
        {
            if (slot == EQUIPMENT_SLOT_BODY || slot == EQUIPMENT_SLOT_TABARD
                || !MatchesSlot(*item, slot, layout, player))
                continue;

            Budget const budget = ScoreComponents(TemplateComponents(*item, player.GetLevel(), role),
                player.getClass(), role, slot);
            if (budget.Offense + budget.Durability > 0)
                candidates[slot].push_back({entry, budget});
        }
    }
    for (uint8 slot = 0; slot < SlotCount; ++slot)
    {
        auto& choices = candidates[slot];
        if (choices.empty())
            continue;

        // Prefer recent uncommon equipment. Sparse early jewelry/relic slots use an actual older or rare source.
        auto rank = [&](std::pair<uint32, Budget> const& candidate)
        {
            uint32 const entry = candidate.first;
            auto const* item = sObjectMgr->GetItemTemplate(entry);
            uint32 const recent = item->RequiredLevel >= minimum ? 0 : 4;
            uint32 const quality = item->Quality == ITEM_QUALITY_UNCOMMON ? 0
                : item->Quality == ITEM_QUALITY_RARE ? 1 : 2;
            uint32 const useful = candidate.second.Offense <= 0 && role != Role::Tank ? 8 : 0;
            uint32 const armor = role == Role::Tank && ArmorPiece(*item)
                && item->SubClass < SupportedArmor(player) ? 16 : 0;
            return recent + quality + useful + armor;
        };
        uint32 bestRank = 99;
        for (auto const& candidate : choices)
            bestRank = std::min(bestRank, rank(candidate));

        std::erase_if(choices, [&](auto const& candidate) { return rank(candidate) != bestRank; });
        std::sort(choices.begin(), choices.end(), [](auto const& left, auto const& right)
        {
            double const a = std::sqrt((left.second.Offense + 1) * (left.second.Durability + 1));
            double const b = std::sqrt((right.second.Offense + 1) * (right.second.Durability + 1));
            return a != b ? a < b : left.first < right.first;
        });
        auto const& selected = choices[(choices.size() - 1) / 2];
        reference[slot].Expected = true;
        reference[slot].Entry = selected.first;
        reference[slot].Fingerprint = MixFingerprint(1469598103934665603ULL, selected.first);
        reference[slot].Value = selected.second;
        reference[slot].Weight = slot == EQUIPMENT_SLOT_MAINHAND ? 2 : slot == EQUIPMENT_SLOT_RANGED
            ? (role == Role::RangedDamage ? 2 : 0.25) : 1;
    }

    if (References.size() >= 8192)
        References.clear();

    return References.emplace(key, reference).first->second;
}

void CanonicalWeaponReference(MemberPoints& member, Player const& player)
{
    // Both legal weapon layouts share one denominator. Removing an off-hand or switching layouts cannot
    // lower the reference and thereby masquerade as an upgrade during a frozen pull.
    ReferencePoint best;
    double bestScore = -1;
    for (Layout layout : {Layout::TwoHand, Layout::OneHandFocus, Layout::DualWield, Layout::Shield,
        Layout::OneHand})
    {
        bool const shieldTank = member.CombatRole == Role::Tank
            && (player.getClass() == CLASS_WARRIOR || player.getClass() == CLASS_PALADIN);
        bool const caster = member.CombatRole == Role::Healer || member.CombatRole == Role::SpellDamage;
        if ((shieldTank && layout != Layout::Shield)
            || (!shieldTank && layout == Layout::Shield)
            || (layout == Layout::DualWield && (!player.CanDualWield() || caster))
            || (layout == Layout::OneHandFocus && !caster))
            continue;

        auto const& reference = ReferenceFor(player, member.PrimaryTree, member.CombatRole, layout);
        if (!reference[15].Expected)
            continue;

        ReferencePoint combined = reference[15];
        if (reference[16].Expected)
        {
            combined.Value.Offense += reference[16].Value.Offense;
            combined.Value.Durability += reference[16].Value.Durability;
            combined.Fingerprint = MixFingerprint(combined.Fingerprint, reference[16].Entry);
        }
        double const score = std::sqrt((combined.Value.Offense + 1) * (combined.Value.Durability + 1));
        if (score > bestScore)
        {
            bestScore = score;
            best = combined;
        }
    }
    if (best.Expected)
        member.References[15] = best;

    member.References[16].Expected = false;
    member.CombineWeaponSlots = true;
}

Assessment AssessEquipment(Player* player, Role requested, bool replacing, uint8 replacementSlot,
    Item const* replacement)
{
    Assessment failure;
    if (!player || !IsGearReferenceCatalogCurrent() || !ValidClass(player->getClass()) || !player->getRace() ||
        player->getRace() > 32 || !player->GetLevel() || player->GetLevel() > 80 ||
        (replacing && replacementSlot >= SlotCount))
    {
        failure.Failure = "The character or gear reference catalog is unavailable.";
        return failure;
    }
    std::array<Item const*, SlotCount> items;
    for (uint8 slot = 0; slot < SlotCount; ++slot)
        items[slot] = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);

    int8 swappedSource = -1;
    if (replacing)
    {
        std::array<uint64_t, SlotCount> identities = {};
        for (uint8 slot = 0; slot < SlotCount; ++slot)
            if (items[slot])
                identities[slot] = items[slot]->GetGUID().GetRawValue();

        auto plan = PlanEquipmentReplacement(identities, replacementSlot,
            replacement ? replacement->GetGUID().GetRawValue() : 0);
        if (!plan.Valid)
        {
            failure.Failure = "This equipment replacement has an incompatible source slot.";
            return failure;
        }
        swappedSource = plan.SourceSlot;
        if (swappedSource >= 0 && swappedSource != replacementSlot)
            items[swappedSource] = items[replacementSlot];

        items[replacementSlot] = replacement;
    }

    uint8 points[3] = {};
    player->GetTalentTreePoints(points);
    uint8 tree = player->GetMostPointsTalentTree();
    if (!points[0] && !points[1] && !points[2])
    {
        if (player->getClass() == CLASS_PALADIN) tree = 2;
        if (player->getClass() == CLASS_SHAMAN || player->getClass() == CLASS_DRUID) tree = 1;
    }
    Role role = requested == Role::Automatic ? ResolveRole(player->getClass(), tree,
        player->GetShapeshiftForm() == FORM_BEAR || player->GetShapeshiftForm() == FORM_DIREBEAR,
        player->HasAura(48263)) : requested;

    if (!ClassSupportsRole(player->getClass(), role))
    {
        failure.Failure = "The requested combat role is not valid for this class.";
        return failure;
    }
    Layout const layout = ResolveLayout(*player, items, role);
    if (replacing && replacement && (!replacement->GetTemplate()
        || !MatchesSlot(*replacement->GetTemplate(), replacementSlot, layout, *player)))
    {
        failure.Failure = "This item does not match the requested equipment slot.";
        return failure;
    }
    if (swappedSource >= 0 && swappedSource != replacementSlot && items[swappedSource]
        && !MatchesSlot(*items[swappedSource]->GetTemplate(), uint8(swappedSource), layout, *player))
    {
        failure.Failure = "The displaced item is not compatible with the source equipment slot.";
        return failure;
    }
    if (replacing && items[15] && items[15]->GetTemplate()->InventoryType == INVTYPE_2HWEAPON
        && items[16] && !player->CanTitanGrip())
    {
        failure.Failure = "This replacement requires a second weapon-slot change.";
        return failure;
    }
    MemberPoints member;
    member.Level = player->GetLevel();
    member.Class = player->getClass();
    member.PrimaryTree = tree;
    member.CombatRole = role;
    member.WeaponLayout = layout;
    float raw = 0;
    uint8 rawSlots = 0;
    for (uint8 slot = 0; slot < SlotCount; ++slot)
        if (slot != EQUIPMENT_SLOT_BODY && slot != EQUIPMENT_SLOT_TABARD
            && slot != EQUIPMENT_SLOT_OFFHAND && slot != EQUIPMENT_SLOT_RANGED)
        {
            if (items[slot])
                raw += items[slot]->GetTemplate()->Quality == ITEM_QUALITY_HEIRLOOM
                    ? player->GetLevel() * 2.33f : items[slot]->GetTemplate()->ItemLevel;

            ++rawSlots;
        }
    member.RawAverageItemLevel = raw / rawSlots;
    member.References = ReferenceFor(*player, tree, role, layout);
    CanonicalWeaponReference(member, *player);
    auto const colors = CountGemColors(items);
    for (uint8 slot = 0; slot < SlotCount; ++slot)
        member.Items[slot] = ReadItem(*player, items[slot], slot, role, colors);

    return Assess(member);
}
}

void ResetGearReferenceCache()
{
    References.clear();
    WeaponSkills.fill(0);
    ArmorSkills.fill(0);
    for (auto const& [entry, item] : *sObjectMgr->GetItemTemplateStore())
        if (item.SubClass < 32)
        {
            if (item.Class == ITEM_CLASS_WEAPON) WeaponSkills[item.SubClass] = item.GetSkill();
            if (item.Class == ITEM_CLASS_ARMOR) ArmorSkills[item.SubClass] = item.GetSkill();
        }
}

bool IsGearReferenceCatalogCurrent()
{
    return CatalogLoaded && CatalogRevision == sObjectMgr->GetSpawnDataRevision();
}

std::vector<uint8_t> GetGearSourceLevelsForTest(uint32_t itemEntry)
{
    std::vector<uint8_t> result;
    if (!IsGearReferenceCatalogCurrent())
        return result;
    if (auto found = Sources.find(itemEntry); found != Sources.end())
        for (auto const& source : found->second)
            result.push_back(source.Level);
    return result;
}

void RefreshGearReferenceCatalog()
{
    if (CatalogRevision != sObjectMgr->GetSpawnDataRevision())
        LoadGearReferenceCatalog();
}

void LoadGearReferenceCatalog()
{
    uint32 const started = getMSTime();
    uint64 const revision = sObjectMgr->GetSpawnDataRevision();
    SourceCatalog sourceCatalog;
    std::unordered_map<uint32, uint32> mapMinimums;
    for (uint32 i = 0; i < sLFGDungeonStore.GetNumRows(); ++i)
        if (auto const* dungeon = sLFGDungeonStore.LookupEntry(i); dungeon && !dungeon->Difficulty)
            mapMinimums[dungeon->MapID] = std::max(mapMinimums[dungeon->MapID], dungeon->MinLevel);
    std::map<uint32, uint32> creatureMinimums;
    std::map<uint32, uint32> objectMinimums;
    std::set<ObjectGuid::LowType> eventCreatures;
    std::set<ObjectGuid::LowType> eventObjects;
    for (auto const& event : sGameEventMgr->GameEventCreatureGuids)
        eventCreatures.insert(event.begin(), event.end());

    for (auto const& event : sGameEventMgr->GameEventGameobjectGuids)
        eventObjects.insert(event.begin(), event.end());

    for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
    {
        if (!PrecedingMap(data.mapid) || !(data.spawnMask & 1) || eventCreatures.contains(spawnId))
            continue;

        for (uint32 entry : sObjectMgr->GetSpawnEntryCandidates(SPAWN_TYPE_CREATURE, spawnId))
        {
            if (!entry)
                continue;

            uint32 const minimum = MapMinimum(mapMinimums, data.mapid);
            auto [found, inserted] = creatureMinimums.emplace(entry, minimum);
            if (!inserted)
                found->second = std::min(found->second, minimum);
        }
    }
    for (auto const& [spawnId, data] : sObjectMgr->GetAllGOData())
    {
        if (!PrecedingMap(data.mapid) || !(data.spawnMask & 1) || eventObjects.contains(spawnId))
            continue;

        for (uint32 entry : sObjectMgr->GetSpawnEntryCandidates(SPAWN_TYPE_GAMEOBJECT, spawnId))
        {
            uint32 const minimum = MapMinimum(mapMinimums, data.mapid);
            auto [found, inserted] = objectMinimums.emplace(entry, minimum);
            if (!inserted)
                found->second = std::min(found->second, minimum);
        }
    }
    for (auto const& [entry, minimum] : creatureMinimums)
    {
        auto const* creature = sObjectMgr->GetCreatureTemplate(entry);
        if (!creature)
            continue;

        std::set<uint64> path;
        ReadLoot(sourceCatalog, LootTemplates_Creature, creature->lootid,
                 std::max(minimum, uint32(creature->minlevel > 5 ? creature->minlevel - 5 : 1)), path);
        auto quests = sObjectMgr->GetCreatureQuestRelationBounds(entry);
        for (auto it = quests.first; it != quests.second; ++it)
            AddQuest(sourceCatalog, it->second, minimum);

        if (auto const* vendor = sObjectMgr->GetNpcVendorItemList(entry))
            for (auto const* sold : vendor->m_items)
                if (sold && !sold->ExtendedCost)
                    if (auto const* item = sObjectMgr->GetItemTemplate(sold->item))
                        AddSource(sourceCatalog, item->ItemId, std::max(item->RequiredLevel, minimum));

        if (auto const* trainer = sObjectMgr->GetTrainer(entry))
            for (auto const& spell : trainer->GetSpells())
            {
                std::set<uint32> spells;
                ReadCraftSpell(sourceCatalog, spell.SpellId, spells);
            }
    }
    for (auto const& [entry, minimum] : objectMinimums)
    {
        auto const* object = sObjectMgr->GetGameObjectTemplate(entry);
        if (!object)
            continue;

        if (object->type == GAMEOBJECT_TYPE_CHEST)
        {
            std::set<uint64> path;
            ReadLoot(sourceCatalog, LootTemplates_Gameobject, object->chest.lootId, minimum, path);
        }
        auto quests = sObjectMgr->GetGOQuestRelationBounds(entry);
        for (auto it = quests.first; it != quests.second; ++it)
            AddQuest(sourceCatalog, it->second, minimum);
    }
    // Native encounter credits include summoned bosses with no creature spawn row.
    for (uint32 i = 0; i < sDungeonEncounterStore.GetNumRows(); ++i)
        if (auto const* encounter = sDungeonEncounterStore.LookupEntry(i); encounter
            && !encounter->difficulty && PrecedingMap(encounter->mapId))
            if (auto const* list = sObjectMgr->GetDungeonEncounterList(encounter->mapId,
                DUNGEON_DIFFICULTY_NORMAL))
                for (auto const* credit : *list)
                    if (credit && credit->creditType == ENCOUNTER_CREDIT_KILL_CREATURE)
                        if (auto const* creature = sObjectMgr->GetCreatureTemplate(credit->creditEntry))
                        {
                            std::set<uint64> path;
                            ReadLoot(sourceCatalog, LootTemplates_Creature, creature->lootid,
                                     std::max(MapMinimum(mapMinimums, encounter->mapId),
                                              uint32(creature->minlevel > 5 ? creature->minlevel - 5 : 1)),
                                     path);
                        }

    // A craft recipe itself needs a concrete spawned loot/vendor/quest source first.
    std::vector<uint32> recipes;
    for (auto const& [entry, sources] : sourceCatalog)
        if (auto const* item = sObjectMgr->GetItemTemplate(entry); item && item->Class == ITEM_CLASS_RECIPE)
            recipes.push_back(entry);

    std::sort(recipes.begin(), recipes.end());
    for (uint32 entry : recipes)
        for (auto const& spell : sObjectMgr->GetItemTemplate(entry)->Spells)
            if (spell.SpellId > 0)
            {
                std::set<uint32> spells;
                ReadCraftSpell(sourceCatalog, uint32(spell.SpellId), spells);
            }

    if (revision != sObjectMgr->GetSpawnDataRevision())
        return;

    Sources.swap(sourceCatalog);
    ResetGearReferenceCache();
    CatalogRevision = revision;
    CatalogLoaded = !Sources.empty();
    LOG_INFO("module", "DungeonMaster: source-backed gear reference catalog loaded ({} item IDs) in {} ms.",
             Sources.size(), GetMSTimeDiffToNow(started));
}

Assessment AssessPlayerGear(Player* player, Role requested)
{
    return AssessEquipment(player, requested, false, 0, nullptr);
}

Assessment AssessPlayerGearWithReplacement(Player* player, uint8_t slot, Item const* replacement, Role requested)
{
    return AssessEquipment(player, requested, true, slot, replacement);
}

RawItemLevelAssessment AssessPlayerRawItemLevelWithReplacement(Player const* player, uint8_t slot,
    Item const* replacement)
{
    RawItemLevelAssessment failure;
    if (!player || slot >= SlotCount)
    {
        failure.Failure = "The character or equipment slot is invalid.";
        return failure;
    }
    auto raw = [](Item const* item)
    {
        if (!item || !item->GetTemplate())
            return RawItemPoint{};

        return RawItemPoint{item->GetGUID().GetRawValue(), item->GetTemplate()->ItemLevel,
            item->GetTemplate()->Quality == ITEM_QUALITY_HEIRLOOM,
            item->GetTemplate()->InventoryType == INVTYPE_2HWEAPON};
    };
    std::array<RawItemPoint, SlotCount> items;
    for (uint8 equipmentSlot = 0; equipmentSlot < SlotCount; ++equipmentSlot)
    {
        Item const* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, equipmentSlot);
        if (item && !item->GetTemplate())
        {
            failure.Failure = "An equipped item template is unavailable.";
            return failure;
        }
        items[equipmentSlot] = raw(item);
    }
    auto result = AssessRawItemLevelReplacement(player->GetLevel(), items, slot, raw(replacement),
        player->CanTitanGrip());
    if (!result.Valid)
        return result;

    auto compatible = [&](Item const* item, uint8 destination)
    {
        if (!item)
            return true;

        if (!item->GetTemplate())
            return false;

        Layout layout = Layout::Ranged; // Mainhand accepts legal 1H/2H; ranged and armor use their native slot types.
        if (destination == EQUIPMENT_SLOT_OFFHAND)
        {
            uint32 const type = item->GetTemplate()->InventoryType;
            if (type == INVTYPE_SHIELD || type == INVTYPE_HOLDABLE)
                layout = Layout::OneHandFocus;
            else if (player->CanDualWield())
                layout = Layout::DualWield;
            else
                return false;
        }
        return MatchesSlot(*item->GetTemplate(), destination, layout, *player);
    };
    if (!compatible(replacement, slot) || (result.SourceSlot >= 0 && result.SourceSlot != slot
        && !compatible(player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot), uint8(result.SourceSlot))))
    {
        result.Valid = false;
        result.Failure = "The replacement or displaced item does not match its equipment slot.";
    }
    return result;
}

bool IsUsefulEquipment(Player const* player, ItemTemplate const* item)
{
    if (!player || !item || !ValidClass(player->getClass())
        || (item->Class != ITEM_CLASS_WEAPON && item->Class != ITEM_CLASS_ARMOR))
        return false;

    uint8 tree = player->GetMostPointsTalentTree();
    uint8 points[3] = {};
    player->GetTalentTreePoints(points);
    if (!points[0] && !points[1] && !points[2])
    {
        if (player->getClass() == CLASS_PALADIN) tree = 2;
        if (player->getClass() == CLASS_SHAMAN || player->getClass() == CLASS_DRUID) tree = 1;
    }
    Role const role = ResolveRole(player->getClass(), tree,
        player->GetShapeshiftForm() == FORM_BEAR || player->GetShapeshiftForm() == FORM_DIREBEAR,
        player->HasAura(48263));
    if (role == Role::Tank && ArmorPiece(*item) && item->SubClass < SupportedArmor(*player))
        return false;

    // Relics commonly modify a class ability instead of exposing flat item stats.
    // The native usability/class checks remain the caller's responsibility.
    if (item->InventoryType == INVTYPE_RELIC
        && ((player->getClass() == CLASS_PALADIN && item->SubClass == ITEM_SUBCLASS_ARMOR_LIBRAM)
            || (player->getClass() == CLASS_DRUID && item->SubClass == ITEM_SUBCLASS_ARMOR_IDOL)
            || (player->getClass() == CLASS_SHAMAN && item->SubClass == ITEM_SUBCLASS_ARMOR_TOTEM)
            || (player->getClass() == CLASS_DEATH_KNIGHT && item->SubClass == ITEM_SUBCLASS_ARMOR_SIGIL)))
        return true;

    uint8 const slot = item->InventoryType == INVTYPE_RANGED || item->InventoryType == INVTYPE_RANGEDRIGHT
        || item->InventoryType == INVTYPE_THROWN || item->InventoryType == INVTYPE_RELIC
        ? EQUIPMENT_SLOT_RANGED : item->Class == ITEM_CLASS_WEAPON ? EQUIPMENT_SLOT_MAINHAND : EQUIPMENT_SLOT_CHEST;
    Budget const budget = ScoreComponents(TemplateComponents(*item, player->GetLevel(), role),
        player->getClass(), role, slot);
    return budget.Offense > 0 || (role == Role::Tank && budget.Durability > 0)
        || item->RandomProperty || item->RandomSuffix;
}
}
