/*
 * mod-dungeon-master — Roguelike subsystem types
 * Copyright (C) 2025 — AGPL v3
 */

#ifndef ROGUELIKE_TYPES_H
#define ROGUELIKE_TYPES_H

#include "DMTypes.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"

#include <array>
#include <string>
#include <vector>

namespace DungeonMaster
{

constexpr uint32 MAX_ROGUELIKE_BUFFS   = 30;
constexpr uint32 MAX_ROGUELIKE_AFFIXES = 10;
constexpr float ROGUELIKE_BUFF_PCT_PER_STACK = 10.0f;

enum class RoguelikeRunState : uint8
{
    None = 0,
    Active,
    Ended
};

enum RoguelikeAffix : uint32
{
    AFFIX_NONE        = 0,
    AFFIX_FORTIFIED   = 1,   // trash: +30% HP, +15% dmg
    AFFIX_TYRANNICAL  = 2,   // bosses: +40% HP, +20% dmg
    AFFIX_RAGING      = 3,   // all: +25% dmg
    AFFIX_BOLSTERING  = 4,   // all: +20% HP
    AFFIX_SAVAGE      = 5,   // double elite chance
    AFFIX_COUNT       = 6
};

struct RoguelikeBuff
{
    uint32      Id       = 0;
    uint32      SpellId  = 0;
    std::string Name;
    uint32      Weight   = 100;
};

struct AffixDef
{
    RoguelikeAffix  Id            = AFFIX_NONE;
    std::string     Name;
    float           TrashHpMult   = 1.0f;
    float           TrashDmgMult  = 1.0f;
    float           BossHpMult    = 1.0f;
    float           BossDmgMult   = 1.0f;
    float           EliteChanceMult = 1.0f;
};

struct RoguelikePlayerData
{
    ObjectGuid  PlayerGuid;
    Position    OriginalPosition;
    uint32      OriginalMapId = 0;
    uint8 RewardLevel = 1;
    uint32 LastCompletedTier = 0;
    uint32 HighestAttemptedTier = 1;
    uint32 FloorsCleared = 0;
    uint32 MobsKilled = 0;
    uint32 BossesKilled = 0;
    uint32 Deaths = 0;
    bool IsBot = false;
    bool EarnedCompletion = false;
    std::array<std::vector<uint32>, 3> RewardChoices;
};

struct RoguelikeRun
{
    uint32              RunId            = 0;
    ObjectGuid          LeaderGuid;
    RoguelikeRunState   State            = RoguelikeRunState::None;

    uint32  ThemeId              = 0;       // 0 = random each floor
    uint32  BaseDifficultyId     = 0;
    bool    ScaleToParty         = true;
    uint64 RewardRunId = 0;
    uint64 LastRecordedFloorRunId = 0;
    bool WipeEnding = false;
    uint32 GoldRemaining = 100000000;
    uint32 CooldownSeconds = 300;
    DifficultyTier DifficultySnapshot;
    Expedition::RunRules RulesSnapshot;
    Expedition::EncounterSettings EncounterSnapshot;
    Expedition::GeometrySettings GeometrySnapshot;
    Expedition::Profile ProfileSnapshot;
    std::vector<Expedition::Mechanic> MechanicCatalog;
    std::vector<Theme> ThemeCatalog;
    std::vector<uint32> MapCatalog;
    uint32 AffixStartTier = 3;
    uint32 SecondAffixTier = 6;
    uint32 ThirdAffixTier = 10;

    uint32  CurrentTier          = 1;
    uint32  CurrentSessionId     = 0;
    uint32  DungeonsCleared      = 0;
    uint32  PreviousMapId        = 0;

    uint32 BuffStacks = 0;
    uint32 MaximumBuffs = 20;
    float HpGrowth = .10f;
    float DamageGrowth = .08f;
    float ArmorGrowth = .05f;
    uint32 ExponentialThreshold = 5;
    float ExponentialFactor = 1.15f;

    std::vector<RoguelikeAffix> ActiveAffixes;
    std::vector<RoguelikePlayerData> Players;
    std::map<ObjectGuid, Gear::Assessment> GearHighWater;

    uint64  RunStartTime         = 0;
    uint64  TransitionStartTime  = 0;       // grace window for async teleport
    uint32  LastCountdownAnnounce = 999;

    uint32  TotalMobsKilled      = 0;
    uint32  TotalBossesKilled    = 0;
    uint32  TotalDeaths          = 0;

    bool IsActive() const { return State == RoguelikeRunState::Active; }

    bool HasPlayer(ObjectGuid guid) const
    {
        for (const auto& p : Players)
            if (p.PlayerGuid == guid) return true;
        return false;
    }

    RoguelikePlayerData* GetPlayerData(ObjectGuid guid)
    {
        for (auto& p : Players)
            if (p.PlayerGuid == guid) return &p;
        return nullptr;
    }
};

struct RoguelikePlayerStats
{
    uint32 TotalRuns          = 0;
    uint32 HighestTier        = 0;
    uint32 MostFloorsCleared  = 0;
    uint32 TotalFloorsCleared = 0;
    uint32 TotalMobsKilled    = 0;
    uint32 TotalBossesKilled  = 0;
    uint32 TotalDeaths        = 0;
    uint32 LongestRunTime     = 0;  // seconds
};

struct RoguelikeLeaderboardEntry
{
    uint32      Id              = 0;
    uint32      Guid            = 0;
    std::string CharName;
    uint32      TierReached     = 0;
    uint32      DungeonsCleared = 0;
    uint32      TotalKills      = 0;
    uint32      TotalBosses     = 0;
    uint32      TotalDeaths     = 0;
    uint32      RunDuration     = 0;
    uint8       PartySize       = 1;
};

} // namespace DungeonMaster

#endif
