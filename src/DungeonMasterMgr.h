/*
 * mod-dungeon-master — DungeonMasterMgr.h
 * Central session manager singleton.
 */

#ifndef DUNGEON_MASTER_MGR_H
#define DUNGEON_MASTER_MGR_H

#include "DMConfig.h"
#include "DMTypes.h"

#include <map>
#include <mutex>
#include <optional>
#include <unordered_map>

class Player;
class Group;
class Creature;
class Map;
class InstanceMap;
class Item;
class Unit;

namespace DungeonMaster
{

class DungeonMasterMgr
{
    DungeonMasterMgr();
    ~DungeonMasterMgr();

public:
    static DungeonMasterMgr* Instance();

    void Initialize();
    void LoadFromDB();

    // Session lifecycle
    Session*  CreateSession(Player* leader, uint32 difficultyId, uint32 themeId, uint32 mapId, bool scaleToParty = true,
        DifficultyTier const* difficultySnapshot = nullptr, Theme const* themeSnapshot = nullptr,
        Expedition::RunRules const* rulesSnapshot = nullptr, Expedition::Profile const* profileSnapshot = nullptr);
    Session*  GetSession(uint32 sessionId);
    Session*  GetSessionByInstance(uint32 instanceId);
    Session*  GetSessionByPlayer(ObjectGuid playerGuid);
    void      EndSession(uint32 sessionId, bool success);
    bool HasPendingLootRolls(Session const& session) const;
    void      AbandonSession(uint32 sessionId);
    void      CleanupRoguelikeSession(uint32 sessionId, bool success);

    Session* CreateExpedition(Player* leader, Expedition::Mode mode, Expedition::Tier tier, std::string& error);
    bool TeleportExpeditionPlayer(Player* player, bool out, std::string& error);
    bool LeaveExpedition(Player* player, std::string& error);
    void ReleaseExpeditionBinds(Session const& session);

    // Session ops
    bool StartDungeon(Session* session, std::string* failure = nullptr);
    bool ReservePrivateInstance(Session& session, std::string& error);
    bool TeleportPartyIn(Session* session);
    void TeleportPartyOut(Session* session);
    void HandlePlayerDeath(Player* player, Session* session);
    void HandleCreatureDeath(Creature* creature, Session* session);
    void HandleBossDeath(Session* session);
    void ConfirmEncounterRewards(uint64 runId, uint32 sessionId, uint32 encounter, bool completion);
    void OnOriginalGroupMemberRemoved(ObjectGuid group, ObjectGuid member);
    void OnOriginalGroupLeaderChanged(ObjectGuid group, ObjectGuid leader);
    void OnCreatureDeathHook(Creature* creature);

    // Dungeon population
    void ClearDungeonCreatures(InstanceMap* map);
    void PopulateDungeon(Session* session, InstanceMap* map);

    // Rewards
    void FillCreatureLoot(Creature* creature, Session* session, bool isBoss);

    // Cooldowns
    bool   IsOnCooldown(ObjectGuid playerGuid) const;
    void   SetCooldown(ObjectGuid playerGuid, std::optional<uint32> seconds = std::nullopt);
    void   ClearCooldown(ObjectGuid playerGuid);
    uint32 GetRemainingCooldown(ObjectGuid playerGuid) const;

    // Stats & leaderboard
    PlayerStats GetPlayerStats(ObjectGuid guid) const;
    void        LoadAllPlayerStats();
    void        SavePlayerStats(uint32 guidLow);
    void        UpdatePlayerStatsFromSession(const Session& session, bool success);
    void        SaveLeaderboardEntry(const Session& session);
    std::vector<LeaderboardEntry> GetLeaderboard(uint32 mapId, uint32 difficultyId, uint32 limit = 10) const;
    std::vector<LeaderboardEntry> GetOverallLeaderboard(uint32 limit = 10) const;

    void Update(uint32 diff);

    uint32 GetActiveSessionCount() const
    {
        std::lock_guard<std::recursive_mutex> guard(_sessionMutex);
        return static_cast<uint32>(_activeSessions.size());
    }
    bool   CanCreateNewSession()   const;

    bool RefreshScalingContext(Session& session, bool requireOnline, std::string& error);
    bool PrepareActorPull(Creature* creature);
    void FinishActorPull(Creature* creature);
    bool RecoverActorHome(Creature* creature);
    bool HasActiveScalingPull(Session const& session) const;
    bool CanEquipDuringPull(Player* player, uint8 slot, Item const* replacement);
    uint32 LimitSessionDamage(Unit* target, Unit* attacker, uint32 damage, bool percentHealth,
        bool finalDamage = false);

    // Env damage scaling
    bool  IsSessionCreature(ObjectGuid playerGuid, ObjectGuid creatureGuid);
    bool  IsSessionBoss(ObjectGuid playerGuid, ObjectGuid creatureGuid);
    float GetEnvironmentalDamageScale(ObjectGuid playerGuid);
    float GetSessionCreatureDamageScale(ObjectGuid playerGuid, ObjectGuid creatureGuid);

    Position    GetDungeonEntrance(uint32 mapId);
    std::string GetSessionStatusString(const Session* session) const;
    uint8       ComputeEffectiveLevel(Player* leader) const;

    void DistributeRoguelikeRewards(uint32 tier, uint64 rewardRunId, uint32 goldRemaining,
        std::vector<RoguelikePlayerData> const& participants);

    // -----------------------------------------------------------------------
    // Creature level ownership.
    //
    // Anything that re-runs Creature::SelectLevel() (respawn, UpdateEntry) or
    // calls SetLevel() from another module reverts a Dungeon Master creature to
    // its creature_template level, undoing the level band for the run. We record
    // what was assigned so it can be re-asserted. Deliberately independent of
    // which module caused the drift.
    // -----------------------------------------------------------------------
    void RegisterOwnedCreature(ObjectGuid guid, uint8 level, uint32 maxHealth, uint32 instanceId);
    bool RegisterEnvironmentCreature(Creature* creature, uint64 runId);
    bool GetOwnedIdentity(ObjectGuid guid, uint32 instanceId, Expedition::ActorIdentity& identity) const;
    bool GetOwnedCreature(ObjectGuid guid, uint32 instanceId, uint8& level, uint32& maxHealth) const;
    void SetOwnedVisual(ObjectGuid guid, uint32 instanceId, Expedition::VisualScaleLimit visual);
    bool GetOwnedVisual(ObjectGuid guid, uint32 instanceId, Expedition::VisualScaleLimit& visual) const;
    void ForgetOwnedCreature(ObjectGuid guid, uint32 instanceId);
    void ForgetOwnedCreaturesForInstance(uint32 instanceId);
    static bool HasOwnedCreatures();

    // Level + stat scaling for a creature summoned by a Dungeon Master mob.
    bool ScaleSummonedCreature(Creature* creature, Session* session, uint64 visualSeed = 0);

private:
    std::vector<SpawnPoint> GetSpawnPointsForMap(uint32 mapId, uint32 bossCandidates = 0);
    uint32 SelectCreatureForTheme(Theme const* theme, bool isBoss, Session const* session = nullptr,
        Expedition::RandomStream* random = nullptr);
    uint32 SelectDungeonBoss(Theme const* theme, Session const* session = nullptr,
        Expedition::RandomStream* random = nullptr);
    std::vector<uint32> DungeonBossCandidates(Theme const* theme, Session const* session) const;
    bool ConfigureActorBudget(Session const& session, SpawnedCreature& actor) const;

    void   EarnEncounterRewards(Session& session, Creature* creature, uint32 encounter, bool completion);
    uint32 SelectRewardItem(uint8 level, uint8 quality, uint32 playerClass, Session const* session = nullptr, Player const* recipient = nullptr);
    uint32 SelectLootItem(uint8 level, uint8 minQuality, uint8 maxQuality, bool equipmentOnly = false,
                          uint32 playerClass = 0, Session const* session = nullptr);

    bool HasFrozenScalingActors(Session const& session, ObjectGuid excluding = ObjectGuid::Empty) const;
    float CalculateHealthMultiplier(const Session* session) const;
    float CalculateDamageMultiplier(const Session* session) const;
    const ClassLevelStatEntry* GetBaseStatsForLevel(uint8 unitClass, uint8 level) const;

    void LoadCreaturePools();
    void LoadDungeonBossPool();
    void LoadClassLevelStats();
    void LoadRewardItems();
    void LoadLootPool();
    void CleanupSession(Session& session);
    void ResolveLootRollTimeout(Session const& session);
    void ActivatePlannedActors(Session& session, InstanceMap* map);
    bool SpawnPlannedActor(Session& session, SpawnedCreature& actor, InstanceMap* map);
    bool TrySpawnPlannedActor(Session& session, SpawnedCreature& actor, InstanceMap* map);
    void CleanupActorProbe(Session const& session, SpawnedCreature& actor, InstanceMap* map);

    std::unordered_map<uint32, Session>      _activeSessions;
    std::unordered_map<uint32, uint32>       _instanceToSession;
    std::unordered_map<ObjectGuid, uint32>   _playerToSession;
    uint32 _nextSessionId = 1;
    mutable std::recursive_mutex _sessionMutex;

    std::unordered_map<ObjectGuid, uint64>   _cooldowns;
    mutable std::mutex _cooldownMutex;

    std::unordered_map<uint32, PlayerStats>  _playerStats;
    mutable std::mutex _statsMutex;

    std::unordered_map<uint32, std::vector<CreaturePoolEntry>> _creaturesByType;
    std::unordered_map<uint32, std::vector<CreaturePoolEntry>> _bossCreatures;
    std::unordered_map<uint32, std::vector<CreaturePoolEntry>> _dungeonBossPool;
    std::unordered_map<uint32, std::vector<CreaturePoolEntry>> _raidBossPool;
    std::unordered_map<uint32, std::vector<CreaturePoolEntry>> _raidTrashPool;

    std::map<std::pair<uint8,uint8>, ClassLevelStatEntry> _classLevelStats;
    std::unordered_map<uint32, std::vector<ObjectGuid>> _instanceCreatureGuids;

    struct OwnedCreature
    {
        Expedition::ActorIdentity Identity;
        uint8  Level      = 0;
        uint32 MaxHealth  = 0;
        bool PullActive = false;
        Expedition::VisualScaleLimit Visual;
    };
    std::map<std::pair<uint32, ObjectGuid>, OwnedCreature> _ownedCreatures;
    mutable std::mutex _ownedMutex;

    std::vector<RewardItem> _rewardItems;
    std::vector<LootPoolItem> _lootPool;

    uint32 _updateTimer = 0;
    static constexpr uint32 UPDATE_INTERVAL = 1000;
};

} // namespace DungeonMaster

#define sDungeonMasterMgr DungeonMaster::DungeonMasterMgr::Instance()

#endif
