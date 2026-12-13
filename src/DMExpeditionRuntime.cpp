/* mod-dungeon-master — Expedition lifecycle, AGPL v3 */
#include "DMAccess.h"
#include "DMExpeditionRuntime.h"
#include "Chat.h"
#include "Config.h"
#include "DBCStores.h"
#include "DMConfig.h"
#include "DMGearAssessment.h"
#include "DMRewardService.h"
#include "DatabaseEnv.h"
#include "DungeonMasterMgr.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceSaveMgr.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "MapMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotMgr.h"
#include "PublicEncounterHazards.h"
#include "Random.h"
#include "RoguelikeMgr.h"
#include "StringFormat.h"
#include "WorldSession.h"

#include <algorithm>
#include <cmath>
#include <mutex>
#include <unordered_set>

namespace DungeonMaster
{
namespace
{
ExpeditionSettings Settings;
std::mutex ReservationMutex;
std::unordered_set<uint32> ReservedInstances;
}

bool IsDungeonMasterBot(Player* player) { return player && sPlayerbotsMgr.GetPlayerbotAI(player); }

ExpeditionSettings const& GetExpeditionSettings() { return Settings; }

void LoadExpeditionSettings()
{
    Settings.Rules.Valid = true;
    Settings.Enabled = sConfigMgr->GetOption<bool>("DungeonMaster.Expedition.Enable", true, false);
    Settings.EmptyGraceSeconds = sConfigMgr->GetOption<uint32>(
        "DungeonMaster.Expedition.EmptyGraceSeconds", 900, false);
    if (Settings.EmptyGraceSeconds < 30 || Settings.EmptyGraceSeconds > 7200)
        Settings.EmptyGraceSeconds = 900;

    uint32 minimum = sConfigMgr->GetOption<uint32>("DungeonMaster.Admission.MinLevel", 10, false);
    if (minimum < 1 || minimum > 80)
    {
        LOG_ERROR("module", "DungeonMaster: Admission.MinLevel outside 1-80; using 10");
        minimum = 10;
    }
    Settings.Rules.AdmissionMinimum = uint8(minimum);
    Settings.Rules.TimeLimitSeconds = sDMConfig->IsTimeLimitEnabled() ? sDMConfig->GetTimeLimitMinutes() * MINUTE : 0;
    Settings.Rules.LegacyBossCount = sDMConfig->GetBossCount();
    Settings.Rules.RogueTransitionDelaySeconds = sDMConfig->GetRoguelikeTransitionDelay();
    Settings.Rules.LegacyRunGoldCap = sConfigMgr->GetOption<uint32>(
        "DungeonMaster.Roguelike.GoldCapCopper", 100000000, false);
    if (Settings.Rules.LegacyRunGoldCap > 100000000)
    {
        LOG_ERROR("module", "DungeonMaster: Roguelike.GoldCapCopper outside 0-100000000; using100000000");
        Settings.Rules.LegacyRunGoldCap = 100000000;
    }
    Settings.Rules.CooldownSeconds = sDMConfig->GetCooldownMinutes() * MINUTE;
    Settings.Rules.CompletionDelaySeconds = sDMConfig->GetCompletionTeleportDelay();
    Settings.Rules.EmptyGraceSeconds = Settings.EmptyGraceSeconds;
    Settings.Rules.RespawnAtStart = sDMConfig->ShouldRespawnAtStart();
    Settings.Rules.AnnounceCompletion = sDMConfig->ShouldAnnounceCompletion();
    Settings.Rules.MaximumWipes = sDMConfig->GetMaxWipes();
    Settings.Rules.BossHealthMultiplier = sDMConfig->GetBossHealthMult();
    Settings.Rules.BossDamageMultiplier = sDMConfig->GetBossDamageMult();
    Settings.Rules.EliteHealthMultiplier = sDMConfig->GetEliteHealthMult();
    Settings.Rules.EliteDamageMultiplier = sDMConfig->GetEliteDamageMult();
    Settings.Rules.ExperienceMultiplier = sDMConfig->GetXPMultiplier();
    Settings.Rules.SoloMultiplier = sDMConfig->GetSoloMultiplier();
    Settings.Rules.PerPlayerHealth = sDMConfig->GetPerPlayerHealthMult();
    Settings.Rules.PerPlayerDamage = sDMConfig->GetPerPlayerDamageMult();
    Settings.Rules.CompletionRareChance = sDMConfig->GetRareChance();
    Settings.Rules.CompletionEpicChance = sDMConfig->GetEpicChance();
    Settings.Rules.RareHealthMultiplier = sDMConfig->GetRareHealthMult();
    Settings.Rules.RareDamageMultiplier = sDMConfig->GetRareDamageMult();
    Settings.Rules.AggroRadius = sDMConfig->GetAggroRadius();
    auto& scaling = Settings.Rules.Scaling;
    scaling = Expedition::ScalingSettings{};
    std::string curve = sConfigMgr->GetOption<std::string>(
        "DungeonMaster.Scaling.GearMode", "EffectivePower", false);
    if (curve == "EffectivePower")
        scaling.Curve = Expedition::GearCurve::EffectivePower;
    else if (curve == "ItemLevel")
        scaling.Curve = Expedition::GearCurve::ItemLevel;
    else if (curve == "Off")
        scaling.Curve = Expedition::GearCurve::Off;
    else
        scaling.Version = 0;

    scaling.HealthPowerExponent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.HealthPowerExponent", scaling.HealthPowerExponent, false);
    scaling.DamagePowerExponent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.DamagePowerExponent", scaling.DamagePowerExponent, false);
    scaling.HealthMinimum = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.HealthMinimum", scaling.HealthMinimum, false);
    scaling.HealthMaximum = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.HealthMaximum", scaling.HealthMaximum, false);
    scaling.DamageMinimum = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.DamageMinimum", scaling.DamageMinimum, false);
    scaling.DamageMaximum = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.DamageMaximum", scaling.DamageMaximum, false);
    scaling.ItemLevelHealthGrowth = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.ItemLevelHealthGrowth", scaling.ItemLevelHealthGrowth, false);
    scaling.ItemLevelDamageGrowth = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.ItemLevelDamageGrowth", scaling.ItemLevelDamageGrowth, false);
    scaling.PartyHealthExponent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.PartyHealthExponent", scaling.PartyHealthExponent, false);
    scaling.PartyDamageExponent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.PartyDamageExponent", scaling.PartyDamageExponent, false);
    scaling.SoloHealth = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.SoloHealth", scaling.SoloHealth, false);
    scaling.SoloDamage = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.SoloDamage", scaling.SoloDamage, false);
    scaling.GroupBossHealthMinimum = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.GroupBossHealthMinimum", scaling.GroupBossHealthMinimum, false);
    scaling.GroupBossDamageMinimum = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.GroupBossDamageMinimum", scaling.GroupBossDamageMinimum, false);
    scaling.GroupBossLevelExponent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.GroupBossLevelExponent", scaling.GroupBossLevelExponent, false);
    scaling.SoloDamageLowLevel = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.SoloDamageLowLevel", scaling.SoloDamageLowLevel, false);
    scaling.SoloDamageLevelExponent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.SoloDamageLevelExponent", scaling.SoloDamageLevelExponent, false);
    char const* scalingModes[] = {"Party", "Raid10", "Raid25"};
    char const* scalingTiers[] = {"Normal", "Heroic", "Mythic"};
    for (uint32 i = 0; i < 3; ++i)
    {
        std::string modeKey = std::string("DungeonMaster.Scaling.Budget.") + scalingModes[i] + ".";
        scaling.ModeHealth[i] = sConfigMgr->GetOption<float>(modeKey + "Health", scaling.ModeHealth[i], false);
        scaling.ModeDamage[i] = sConfigMgr->GetOption<float>(modeKey + "Damage", scaling.ModeDamage[i], false);
        std::string tierKey = std::string("DungeonMaster.Scaling.Environment.") + scalingTiers[i];
        scaling.EnvironmentTier[i] = sConfigMgr->GetOption<float>(tierKey, scaling.EnvironmentTier[i], false);
        std::string actorKey = std::string("DungeonMaster.Scaling.ActorHitPercent.") + scalingTiers[i];
        scaling.ActorHitPercent[i] = sConfigMgr->GetOption<float>(actorKey, scaling.ActorHitPercent[i], false);
    }
    auto scalingByte = [&](char const* name, uint8 defaultValue)
    {
        uint32 value = sConfigMgr->GetOption<uint32>(std::string("DungeonMaster.Scaling.") + name,
            defaultValue, false);
        return uint8(std::min(value, 255u));
    };
    constexpr uint8 referenceLevels[] = {1, 10, 20, 30, 40, 50, 60, 70, 75, 80};
    for (uint32 i = 0; i < scaling.ItemLevelReferences.size(); ++i)
        scaling.ItemLevelReferences[i] = sConfigMgr->GetOption<float>(
            "DungeonMaster.Scaling.ItemLevelReference." + std::to_string(referenceLevels[i]),
            scaling.ItemLevelReferences[i], false);
    scaling.ItemLevelStepMinimum = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.ItemLevelStepMinimum", scaling.ItemLevelStepMinimum, false);
    scaling.ItemLevelStepMaximum = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.ItemLevelStepMaximum", scaling.ItemLevelStepMaximum, false);
    scaling.ItemLevelStepRatio = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.ItemLevelStepRatio", scaling.ItemLevelStepRatio, false);
    scaling.BaseArmorMultiplier = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.BaseArmorMultiplier", scaling.BaseArmorMultiplier, false);
    scaling.ExpansionTransitionLevels = scalingByte("ExpansionTransitionLevels", scaling.ExpansionTransitionLevels);
    scaling.CanonicalUnitClass = scalingByte("CanonicalUnitClass", scaling.CanonicalUnitClass);
    int32 legacyOffset = sConfigMgr->GetOption<int32>("DungeonMaster.Scaling.BossLevelOffset", -1, false);
    if (legacyOffset >= 0)
    {
        LOG_WARN("module", "DungeonMaster: BossLevelOffset is deprecated; use BossLevelOffset.Normal/Heroic/Mythic");
        scaling.BossLevelOffsets.fill(uint8(std::min(legacyOffset, 255)));
    }
    for (uint32 i = 0; i < scaling.BossLevelOffsets.size(); ++i)
    {
        std::string key = std::string("BossLevelOffset.") + scalingTiers[i];
        scaling.BossLevelOffsets[i] = scalingByte(key.c_str(), scaling.BossLevelOffsets[i]);
    }
    scaling.PreventCombatUpgrades = sConfigMgr->GetOption<bool>(
        "DungeonMaster.Scaling.PreventCombatUpgrades", true, false);
    scaling.EnvironmentGearExponent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.Environment.GearExponent", scaling.EnvironmentGearExponent, false);
    scaling.EnvironmentFloorExponent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.Environment.FloorExponent", scaling.EnvironmentFloorExponent, false);
    scaling.EnvironmentMaximumMultiplier = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.Environment.MaximumMultiplier", scaling.EnvironmentMaximumMultiplier, false);
    scaling.EnvironmentLevelExponent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.Environment.LevelExponent", scaling.EnvironmentLevelExponent, false);
    scaling.EnvironmentMinimumLevelScale = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.Environment.MinimumLevelScale", scaling.EnvironmentMinimumLevelScale, false);
    scaling.EnvironmentHitPercent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.Environment.HitPercent", scaling.EnvironmentHitPercent, false);
    scaling.EnvironmentWindowPercent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.Environment.WindowPercent", scaling.EnvironmentWindowPercent, false);
    scaling.EnvironmentWindowMs = sConfigMgr->GetOption<uint32>(
        "DungeonMaster.Scaling.Environment.WindowMs", scaling.EnvironmentWindowMs, false);
    scaling.PetHitPercent = sConfigMgr->GetOption<float>(
        "DungeonMaster.Scaling.Environment.PetHitPercent", scaling.PetHitPercent, false);
    if (!Expedition::ValidateScalingSettings(scaling))
    {
        Settings.Enabled = false;
        Settings.Rules.Valid = false;
        LOG_ERROR("module", "DungeonMaster: invalid scaling settings; new challenges disabled");
    }
    auto& pursuit = Settings.Rules.Pursuit;
    pursuit = Expedition::PursuitSettings{};
    pursuit.AcquisitionRadius = Settings.Rules.AggroRadius;
    pursuit.ScanIntervalMs = sConfigMgr->GetOption<uint32>(
        "DungeonMaster.Pursuit.ScanIntervalMs", pursuit.ScanIntervalMs, false);
    pursuit.RepathIntervalMs = sConfigMgr->GetOption<uint32>(
        "DungeonMaster.Pursuit.RepathIntervalMs", pursuit.RepathIntervalMs, false);
    pursuit.NoPathGraceMs = sConfigMgr->GetOption<uint32>(
        "DungeonMaster.Pursuit.NoPathGraceMs", pursuit.NoPathGraceMs, false);
    pursuit.SegmentLength = sConfigMgr->GetOption<float>(
        "DungeonMaster.Pursuit.SegmentLength", pursuit.SegmentLength, false);
    pursuit.SampleSpacing = sConfigMgr->GetOption<float>(
        "DungeonMaster.Pursuit.SampleSpacing", pursuit.SampleSpacing, false);
    pursuit.ClearanceMargin = sConfigMgr->GetOption<float>(
        "DungeonMaster.Pursuit.ClearanceMargin", pursuit.ClearanceMargin, false);
    pursuit.MinimumTravelScale = sConfigMgr->GetOption<float>(
        "DungeonMaster.Pursuit.MinimumTravelScale", pursuit.MinimumTravelScale, false);
    pursuit.MinimumBodyHeight = sConfigMgr->GetOption<float>(
        "DungeonMaster.Pursuit.MinimumBodyHeight", pursuit.MinimumBodyHeight, false);
    if (!Expedition::ValidPursuitSettings(pursuit))
    {
        Settings.Enabled = false;
        Settings.Rules.Valid = false;
        LOG_ERROR("module", "DungeonMaster: invalid pursuit settings; new challenges disabled");
    }
    Settings.Rules.RecentEntryLimit = sDMConfig->GetRecentCreatureEntries();
    Settings.Rules.ItemChance = sDMConfig->GetItemChance();
    Settings.Rules.EliteChance = sDMConfig->GetEliteChance();
    Settings.Rules.RareChance = sDMConfig->GetRareSpawnChance();
    Settings.Rules.GoldBase = sDMConfig->GetBaseGold();
    Settings.Rules.GoldPerMob = sDMConfig->GetGoldPerMob();
    Settings.Rules.GoldPerBoss = sDMConfig->GetGoldPerBoss();
    for (uint32 type = 0; type < Settings.Rules.ModelScales.size(); ++type)
        Settings.Rules.ModelScales[type] = sDMConfig->GetVisualScaleForCreatureType(type);
    auto phaseOption = [&](char const* name, uint8 defaultValue)
    {
        uint32 value = sConfigMgr->GetOption<uint32>(std::string("DungeonMaster.Boss.Phases.") + name,
            defaultValue, false);
        return uint8(std::min(value, 255u));
    };
    auto& phases = Settings.EncounterRules;
    phases.MinimumPhases = phaseOption("Minimum", 1);
    phases.MaximumPhases = phaseOption("Maximum", 3);
    phases.MinimumThreshold = phaseOption("MinimumHP", 15);
    phases.MaximumThreshold = phaseOption("MaximumHP", 85);
    phases.MinimumThresholdGap = phaseOption("MinimumGap", 20);
    std::string phaseFailure = Expedition::ValidateEncounterSettings(phases);
    if (!phaseFailure.empty())
    {
        Settings.Enabled = false;
        Settings.Rules.Valid = false;
        LOG_ERROR("module", "DungeonMaster: invalid boss phase configuration: {}", phaseFailure);
    }
    auto& geometry = Settings.GeometryRules;
    geometry.NarrowBossHeight = sConfigMgr->GetOption<float>("DungeonMaster.Geometry.NarrowBossHeight", 4, false);
    geometry.MediumBossHeight = sConfigMgr->GetOption<float>("DungeonMaster.Geometry.MediumBossHeight", 7, false);
    geometry.LargeBossHeight = sConfigMgr->GetOption<float>("DungeonMaster.Geometry.LargeBossHeight", 12, false);
    geometry.TrashHeight = sConfigMgr->GetOption<float>("DungeonMaster.Geometry.TrashHeight", 3.2f, false);
    if (!std::isfinite(geometry.NarrowBossHeight) || !std::isfinite(geometry.MediumBossHeight)
        || !std::isfinite(geometry.LargeBossHeight) || !std::isfinite(geometry.TrashHeight)
        || geometry.NarrowBossHeight < 2 || geometry.MediumBossHeight < geometry.NarrowBossHeight
        || geometry.LargeBossHeight < geometry.MediumBossHeight || geometry.LargeBossHeight > 20
        || geometry.TrashHeight < 1 || geometry.TrashHeight > 6)
    {
        Settings.Enabled = false;
        Settings.Rules.Valid = false;
        LOG_ERROR("module", "DungeonMaster: invalid geometry heights; new expedition admission disabled");
    }

    Settings.TeleportCooldownSeconds = 5;
    Settings.MaximumMobs = sConfigMgr->GetOption<uint32>("DungeonMaster.Expedition.MaximumMobs", 160, false);
    if (Settings.MaximumMobs < 10 || Settings.MaximumMobs > 300)
        Settings.MaximumMobs = 160;

    Settings.Rules.MaximumMobs = Settings.MaximumMobs;
    Settings.BossCounts.clear();
    Settings.DisabledMaps.clear();
    for (auto const& map : Expedition::MapProfiles())
    {
        std::string key = "DungeonMaster.Maps." + std::to_string(map.MapId) + ".";
        uint32 minimum = sConfigMgr->GetOption<uint32>(key + "BossMinimum", 0, false);
        uint32 maximum = sConfigMgr->GetOption<uint32>(key + "BossMaximum", 0, false);
        if (!minimum && !maximum)
            continue;

        bool valid = minimum && minimum <= maximum && map.MapId != 533;
        for (auto const& layout : map.Layouts)
            valid = valid && maximum <= layout.Encounters.size();

        if (!valid)
        {
            Settings.DisabledMaps.insert(map.MapId);
            LOG_ERROR("module", "DungeonMaster: invalid boss count interval for map {}; map disabled", map.MapId);
        }
        else
            Settings.BossCounts[map.MapId] = {minimum, maximum};
    }
    char const* modes[] = {"Party", "Raid10", "Raid25"};
    char const* tiers[] = {"Normal", "Heroic", "Mythic"};
    for (uint32 m = 0; m < 3; ++m)
        for (uint32 t = 0; t < 3; ++t)
        {
            auto p = Expedition::DefaultProfile(Expedition::Mode(m), Expedition::Tier(t));
            std::string key = std::string("DungeonMaster.Expedition.") + modes[m] + "." + tiers[t] + ".";
            p.Enabled = sConfigMgr->GetOption<bool>(key + "Enable", true, false);
            auto byteOption = [&](char const* name, uint8 value)
            {
                uint32 option = sConfigMgr->GetOption<uint32>(key + name, value, false);
                if (option > 255)
                    p.Enabled = false;

                return uint8(std::min(option, 255u));
            };
            p.Entry.MinLevel = byteOption("MinLevel", p.Entry.MinLevel);
            p.Entry.MaxLevel = byteOption("MaxLevel", p.Entry.MaxLevel);
            p.Entry.UseAverageLevel = sConfigMgr->GetOption<bool>(key + "UseAverageLevel", false, false);
            p.Entry.MinAverageItemLevel = sConfigMgr->GetOption<float>(
                key + "MinAverageILvl", p.Entry.MinAverageItemLevel, false);
            p.Entry.MinMemberItemLevel = sConfigMgr->GetOption<float>(key + "MinMemberILvl", 0, false);
            p.Entry.MaxLevelSpread = byteOption("MaxLevelSpread", p.Entry.MaxLevelSpread);
            std::string gate = sConfigMgr->GetOption<std::string>(key + "GearGate", "LevelRelative", false);
            if (gate == "Off")
                p.Entry.GearGate = Expedition::GearGateMode::Off;
            else if (gate == "ItemLevel")
                p.Entry.GearGate = Expedition::GearGateMode::AbsoluteItemLevel;
            else if (gate == "LevelRelative")
                p.Entry.GearGate = Expedition::GearGateMode::LevelRelative;
            else
                p.Enabled = false;

            p.Entry.MinAverageReadiness = sConfigMgr->GetOption<float>(
                key + "MinAverageReadiness", p.Entry.MinAverageReadiness, false);
            p.Entry.MinMemberReadiness = sConfigMgr->GetOption<float>(
                key + "MinMemberReadiness", p.Entry.MinMemberReadiness, false);
            p.Scaling = Settings.Rules.Scaling;
            p.Entry.MinParticipants = sConfigMgr->GetOption<uint32>(
                key + "MinParticipants", p.Entry.MinParticipants, false);
            p.HealthMultiplier = sConfigMgr->GetOption<float>(key + "HealthMultiplier", p.HealthMultiplier, false);
            p.DamageMultiplier = sConfigMgr->GetOption<float>(key + "DamageMultiplier", p.DamageMultiplier, false);
            p.GearReference = sConfigMgr->GetOption<float>(key + "GearReference", p.GearReference, false);
            p.GearMin = sConfigMgr->GetOption<float>(key + "GearMinimum", p.GearMin, false);
            p.GearMax = sConfigMgr->GetOption<float>(key + "GearMaximum", p.GearMax, false);
            uint32 low = sConfigMgr->GetOption<uint32>(key + "LootMinILvl", p.LootMin, false);
            uint32 high = sConfigMgr->GetOption<uint32>(key + "LootMaxILvl", p.LootMax, false);
            if (low > 284 || high > 284)
                p.Enabled = false;

            p.LootMin = uint16(std::min(low, 284u));
            p.LootMax = uint16(std::min(high, 284u));
            p.AdaptiveLoot = sConfigMgr->GetOption<bool>(key + "AdaptiveLoot", true, false);
            p.BossDrops = byteOption("BossDrops", p.BossDrops);
            p.GoldCap = sConfigMgr->GetOption<uint32>(key + "GoldCapCopper", p.GoldCap, false);
            if (!Expedition::ValidateProfile(p) || !Expedition::ValidateGearGate(p.Entry))
            {
                p.Enabled = false;
                LOG_ERROR("module", "DungeonMaster: Invalid expedition profile {}{}; disabled", key, "");
            }
            Settings.Profiles[m][t] = p;
            auto emblem = Expedition::DefaultEmblemRule(Expedition::Mode(m));
            emblem.Enabled = sConfigMgr->GetOption<bool>("DungeonMaster.Rewards.Emblems.Enable", true, false);
            emblem.BotRecipients = sConfigMgr->GetOption<bool>(
                "DungeonMaster.Rewards.Emblems.BotRecipients", false, false);
            auto levelOption = [&](char const* name)
            {
                uint32 value = sConfigMgr->GetOption<uint32>(
                    std::string("DungeonMaster.Rewards.Emblems.") + name, 80, false);
                return uint8(value >= 1 && value <= 80 ? value : 80);
            };
            emblem.MinimumEncounterLevel = levelOption("MinEncounterLevel");
            emblem.MinimumPlayerLevel = levelOption("MinPlayerLevel");
            std::string modeKey = std::string("DungeonMaster.Rewards.Emblems.") + modes[m] + ".";
            emblem.Item = sConfigMgr->GetOption<uint32>(modeKey + "Item", emblem.Item, false);
            std::string rewardKey = modeKey + tiers[t] + ".";
            emblem.PerBoss = sConfigMgr->GetOption<uint32>(rewardKey + "PerBoss", 1, false);
            emblem.Completion = sConfigMgr->GetOption<uint32>(rewardKey + "Completion", 2, false);
            emblem.DailyCap = sConfigMgr->GetOption<uint32>("DungeonMaster.Rewards.Emblems.DailyCap", 0, false);
            if (emblem.PerBoss > 100 || emblem.Completion > 100 || emblem.DailyCap > 10000)
            {
                emblem.Enabled = false;
                LOG_ERROR("module", "DungeonMaster: invalid emblem reward {}{}; disabled", modeKey, tiers[t]);
            }
            Settings.Emblems[m][t] = emblem;
        }
    for (auto& profiles : Settings.Profiles)
        if (!Expedition::ValidateDifficultyOrder(profiles))
        {
            for (auto& profile : profiles)
                profile.Enabled = false;

            LOG_ERROR("module", "DungeonMaster: difficulties must increase health and damage "
                "and share an iLvl reference");
        }
}

Expedition::Profile GetExpeditionProfile(Expedition::Mode mode, Expedition::Tier tier)
{
    if (uint32(mode) < 3 && uint32(tier) < 3)
    {
        auto profile = Settings.Profiles[uint32(mode)][uint32(tier)];
        profile.Enabled = profile.Enabled && Settings.Enabled;
        return profile;
    }

    Expedition::Profile invalid;
    invalid.Enabled = false;
    return invalid;
}

std::string ExpeditionAdmissionFailure(Expedition::Profile const& profile, Expedition::Snapshot const& snapshot)
{
    std::string failure = Expedition::AdmissionFailure(Settings.Rules.AdmissionMinimum, snapshot);
    if (!failure.empty())
        return failure;

    if (!snapshot.GearValid && profile.Scaling.Curve == Expedition::GearCurve::EffectivePower)
        return "The Dungeon Master cannot assess this group's equipment reference yet.";

    return Expedition::EntryFailure(profile, snapshot);
}

bool IsExpeditionInstance(uint32 instanceId)
{
    std::lock_guard<std::mutex> guard(ReservationMutex);
    return ReservedInstances.count(instanceId) != 0;
}
void ReserveExpeditionInstance(uint32 instanceId)
{
    std::lock_guard<std::mutex> guard(ReservationMutex);
    ReservedInstances.insert(instanceId);
}
void ReleaseExpeditionInstance(uint32 instanceId)
{
    std::lock_guard<std::mutex> guard(ReservationMutex);
    ReservedInstances.erase(instanceId);
}

void RecoverOrphanedExpeditionBinds(Player* player)
{
    if (!player)
        return;

    // A restart can leave someone outside with a temporary DM binding. The instance
    // script only sees entrants, so recover these binds explicitly when logging in.
    QueryResult result = CharacterDatabase.Query(
        "SELECT i.id, i.map, i.difficulty FROM instance i "
        "JOIN character_instance ci ON ci.instance = i.id "
        "WHERE ci.guid = {} AND i.data LIKE 'DMX %'", player->GetGUID().GetCounter());
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint32 id = fields[0].Get<uint32>();
        if (sDungeonMasterMgr->GetSessionByInstance(id))
            continue;

        uint32 map = fields[1].Get<uint32>();
        Difficulty difficulty = Difficulty(fields[2].Get<uint8>());
        auto bind = sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), map, difficulty);
        if (bind && bind->save->GetInstanceId() == id)
            sInstanceSaveMgr->PlayerUnbindInstance(player->GetGUID(), map, difficulty, true, player);
    } while (result->NextRow());
}

std::string ExpeditionGroupFailure(Player* leader, Expedition::Mode mode)
{
    if (!leader || !Expedition::Capacity(mode))
        return "This expedition profile is unavailable.";

    Group* group = leader->GetGroup();
    if (mode == Expedition::Mode::Party && group && group->isRaidGroup())
        return "Convert your raid to a party before selecting Party.";

    if (mode != Expedition::Mode::Party && (!group || !group->isRaidGroup()))
        return "Create a raid group before selecting a raid expedition.";

    return {};
}

std::vector<Player*> CollectExpeditionMembers(Player* leader, std::string& failure)
{
    failure.clear();
    std::vector<Player*> players;
    if (!leader || !leader->IsInWorld())
    {
        failure = "You must be in the world to start an expedition.";
        return players;
    }
    players.push_back(leader);
    if (Group* group = leader->GetGroup())
    {
        if (group->isLFGGroup())
            failure = "Leave your Dungeon Finder group before starting an expedition.";

        if (group->GetLeaderGUID() != leader->GetGUID())
            failure = "Only the group leader can start an expedition.";

        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
            if (Player* member = ref->GetSource(); member && member != leader)
                players.push_back(member);

        if (players.size() != group->GetMembersCount())
            failure = "All group members must be online before you start.";
    }
    for (Player* member : players)
    {
        auto state = sLFGMgr->GetState(member->GetGUID());
        if (state == lfg::LFG_STATE_QUEUED || state == lfg::LFG_STATE_PROPOSAL || state == lfg::LFG_STATE_ROLECHECK)
            failure = "Every member must leave the Dungeon Finder queue before starting an expedition.";

        if (!member->IsInWorld() || !member->IsAlive() || member->IsInCombat()
            || member->IsBeingTeleported() || member->IsFalling() || member->GetMap()->Instanceable()
            || member->GetVehicle() || member->GetCharm())
            failure = "All members must be alive, outside instances, out of combat and ready to teleport.";
    }

    std::sort(players.begin(), players.end(), [](Player* left, Player* right)
        { return left->GetGUID() < right->GetGUID(); });
    return players;
}

Expedition::Snapshot SnapshotExpeditionMembers(std::vector<Player*> const& players)
{
    std::vector<Expedition::Member> members;
    std::vector<Gear::Assessment> equipment;
    for (Player* player : players)
    {
        if (!player)
            return {};

        members.push_back({player->GetLevel(), player->GetAverageItemLevelForDF()});
        equipment.push_back(Gear::AssessPlayerGear(player));
    }
    auto snapshot = Expedition::Summarize(members);
    auto gear = Gear::Aggregate(equipment);
    snapshot.GearValid = gear.Valid;
    snapshot.AverageReadiness = gear.AverageReadiness;
    snapshot.MinimumReadiness = gear.MinimumReadiness;
    snapshot.OffensivePower = gear.OffensivePower;
    snapshot.DurabilityPower = gear.DurabilityPower;
    snapshot.GearFingerprint = gear.Fingerprint;
    return snapshot;
}

std::string ExpeditionMemberFailure(Expedition::Profile const& profile, std::vector<Player*> const& members)
{
    for (Player* player : members)
    {
        if (!player)
            return "A participant is no longer online.";

        if (profile.Entry.GearGate == Expedition::GearGateMode::Off)
            continue;

        float raw = player->GetAverageItemLevelForDF();
        if (raw < profile.Entry.MinMemberItemLevel)
            return Acore::StringFormat("{} needs equipped iLvl {:.1f}; current {:.1f}.", player->GetName(),
                profile.Entry.MinMemberItemLevel, raw);

        if (profile.Entry.GearGate != Expedition::GearGateMode::LevelRelative
            || profile.Entry.MinMemberReadiness <= 0)
            continue;

        auto gear = Gear::AssessPlayerGear(player);
        if (!gear.Valid)
            return Acore::StringFormat("{}: {}", player->GetName(), gear.Failure);

        if (gear.Readiness < profile.Entry.MinMemberReadiness)
            return Acore::StringFormat("{} needs gear readiness {:.1f}; current {:.1f} at level {}.",
                player->GetName(), profile.Entry.MinMemberReadiness, gear.Readiness, player->GetLevel());
    }
    return {};
}

Session* DungeonMasterMgr::CreateExpedition(Player* leader, Expedition::Mode mode, Expedition::Tier tier,
                                           std::string& error)
{
    auto players = CollectExpeditionMembers(leader, error);
    if (!error.empty())
        return nullptr;

    error = ExpeditionGroupFailure(leader, mode);
    if (!error.empty())
        return nullptr;

    auto profile = GetExpeditionProfile(mode, tier);
    auto snapshot = SnapshotExpeditionMembers(players);
    if (!Settings.Enabled || !sDMConfig->IsEnabled() || !RewardServiceReady())
        error = "Random expeditions are disabled.";
    else
        error = ExpeditionAdmissionFailure(profile, snapshot);

    if (profile.Enabled && Expedition::ValidateProfile(profile))
    {
        std::string memberFailure = ExpeditionMemberFailure(profile, players);
        if (!memberFailure.empty())
            error = memberFailure;
    }

    if (!error.empty())
        return nullptr;

    Group* group = leader->GetGroup();
    for (Player* player : players)
        if (GetSessionByPlayer(player->GetGUID()) || IsOnCooldown(player->GetGUID())
            || sRoguelikeMgr->IsPlayerInRun(player->GetGUID()))
        {
            error = "A member already has a challenge or is on expedition cooldown.";
            return nullptr;
        }

    uint64 seed = (uint64(rand32()) << 32) | rand32();
    Expedition::RandomStream rng(seed, 0x4d415053ULL);
    std::vector<uint32> maps;
    bool raid = mode != Expedition::Mode::Party;
    Difficulty requested = mode == Expedition::Mode::Raid25 ? RAID_DIFFICULTY_25MAN_NORMAL : REGULAR_DIFFICULTY;
    for (auto const& dungeon : Expedition::MapProfiles())
    {
        auto entry = sMapStore.LookupEntry(dungeon.MapId);
        auto layout = Expedition::ChooseMapLayout(dungeon, seed);
        if (!entry || entry->IsRaid() != raid || !sDMConfig->IsDungeonAllowed(dungeon.MapId)
            || dungeon.Status != Expedition::MapSupport::Adapted || Settings.DisabledMaps.count(dungeon.MapId) || !layout
            || !Expedition::ValidateMapLayout(dungeon, *layout).empty())
            continue;

        Difficulty native = requested;
        auto mapDifficulty = GetDownscaledMapDifficultyData(dungeon.MapId, native);
        if (!mapDifficulty || mapDifficulty->maxPlayers < Expedition::Capacity(mode))
            continue;

        bool available = true;
        for (Player* player : players)
            if (sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), dungeon.MapId, native)
                || !player->Satisfy(sObjectMgr->GetAccessRequirement(dungeon.MapId, native), dungeon.MapId, false))
                available = false;

        if (available)
            maps.push_back(dungeon.MapId);
    }
    if (maps.empty())
    {
        error = "No suitable unbound instance is available for this group and mode.";
        return nullptr;
    }
    uint32 mapId = maps[rng.Next(uint32(maps.size()))];
    std::vector<Theme const*> themes;
    for (auto const& theme : sDMConfig->GetThemes())
    {
        bool available = !raid;
        if (raid)
            for (auto const& pool : _raidTrashPool)
                if (!pool.second.empty() && (std::find(theme.CreatureTypes.begin(), theme.CreatureTypes.end(),
                    uint32(-1)) != theme.CreatureTypes.end() || std::find(theme.CreatureTypes.begin(),
                    theme.CreatureTypes.end(), pool.first) != theme.CreatureTypes.end()))
                    available = true;

        if (available)
            themes.push_back(&theme);
    }
    if (themes.empty() || !CanCreateNewSession())
    {
        error = "The Dungeon Master is not ready to create another expedition.";
        return nullptr;
    }
    Expedition::RandomStream themeRandom(seed, 0x5448454d4553ULL);
    uint32 themeId = themes[themeRandom.Next(uint32(themes.size()))]->Id;
    auto const& difficulties = sDMConfig->GetDifficulties();
    if (difficulties.empty())
        return nullptr;

    Session* session = CreateSession(leader, difficulties.front().Id, themeId, mapId,
        true, nullptr, nullptr, nullptr, &profile);
    if (!session)
    {
        error = "Could not create your expedition.";
        return nullptr;
    }
    session->ExpeditionRun = true;
    session->Rules = Settings.Rules;
    session->EncounterRules = Settings.EncounterRules;
    session->GeometryRules = Settings.GeometryRules;
    session->Rules.Emblems = Settings.Emblems[uint32(mode)][uint32(tier)];
    session->RunProfile = profile;
    session->RunSnapshot = snapshot;
    session->EffectiveLevel = uint8(std::round(snapshot.AverageLevel));
    session->LevelBandMin = session->EffectiveLevel;
    session->LevelBandMax = session->EffectiveLevel;
    session->LootLimits = Expedition::ResolveAdaptiveLootBand(profile, session->EffectiveLevel,
        snapshot.AverageReadiness);
    session->Seed = seed;
    session->RunId = seed ? seed : 1;
    auto mapProfile = Expedition::FindMapProfile(mapId);
    auto layout = mapProfile ? Expedition::ChooseMapLayout(*mapProfile, seed) : nullptr;
    if (!layout)
    {
        error = "The selected map has no supported connected layout.";
        EndSession(session->SessionId, false);
        return nullptr;
    }
    session->LayoutId = layout->Id;
    auto count = Settings.BossCounts.find(mapId);
    session->Encounters = count == Settings.BossCounts.end() ? Expedition::SelectEncounterAnchors(*layout, seed)
        : Expedition::SelectEncounterAnchors(*layout, seed, count->second.first, count->second.second);
    if (session->Encounters.empty())
    {
        error = "The selected boss count cannot preserve a valid route.";
        EndSession(session->SessionId, false);
        return nullptr;
    }
    session->ContentRandom = Expedition::RandomStream(seed, 0x434f4e54454e54ULL);
    session->LootRandom = Expedition::RandomStream(seed, 0x4c4f4f54ULL);
    if (!StartDungeon(session, &error))
    {
        EndSession(session->SessionId, false);
        return nullptr;
    }
    if (!TeleportPartyIn(session))
    {
        error = "An expedition teleport failed. Your group has been returned safely.";
        EndSession(session->SessionId, false);
        return nullptr;
    }
    LOG_INFO("module", "DungeonMaster: expedition {} seed={} mode={} tier={} level={} ilvl={:.1f} instance={}",
        session->SessionId, seed, Expedition::ModeName(mode), Expedition::TierName(tier),
        session->EffectiveLevel, snapshot.AverageItemLevel, session->InstanceId);
    return session;
}

bool DungeonMasterMgr::ReservePrivateInstance(Session& run, std::string& error)
{
    Session* session = &run;
    if (session->InstanceId)
        return IsExpeditionInstance(session->InstanceId);

    uint32 mapId = session->MapId;
    bool raid = session->RunProfile.RunMode != Expedition::Mode::Party;
    Difficulty requested = session->RunProfile.RunMode == Expedition::Mode::Raid25
        ? RAID_DIFFICULTY_25MAN_NORMAL : REGULAR_DIFFICULTY;
    Difficulty native = requested;
    auto difficulty = GetDownscaledMapDifficultyData(mapId, native);
    if (!difficulty || difficulty->maxPlayers < session->Players.size())
    {
        error = "The selected map cannot hold this roster.";
        return false;
    }
    Player* leader = ObjectAccessor::FindPlayer(session->LeaderGuid);
    Group* group = leader ? leader->GetGroup() : nullptr;
    if (!leader || !RewardServiceReady())
    {
        error = "The run owner or persistent reward service is unavailable.";
        return false;
    }
    if (session->Rules.Emblems.Enabled && session->Rules.Emblems.Item)
    {
        auto item = sObjectMgr->GetItemTemplate(session->Rules.Emblems.Item);
        uint64 capacity = item ? uint64(item->GetMaxStackSize()) * 12 : 0;
        if (!capacity || session->Rules.Emblems.PerBoss > capacity || session->Rules.Emblems.Completion > capacity)
        {
            error = "This reward profile references an unavailable emblem item or an unsupported attachment count.";
            return false;
        }
    }
    for (auto const& participant : session->Players)
    {
        Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid);
        if (!player || player->GetLevel() < session->Rules.AdmissionMinimum
            || sInstanceSaveMgr->PlayerGetBoundInstance(participant.PlayerGuid, mapId, native)
            || !player->Satisfy(sObjectMgr->GetAccessRequirement(mapId, native), mapId, false))
        {
            error = "Every participant needs access and an unbound instance slot.";
            return false;
        }
    }
    session->NativeDifficulty = uint8(native);
    session->InstanceId = sMapMgr->GenerateInstanceId();
    _instanceToSession[session->InstanceId] = session->SessionId;
    ReserveExpeditionInstance(session->InstanceId);
    PublicEncounter::SetCustomEncounterMode(mapId, session->InstanceId, true);
    InstanceSave* save = sInstanceSaveMgr->AddInstanceSave(mapId, session->InstanceId, native);
    if (!save)
    {
        error = "Could not reserve a private instance.";
        return false;
    }
    if (group)
    {
        session->OriginalGroupGuid = group->GetGUID();
        session->OriginalGroupDifficulty = uint8(group->GetDifficulty(raid));
        if (raid)
            group->SetRaidDifficulty(native);
        else
            group->SetDungeonDifficulty(native);
    }
    for (auto& data : session->Players)
    {
        Player* player = ObjectAccessor::FindPlayer(data.PlayerGuid);
        if (!player)
            continue;

        data.ReturnCaptured = true;
        data.StartingLevel = player->GetLevel();
        data.IsBot = IsDungeonMasterBot(player);
        data.StartingItemLevel = player->GetAverageItemLevelForDF();
        data.OriginalDungeonDifficulty = uint8(player->GetDungeonDifficulty());
        data.OriginalRaidDifficulty = uint8(player->GetRaidDifficulty());
        if (!player->GetMap()->Instanceable())
            player->SetEntryPoint();
        player->SaveToDB(false, false);
        player->SetDungeonDifficulty(raid ? player->GetDungeonDifficulty() : native);
        player->SetRaidDifficulty(raid ? native : player->GetRaidDifficulty());
        sInstanceSaveMgr->PlayerBindToInstance(player->GetGUID(), save, false, player);
    }
    return true;
}

bool DungeonMasterMgr::TeleportExpeditionPlayer(Player* player, bool out, std::string& error)
{
    Session* session = player ? GetSessionByPlayer(player->GetGUID()) : nullptr;
    Expedition::TeleportState state;
    state.Active = session && IsExpeditionInstance(session->InstanceId) && session->IsActive();
    state.Member = state.Active && session->HasPlayer(player->GetGUID());
    if (player)
    {
        state.Alive = player->IsAlive();
        state.Combat = player->IsInCombat();
        state.Falling = player->IsFalling() || player->HasUnitState(UNIT_STATE_JUMPING);
        state.Vehicle = player->GetVehicle() || player->GetCharm();
        state.Pending = player->IsBeingTeleported();
    }
    if (state.Active)
        state.Encounter = session->IsGroupInCombat();

    error = Expedition::TeleportFailure(state);
    if (!error.empty())
        return false;

    auto data = session->GetPlayerData(player->GetGUID());
    uint64 now = GameTime::GetGameTime().count();
    if (now < data->LastTeleport + session->Rules.TeleportCooldownSeconds)
    {
        error = "Please wait a few seconds before teleporting again.";
        return false;
    }
    bool inside = Expedition::SameInstance(session->MapId, session->InstanceId,
                                            player->GetMapId(), player->GetInstanceId());
    if (inside == !out)
        return true;

    if (!out)
    {
        if (!Access::HasCoverage(*session, player))
        {
            error = "Your expedition needs an online participant with DM access to return.";
            return false;
        }
        if (!RefreshScalingContext(*session, false, error))
            return false;

        Group* group = player->GetGroup();
        if ((session->OriginalGroupGuid && (!group || group->GetGUID() != session->OriginalGroupGuid))
            || (!session->OriginalGroupGuid && group))
        {
            error = "You must remain in your expedition's original group to return.";
            return false;
        }
        bool raid = session->RunProfile.RunMode != Expedition::Mode::Party;
        Difficulty difficulty = Difficulty(session->NativeDifficulty);
        if (player->GetMap()->Instanceable() || (group && group->isLFGGroup())
            || player->GetDifficulty(raid) != difficulty
            || (group && group->GetDifficulty(raid) != difficulty))
        {
            error = "Return from other instances and restore your expedition's instance difficulty first.";
            return false;
        }
        if (group)
            for (auto const& slot : group->GetMemberSlots())
                if (!session->HasPlayer(slot.guid))
                {
                    error = "Only the expedition's original participants may return with this group.";
                    return false;
                }

        auto bind = sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), session->MapId,
                                                            Difficulty(session->NativeDifficulty));
        if (!bind || bind->save->GetInstanceId() != session->InstanceId
            || sInstanceSaveMgr->PlayerGetDestinationInstanceId(player, session->MapId,
                   Difficulty(session->NativeDifficulty)) != session->InstanceId)
        {
            error = "Your expedition instance is no longer available.";
            return false;
        }
    }
    if (!out && !data->ReturnAllowed)
    {
        error = "Your expedition membership has ended.";
        return false;
    }
    ObjectGuid playerGuid = player->GetGUID();
    uint32 sessionId = session->SessionId;
    uint32 rogueRun = session->RoguelikeRunId;
    bool leader = session->LeaderGuid == playerGuid;
    auto companions = session->Players; // Value snapshot; TeleportTo may execute script callbacks.
    data->LastTeleport = now;
    Position destination = out ? data->ReturnPosition : session->EntrancePos;
    uint32 map = out ? data->ReturnMapId : session->MapId;
    if (!player->TeleportTo(map, destination.GetPositionX(), destination.GetPositionY(),
                            destination.GetPositionZ(), destination.GetOrientation()))
    {
        error = "Teleport failed. Please try again from a safe location.";
        return false;
    }
    player = ObjectAccessor::FindConnectedPlayer(playerGuid);
    session = GetSession(sessionId);
    if (!player || !session)
        return true;

    if (rogueRun)
    {
        if (out)
            sRoguelikeMgr->RemoveBuffStacks(player, rogueRun);
        else
            sRoguelikeMgr->ApplyBuffStacks(player, rogueRun);
    }
    if (leader)
        for (auto const& companion : companions)
            if (companion.IsBot && (out || companion.ReturnAllowed))
                if (Player* bot = ObjectAccessor::FindPlayer(companion.PlayerGuid); bot && bot->IsAlive()
                    && !bot->IsInCombat() && !bot->IsBeingTeleported() && !bot->GetVehicle())
                {
                    session = GetSession(sessionId);
                    if (!session)
                        break;

                    Position target = out ? companion.ReturnPosition : session->EntrancePos;
                    uint32 targetMap = out ? companion.ReturnMapId : session->MapId;
                    bot->TeleportTo(targetMap, target.GetPositionX(), target.GetPositionY(),
                        target.GetPositionZ(), target.GetOrientation());
                    if (Session* current = GetSession(sessionId))
                        if (auto* currentData = current->GetPlayerData(companion.PlayerGuid))
                            currentData->LastTeleport = now;
                }
    return true;
}

void DungeonMasterMgr::ReleaseExpeditionBinds(Session const& session)
{
    if (!session.InstanceId || !IsExpeditionInstance(session.InstanceId))
        return;

    bool raid = session.RunProfile.RunMode != Expedition::Mode::Party;
    for (auto const& data : session.Players)
    {
        if (!data.ReturnCaptured)
            continue;

        Player* player = ObjectAccessor::FindConnectedPlayer(data.PlayerGuid);
        auto bind = sInstanceSaveMgr->PlayerGetBoundInstance(data.PlayerGuid, session.MapId,
                                                            Difficulty(session.NativeDifficulty));
        if (bind && bind->save->GetInstanceId() == session.InstanceId)
            sInstanceSaveMgr->PlayerUnbindInstance(data.PlayerGuid, session.MapId,
                                                   Difficulty(session.NativeDifficulty), true, player);

        if (player)
        {
            Group* group = player->GetGroup();
            bool originalGroup = (!group && !session.OriginalGroupGuid)
                || (group && group->GetGUID() == session.OriginalGroupGuid && !group->isLFGGroup());
            bool otherInstance = player->GetMap()->Instanceable()
                && !Expedition::SameInstance(session.MapId, session.InstanceId,
                    player->GetMapId(), player->GetInstanceId());
            if (!originalGroup || otherInstance)
                continue;

            if (player->GetDifficulty(raid) == Difficulty(session.NativeDifficulty))
            {
                if (raid)
                    player->SetRaidDifficulty(Difficulty(data.OriginalRaidDifficulty));
                else
                    player->SetDungeonDifficulty(Difficulty(data.OriginalDungeonDifficulty));
            }
            bool restoreGroup = group && group->GetDifficulty(raid) == Difficulty(session.NativeDifficulty);
            if (restoreGroup)
                for (auto const& slot : group->GetMemberSlots())
                {
                    Player* member = ObjectAccessor::FindConnectedPlayer(slot.guid);
                    if (!session.HasPlayer(slot.guid) || (member && member->GetMap()->Instanceable()
                        && !Expedition::SameInstance(session.MapId, session.InstanceId,
                            member->GetMapId(), member->GetInstanceId())))
                        restoreGroup = false;
                }
            if (restoreGroup)
            {
                if (raid)
                    group->SetRaidDifficulty(Difficulty(session.OriginalGroupDifficulty));
                else
                    group->SetDungeonDifficulty(Difficulty(session.OriginalGroupDifficulty));
            }
        }
    }
}

bool DungeonMasterMgr::LeaveExpedition(Player* player, std::string& error)
{
    Session* session = player ? GetSessionByPlayer(player->GetGUID()) : nullptr;
    if (!session || !IsExpeditionInstance(session->InstanceId))
    {
        error = "You do not have an active expedition.";
        return false;
    }
    if (session->LeaderGuid != player->GetGUID())
    {
        error = "Only the expedition leader can end the run. Use Teleport Out for a temporary exit.";
        return false;
    }
    if (session->IsGroupInCombat())
    {
        error = "You cannot end an expedition during combat.";
        return false;
    }
    EndSession(session->SessionId, false);
    return true;
}
}
