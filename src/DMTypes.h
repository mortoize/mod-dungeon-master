/*
 * mod-dungeon-master — Shared data structures
 * AGPL v3
 */

#ifndef DM_TYPES_H
#define DM_TYPES_H

#include "DMEncounterPolicy.h"
#include "DMExpeditionPolicy.h"
#include "DMGearPolicy.h"
#include "DMMapProfile.h"
#include "DMRunPolicy.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"

#include <map>
#include <set>
#include <string>
#include <vector>

class Player;
class Creature;
class Map;
class InstanceMap;

namespace DungeonMaster
{

constexpr uint32 MAX_DIFFICULTIES      = 10;
constexpr uint32 MAX_THEMES            = 20;
constexpr uint32 MAX_PARTY_SIZE        = 5;

enum class SessionState : uint8
{
    None       = 0,
    Preparing,
    InProgress,
    BossPhase,
    Completed,
    Failed,
    Abandoned
};

struct DifficultyTier
{
    uint32      Id               = 0;
    std::string Name;
    uint8       MinLevel         = 1;
    uint8       MaxLevel         = 80;
    float       HealthMultiplier = 1.0f;
    float       DamageMultiplier = 1.0f;
    float       RewardMultiplier = 1.0f;
    float       MobCountMultiplier = 1.0f;

    bool IsValidForLevel(uint8 level) const { return level >= MinLevel; }
    bool IsOnLevelFor(uint8 level) const { return level >= MinLevel && level <= MaxLevel; }
};

// Groups creature types for themed spawns; -1 = any type
struct Theme
{
    uint32                  Id = 0;
    std::string             Name;
    std::vector<uint32>     CreatureTypes;

    bool IsRandom() const
    {
        return CreatureTypes.size() == 1 && CreatureTypes[0] == uint32(-1);
    }
};

struct DungeonInfo
{
    uint32      MapId       = 0;
    std::string Name;
    uint8       MinLevel    = 1;
    uint8       MaxLevel    = 80;
    Position    EntrancePos;
    bool        IsAvailable = true;
};

struct SpawnPoint
{
    Position    Pos;
    float       DistanceFromEntrance = 0.0f;
    bool        IsBossPosition       = false;
    uint32      EncounterId = 0;
    bool        IsUsed               = false;
};

struct SpawnedCreature
{
    Expedition::ActorIdentity Identity;
    Expedition::ActorLife Life = Expedition::ActorLife::Alive;
    ObjectGuid  Guid;
    uint32      EncounterId = 0;
    Position SpawnPosition;
    uint8 Level = 1;
    uint32 MaximumHealth = 1;
    float DamageMinimum = 1;
    float DamageMaximum = 1;
    uint32 Armor = 0;
    bool PullActive = false;
    uint64 PullEpoch = 0;
    Expedition::ScalingContext PullScaling;
    Expedition::VisualScaleLimit PreparedVisual;
    bool GeometryPrepared = false;
    std::string PreparedDescription;
    uint8 ActivationFailures = 0;
    uint64 NextActivationAttempt = 0;
    uint64 NextDamageTrace = 0;
    uint32      Entry      = 0;
    bool        IsElite    = false;
    bool        IsBoss     = false;
    bool        IsRare     = false;
    bool        IsDead     = false;
    bool        LootFilled = false;   // true once FillCreatureLoot has run post-death
    bool        KillCredited = false; // true once kill XP/count has been awarded
};

struct PendingPhaseCheck
{
    Position    DeathPos;
    uint64      DeathTime  = 0;
    uint32      OrigEntry  = 0;
    bool        Resolved   = false;
};

struct PlayerSessionData
{
    ObjectGuid  PlayerGuid;
    Position    ReturnPosition;
    uint32      ReturnMapId  = 0;
    uint32      MobsKilled   = 0;
    uint32      BossesKilled = 0;
    uint32      Deaths       = 0;
    bool        ReturnCaptured = false;
    bool        IsBot = false;
    bool        ReturnAllowed = true;
    bool        CompletionEligible = false;
    uint8       StartingLevel = 1;
    uint8       OriginalDungeonDifficulty = 0;
    uint8       OriginalRaidDifficulty = 0;
    uint64      LastTeleport = 0;
    float       StartingItemLevel = 0.0f;
    bool GearSourceBacked = false;
    Gear::Assessment GearHighWater;
    Gear::Assessment PullGear;
};

struct Session
{
    uint32          SessionId    = 0;
    ObjectGuid      LeaderGuid;
    SessionState    State        = SessionState::None;

    uint32  DifficultyId    = 0;
    uint32  ThemeId         = 0;
    Theme SelectedTheme;
    uint32  MapId           = 0;
    uint32  InstanceId      = 0;
    bool    ScaleToParty    = true;
    uint32  RoguelikeRunId  = 0;  // 0 = standalone, >0 = roguelike

    uint8   EffectiveLevel = 1;
    uint8   LevelBandMin   = 1;
    uint8   LevelBandMax   = 80;

    uint64  StartTime = 0;
    uint64  EndTime   = 0;
    uint32  TimeLimit = 0;

    std::vector<PlayerSessionData>  Players;
    std::vector<SpawnedCreature>    SpawnedCreatures;
    std::vector<SpawnPoint>         SpawnPoints;
    std::vector<PendingPhaseCheck>  PendingPhaseChecks;
    std::vector<uint32>             RecentCreatureEntries;

    uint32  TotalMobs   = 0;
    uint32  MobsKilled  = 0;
    uint32  TotalBosses = 0;
    uint32  BossesKilled = 0;
    uint32  Wipes       = 0;

    Position EntrancePos;
    bool ExpeditionRun = false;
    Expedition::Profile RunProfile;
    Expedition::Snapshot RunSnapshot;
    Expedition::ScalingContext Scaling;
    uint64 PullSequence = 0;
    std::map<ObjectGuid, Expedition::HazardWindow> HazardWindows;
    Expedition::LootBand LootLimits;
    uint64 Seed = 0;
    uint64 RunId = 0;
    uint64 ParentRunId = 0;
    uint32 FloorEpoch = 0;
    Expedition::RunRules Rules;
    Expedition::EncounterSettings EncounterRules;
    std::vector<Expedition::Mechanic> MechanicCatalog;
    Expedition::GeometrySettings GeometryRules;
    uint32 LayoutId = 0;
    std::vector<Expedition::EncounterAnchor> Encounters;
    mutable Expedition::RandomStream ContentRandom;
    mutable Expedition::RandomStream LootRandom;
    std::set<uint32> ConfirmedRewardEvents;
    uint32 PendingRewardEvents = 0;
    bool CompletionIntentCommitted = false;
    bool CompletionConfirmed = false;
    uint64 CompletionConfirmedAt = 0;
    bool EndAfterRewards = false;
    bool EndAfterRewardsSuccess = false;
    bool PreflightComplete = false;
    bool EndAfterLoot = false;
    bool EndAfterLootSuccess = false;
    uint64 EndAfterLootAt = 0;
    uint64 EmptySince = 0;
    uint8 NativeDifficulty = 0;
    uint8 OriginalGroupDifficulty = 0;
    ObjectGuid OriginalGroupGuid;

    bool IsSessionCreature(ObjectGuid guid) const
    {
        for (const auto& sc : SpawnedCreatures)
            if (sc.Guid == guid) return true;
        return false;
    }

    bool IsActive() const
    {
        return State == SessionState::InProgress
            || State == SessionState::BossPhase
            || State == SessionState::Preparing;
    }

    bool IsComplete() const { return State == SessionState::Completed; }

    bool HasPlayer(ObjectGuid guid) const
    {
        for (const auto& p : Players)
            if (p.PlayerGuid == guid) return true;
        return false;
    }

    PlayerSessionData const* GetPlayerData(ObjectGuid guid) const
    {
        for (auto const& player : Players)
            if (player.PlayerGuid == guid)
                return &player;

        return nullptr;
    }

    PlayerSessionData* GetPlayerData(ObjectGuid guid)
    {
        for (auto& p : Players)
            if (p.PlayerGuid == guid) return &p;
        return nullptr;
    }

    uint32 GetAlivePlayerCount() const;
    bool   IsPartyWiped() const;
    bool   IsGroupInCombat() const;
};

struct CreaturePoolEntry
{
    uint32 Entry    = 0;
    uint32 Type     = 0;
    uint8  MinLevel = 1;
    uint8  MaxLevel = 80;
};

struct ClassLevelStatEntry
{
    uint32 BaseHP         = 1;
    float  BaseDamage     = 1.0f;
    uint32 BaseArmor      = 0;
    uint32 AttackPower    = 0;
    std::array<float, 3> ExpansionHealth{};
    std::array<float, 3> ExpansionDamage{};
};

struct RewardItem
{
    uint32 Entry         = 0;
    uint32 MinLevel      = 1;
    uint32 MaxLevel      = 80;
    uint16 ItemLevel     = 0;
    uint8  Quality       = 0;       // 0=Poor .. 4=Epic
    uint32 InventoryType = 0;
    uint32 Class         = 0;       // 2=Weapon, 4=Armor
    uint32 SubClass      = 0;
    int32  AllowableClass = -1;
};

struct LootPoolItem
{
    uint32 Entry          = 0;
    uint8  MinLevel       = 0;
    uint16 ItemLevel      = 0;
    uint8  Quality        = 0;
    uint8  ItemClass      = 0;
    uint8  SubClass       = 0;
    int32  AllowableClass = -1;
};

struct PlayerStats
{
    ObjectGuid PlayerGuid;
    uint32 TotalRuns       = 0;
    uint32 CompletedRuns   = 0;
    uint32 FailedRuns      = 0;
    uint32 TotalMobsKilled = 0;
    uint32 TotalBossesKilled = 0;
    uint32 TotalDeaths     = 0;
    uint32 FastestClear    = 0;
};

struct LeaderboardEntry
{
    uint32      Id            = 0;
    uint32      Guid          = 0;
    std::string CharName;
    uint32      MapId         = 0;
    uint32      DifficultyId  = 0;
    uint32      ClearTime     = 0;
    uint8       PartySize     = 1;
    bool        Scaled        = false;
    uint8       EffectiveLevel = 0;
    uint32      MobsKilled    = 0;
    uint32      BossesKilled  = 0;
    uint32      Deaths        = 0;
};

} // namespace DungeonMaster

#endif // DM_TYPES_H
