/*
 * mod-dungeon-master — RoguelikeMgr.cpp
 * Roguelike run manager: multi-dungeon progression, buffs, affixes, transitions.
 */

#include "RoguelikeMgr.h"
#include "DMAccess.h"
#include "Chat.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DMConfig.h"
#include "DMExpeditionRuntime.h"
#include "DatabaseEnv.h"
#include "DungeonMasterMgr.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceSaveMgr.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <random>

namespace DungeonMaster
{

// RNG helpers (thread-local for safety)
static thread_local std::mt19937 tRng{ std::random_device{}() };

template<typename T>
static T RandInt(T lo, T hi)
{
    return std::uniform_int_distribution<T>(lo, hi)(tRng);
}

static void AccumulateFloor(RoguelikeRun& run, Session const& session, bool completed)
{
    run.TotalMobsKilled += session.MobsKilled;
    run.TotalBossesKilled += session.BossesKilled;
    for (auto const& participant : session.Players)
    {
        run.TotalDeaths += participant.Deaths;
        if (auto personal = run.GetPlayerData(participant.PlayerGuid))
        {
            personal->MobsKilled += participant.MobsKilled;
            personal->BossesKilled += participant.BossesKilled;
            personal->Deaths += participant.Deaths;
            if (completed && participant.CompletionEligible)
                ++personal->FloorsCleared;
        }
    }
}

// Singleton
RoguelikeMgr::RoguelikeMgr()  = default;
RoguelikeMgr::~RoguelikeMgr() = default;

RoguelikeMgr* RoguelikeMgr::Instance()
{
    static RoguelikeMgr inst;
    return &inst;
}

// Initialization
void RoguelikeMgr::Initialize()
{
    BuildAffixPool();
    LoadAllRoguelikePlayerStats();
    LOG_INFO("module", "RoguelikeMgr: Initialized — {} affix definitions, {} buff pool entries.",
        _affixDefs.size(), sDMConfig->GetRoguelikeBuffPool().size());
}

void RoguelikeMgr::BuildAffixPool()
{
    _affixDefs.clear();

    // Fortified — trash mobs are significantly harder
    {
        AffixDef a;
        a.Id           = AFFIX_FORTIFIED;
        a.Name         = "Fortified";
        a.TrashHpMult  = 1.30f;
        a.TrashDmgMult = 1.15f;
        a.BossHpMult   = 1.0f;
        a.BossDmgMult  = 1.0f;
        _affixDefs.push_back(a);
    }
    // Tyrannical — bosses are significantly harder
    {
        AffixDef a;
        a.Id           = AFFIX_TYRANNICAL;
        a.Name         = "Tyrannical";
        a.TrashHpMult  = 1.0f;
        a.TrashDmgMult = 1.0f;
        a.BossHpMult   = 1.40f;
        a.BossDmgMult  = 1.20f;
        _affixDefs.push_back(a);
    }
    // Raging — everything hits harder
    {
        AffixDef a;
        a.Id           = AFFIX_RAGING;
        a.Name         = "Raging";
        a.TrashHpMult  = 1.0f;
        a.TrashDmgMult = 1.25f;
        a.BossHpMult   = 1.0f;
        a.BossDmgMult  = 1.25f;
        _affixDefs.push_back(a);
    }
    // Bolstering — everything has more health
    {
        AffixDef a;
        a.Id           = AFFIX_BOLSTERING;
        a.Name         = "Bolstering";
        a.TrashHpMult  = 1.20f;
        a.TrashDmgMult = 1.0f;
        a.BossHpMult   = 1.20f;
        a.BossDmgMult  = 1.0f;
        _affixDefs.push_back(a);
    }
    // Savage — more elites, elites are nastier
    {
        AffixDef a;
        a.Id              = AFFIX_SAVAGE;
        a.Name            = "Savage";
        a.TrashHpMult     = 1.0f;
        a.TrashDmgMult    = 1.10f;
        a.BossHpMult      = 1.0f;
        a.BossDmgMult     = 1.0f;
        a.EliteChanceMult = 2.0f;
        _affixDefs.push_back(a);
    }
}

// RUN LIFECYCLE

bool RoguelikeMgr::StartRun(Player* leader, uint32 difficultyId, uint32 themeId, bool scaleToParty)
{
    if (!leader)
        return false;

    Group* sourceGroup = leader->GetGroup();
    Expedition::Mode runMode = Expedition::ModeForGroup(sourceGroup && sourceGroup->isRaidGroup(),
        sourceGroup ? uint8(sourceGroup->GetRaidDifficulty()) : 0);
    std::string admission;
    auto members = CollectExpeditionMembers(leader, admission);
    if (admission.empty())
        admission = ExpeditionGroupFailure(leader, runMode);

    if (admission.empty())
        admission = Expedition::AdmissionFailure(GetExpeditionSettings().Rules.AdmissionMinimum,
            SnapshotExpeditionMembers(members));

    if (!admission.empty())
    {
        ChatHandler(leader->GetSession()).SendSysMessage(admission);
        return false;
    }
    for (Player* member : members)
        if (sDungeonMasterMgr->GetSessionByPlayer(member->GetGUID()) || IsPlayerInRun(member->GetGUID())
            || sDungeonMasterMgr->IsOnCooldown(member->GetGUID()))
        {
            ChatHandler(leader->GetSession()).SendSysMessage("A group member already has a run or cooldown.");
            return false;
        }

    if (!sDMConfig->IsRoguelikeEnabled())
    {
        ChatHandler(leader->GetSession()).SendSysMessage(
            "|cFFFF0000[Roguelike]|r Roguelike mode is disabled.");
        return false;
    }

    // Check: player not already in a run
    if (IsPlayerInRun(leader->GetGUID()))
    {
        ChatHandler(leader->GetSession()).SendSysMessage(
            "|cFFFF0000[Roguelike]|r You are already in a roguelike run!");
        return false;
    }

    // Check: player not in a DM session
    if (sDungeonMasterMgr->GetSessionByPlayer(leader->GetGUID()))
    {
        ChatHandler(leader->GetSession()).SendSysMessage(
            "|cFFFF0000[Roguelike]|r You are in an active dungeon challenge!");
        return false;
    }

    // Check: cooldown
    if (sDungeonMasterMgr->IsOnCooldown(leader->GetGUID()))
    {
        uint32 rem = sDungeonMasterMgr->GetRemainingCooldown(leader->GetGUID());
        char buf[256];
        snprintf(buf, sizeof(buf),
            "|cFFFF0000[Roguelike]|r Wait |cFFFFFFFF%u|r min |cFFFFFFFF%u|r sec before starting.",
            rem / 60, rem % 60);
        ChatHandler(leader->GetSession()).SendSysMessage(buf);
        return false;
    }

    // Check: can create a session
    if (!sDungeonMasterMgr->CanCreateNewSession())
    {
        ChatHandler(leader->GetSession()).SendSysMessage(
            "|cFFFF0000[Roguelike]|r Too many active challenges. Try again later.");
        return false;
    }

    // Build the run
    RoguelikeRun run;
    run.GoldRemaining = GetExpeditionSettings().Rules.LegacyRunGoldCap;
    run.CooldownSeconds = GetExpeditionSettings().Rules.CooldownSeconds;
    run.MaximumBuffs = std::min<uint32>(255, sDMConfig->GetRoguelikeMaxBuffs());
    run.HpGrowth = sDMConfig->GetRoguelikeHpScaling();
    run.DamageGrowth = sDMConfig->GetRoguelikeDmgScaling();
    run.ArmorGrowth = sDMConfig->GetRoguelikeArmorScaling();
    run.ExponentialThreshold = sDMConfig->GetRoguelikeExpThreshold();
    run.ExponentialFactor = sDMConfig->GetRoguelikeExpFactor();
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        run.RunId          = _nextRunId++;
    }
    run.LeaderGuid     = leader->GetGUID();
    run.State          = RoguelikeRunState::Active;
    run.ThemeId        = themeId;
    run.ScaleToParty   = scaleToParty;
    run.CurrentTier    = 1;
    run.RunStartTime   = GameTime::GetGameTime().count();

    // Use the difficulty selected by the player (or fall back to first available)
    run.BaseDifficultyId = difficultyId;
    const DifficultyTier* diff = sDMConfig->GetDifficulty(difficultyId);
    if (!diff)
    {
        const auto& diffs = sDMConfig->GetDifficulties();
        run.BaseDifficultyId = diffs.empty() ? 1 : diffs[0].Id;
    }

    auto selectedDifficulty = sDMConfig->GetDifficulty(run.BaseDifficultyId);
    if (!selectedDifficulty)
        return false;

    run.DifficultySnapshot = *selectedDifficulty;
    run.RulesSnapshot = GetExpeditionSettings().Rules;
    run.RulesSnapshot.Emblems = GetExpeditionSettings().Emblems[uint32(runMode)][0];
    run.ProfileSnapshot = GetExpeditionProfile(runMode, Expedition::Tier::Normal);
    run.ProfileSnapshot.Scaling = run.RulesSnapshot.Scaling;
    run.ProfileSnapshot.HealthMultiplier = selectedDifficulty->HealthMultiplier;
    run.ProfileSnapshot.DamageMultiplier = selectedDifficulty->DamageMultiplier;
    run.EncounterSnapshot = GetExpeditionSettings().EncounterRules;
    run.GeometrySnapshot = GetExpeditionSettings().GeometryRules;
    run.ThemeCatalog = sDMConfig->GetThemes();
    run.AffixStartTier = sDMConfig->GetRoguelikeAffixStartTier();
    run.SecondAffixTier = sDMConfig->GetRoguelikeSecondAffixTier();
    run.ThirdAffixTier = sDMConfig->GetRoguelikeThirdAffixTier();
    std::vector<uint32> destinations;
    if (runMode == Expedition::Mode::Party)
    {
        for (auto dungeon : sDMConfig->GetDungeonsForLevel(selectedDifficulty->MinLevel, selectedDifficulty->MaxLevel))
            destinations.push_back(dungeon->MapId);
    }
    else
        for (auto const& profile : Expedition::MapProfiles())
            destinations.push_back(profile.MapId);

    for (uint32 mapId : destinations)
    {
        auto profile = Expedition::FindMapProfile(mapId);
        auto entry = sMapStore.LookupEntry(mapId);
        Difficulty native = runMode == Expedition::Mode::Raid25 ? RAID_DIFFICULTY_25MAN_NORMAL : REGULAR_DIFFICULTY;
        auto mapDifficulty = GetDownscaledMapDifficultyData(mapId, native);
        if (profile && entry && mapDifficulty && sDMConfig->IsDungeonAllowed(mapId)
            && Expedition::MapSupportsMode(runMode, entry->IsRaid(), mapDifficulty->maxPlayers)
            && profile->Status == Expedition::MapSupport::Adapted
            && !GetExpeditionSettings().DisabledMaps.count(mapId)
            && Expedition::ChooseMapLayout(*profile, run.RunId))
            run.MapCatalog.push_back(mapId);
    }

    // Store original positions for ALL party members
    RoguelikePlayerData ld;
    ld.PlayerGuid       = leader->GetGUID();
    ld.RewardLevel = leader->GetLevel();
    ld.IsBot = IsDungeonMasterBot(leader);
    ld.OriginalMapId    = leader->GetMapId();
    ld.OriginalPosition = { leader->GetPositionX(), leader->GetPositionY(),
                            leader->GetPositionZ(), leader->GetOrientation() };
    run.Players.push_back(ld);

    if (Group* g = leader->GetGroup())
    {
        for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
        {
            Player* m = ref->GetSource();
            if (m && m != leader && m->IsInWorld())
            {
                // Check: group member not in another run
                if (IsPlayerInRun(m->GetGUID()))
                    continue;
                if (sDungeonMasterMgr->GetSessionByPlayer(m->GetGUID()))
                    continue;

                RoguelikePlayerData md;
                md.PlayerGuid       = m->GetGUID();
                md.RewardLevel = m->GetLevel();
                md.IsBot = IsDungeonMasterBot(m);
                md.OriginalMapId    = m->GetMapId();
                md.OriginalPosition = { m->GetPositionX(), m->GetPositionY(),
                                        m->GetPositionZ(), m->GetOrientation() };
                run.Players.push_back(md);
            }
        }
    }

    // Select the first dungeon
    uint32 mapId = SelectRandomDungeon(run);
    if (!mapId)
    {
        ChatHandler(leader->GetSession()).SendSysMessage(
            "|cFFFF0000[Roguelike]|r No dungeons available for your level!");
        return false;
    }

    // Clear cooldowns for all party members so they can enter
    for (const auto& pd : run.Players)
        sDungeonMasterMgr->ClearCooldown(pd.PlayerGuid);

    // Create the DM session with the player's scaling choice
    auto selectedTheme = std::find_if(run.ThemeCatalog.begin(), run.ThemeCatalog.end(),
        [themeId](Theme const& theme) { return theme.Id == themeId; });
    if (selectedTheme == run.ThemeCatalog.end() && !run.ThemeCatalog.empty() && !themeId)
        selectedTheme = run.ThemeCatalog.begin() + RandInt<size_t>(0, run.ThemeCatalog.size() - 1);

    if (selectedTheme == run.ThemeCatalog.end())
        return false;

    Session* session = sDungeonMasterMgr->CreateSession(leader, run.BaseDifficultyId, selectedTheme->Id,
        mapId, run.ScaleToParty, &run.DifficultySnapshot, &*selectedTheme, &run.RulesSnapshot, &run.ProfileSnapshot);
    if (!session)
    {
        ChatHandler(leader->GetSession()).SendSysMessage(
            "|cFFFF0000[Roguelike]|r Failed to create dungeon session!");
        return false;
    }

    run.ProfileSnapshot = session->RunProfile;
    run.MechanicCatalog = session->MechanicCatalog;
    session->EncounterRules = run.EncounterSnapshot;
    session->GeometryRules = run.GeometrySnapshot;
    // Tag the session as roguelike
    session->RoguelikeRunId = run.RunId;
    run.RewardRunId = session->RunId;
    session->ParentRunId = run.RewardRunId;
    session->FloorEpoch = run.CurrentTier;
    session->RunProfile.GoldCap = std::min(session->RunProfile.GoldCap, run.GoldRemaining);
    run.GoldRemaining -= session->RunProfile.GoldCap;
    run.CurrentSessionId    = session->SessionId;

    for (auto const& participant : session->Players)
        run.GearHighWater[participant.PlayerGuid] = participant.GearHighWater;

    // Start the dungeon
    if (!sDungeonMasterMgr->StartDungeon(session))
    {
        ChatHandler(leader->GetSession()).SendSysMessage(
            "|cFFFF0000[Roguelike]|r Failed to initialize dungeon!");
        sDungeonMasterMgr->CleanupRoguelikeSession(session->SessionId, false);
        return false;
    }

    if (!sDungeonMasterMgr->TeleportPartyIn(session))
    {
        ChatHandler(leader->GetSession()).SendSysMessage(
            "|cFFFF0000[Roguelike]|r Teleport failed!");
        sDungeonMasterMgr->CleanupRoguelikeSession(session->SessionId, false);
        return false;
    }

    // No buff on tier 1 — first +10% earned after clearing floor 1
    run.BuffStacks = 0;

    // Grace period for async teleport
    run.TransitionStartTime = GameTime::GetGameTime().count();

    // Select affixes for tier 1 (may be none if affix start tier > 1)
    SelectAffixesForTier(run);

    // Register the run
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        _activeRuns[run.RunId] = run;
        _sessionToRun[run.CurrentSessionId] = run.RunId;
        for (const auto& pd : run.Players)
            _playerToRun[pd.PlayerGuid] = run.RunId;
    }

    // Announce
    const Theme* theme = sDMConfig->GetTheme(themeId);
    char buf[256];
    snprintf(buf, sizeof(buf),
        "|cFF00FFFF[Roguelike]|r |cFFFFD700%s|r started a Roguelike Run! "
        "Theme: |cFF00FF00%s|r — How far can you go?",
        leader->GetName().c_str(),
        theme ? theme->Name.c_str() : "Random");

    for (const auto& pd : run.Players)
        if (Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid))
            ChatHandler(p->GetSession()).SendSysMessage(buf);

    // Announce active affixes if any are present at tier 1
    if (!run.ActiveAffixes.empty())
    {
        std::string affixNames = GetActiveAffixNames(run.RunId);
        if (!affixNames.empty())
        {
            char affixBuf[512];
            snprintf(affixBuf, sizeof(affixBuf),
                "|cFF00FFFF[Roguelike]|r Active affixes: %s",
                affixNames.c_str());
            for (const auto& pd : run.Players)
                if (Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid))
                    ChatHandler(p->GetSession()).SendSysMessage(affixBuf);
        }
    }

    LOG_INFO("module", "RoguelikeMgr: Run {} started — leader {}, party {}, theme {}, map {}",
        run.RunId, leader->GetName(), run.Players.size(),
        theme ? theme->Name.c_str() : "Random", mapId);

    return true;
}


void RoguelikeMgr::RecordCompletedFloor(uint32 runId, Session const& session)
{
    std::lock_guard<std::mutex> guard(_runMutex);
    auto found = _activeRuns.find(runId);
    if (found == _activeRuns.end() || found->second.CurrentSessionId != session.SessionId
        || found->second.LastRecordedFloorRunId == session.RunId)
        return;

    auto& run = found->second;
    run.LastRecordedFloorRunId = session.RunId;
    AccumulateFloor(run, session, true);
    ++run.DungeonsCleared;
    run.PreviousMapId = session.MapId;
}

void RoguelikeMgr::OnFloorLeaderChanged(uint32 runId, uint32 sessionId, ObjectGuid leader)
{
    std::lock_guard<std::mutex> guard(_runMutex);
    auto found = _activeRuns.find(runId);
    if (found != _activeRuns.end() && found->second.CurrentSessionId == sessionId && found->second.HasPlayer(leader))
        found->second.LeaderGuid = leader;
}

void RoguelikeMgr::OnDungeonCompleted(uint32 runId, uint32 sessionId)
{
    RoguelikeRun* run = nullptr;
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        auto it = _activeRuns.find(runId);
        if (it == _activeRuns.end()) return;
        run = &it->second;
    }

    if (run->CurrentSessionId != sessionId)
    {
        LOG_WARN("module", "RoguelikeMgr: OnDungeonCompleted — session {} != current {}",
            sessionId, run->CurrentSessionId);
        return;
    }

    Session* completed = sDungeonMasterMgr->GetSession(sessionId);
    if (!completed || !Expedition::CanAdvanceFloor(completed->IsComplete(), completed->CompletionConfirmed,
        completed->PendingRewardEvents))
        return;

    RecordCompletedFloor(runId, *completed);

    if (!Access::HasCoverage(*completed))
    {
        AnnounceToRun(*run, "The completed floor is saved. An online participant with DM access is required for another floor.");
        EndRun(runId, true);
        return;
    }

    // Clean up the DM session (no teleport, no cooldown)
    sDungeonMasterMgr->CleanupRoguelikeSession(sessionId, true);

    // Remove old session mapping
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        _sessionToRun.erase(sessionId);
    }

    if (run->CurrentTier >= 1000000)
    {
        EndRun(runId, true);
        return;
    }
    ++run->CurrentTier;

    // Select new affixes
    SelectAffixesForTier(*run);

    // Apply a new buff stack (+10% all stats)
    IncrementBuffStacks(run->RunId);

    // Announce progress
    char buf[512];
    snprintf(buf, sizeof(buf),
        "|cFF00FFFF[Roguelike]|r |cFFFFD700Floor %u cleared!|r "
        "Advancing to |cFFFF0000Tier %u|r...",
        run->DungeonsCleared, run->CurrentTier);

    // Append active affixes
    std::string affixStr;
    for (RoguelikeAffix afxId : run->ActiveAffixes)
    {
        for (const auto& def : _affixDefs)
        {
            if (def.Id == afxId)
            {
                if (!affixStr.empty()) affixStr += ", ";
                affixStr += "|cFFFF8800" + def.Name + "|r";
                break;
            }
        }
    }
    if (!affixStr.empty())
    {
        size_t len = strlen(buf);
        snprintf(buf + len, sizeof(buf) - len, " Affixes: %s", affixStr.c_str());
    }

    AnnounceToRun(*run, buf);

    // Grace period for abandoned detection
    run->TransitionStartTime = GameTime::GetGameTime().count();

    // Transition to the next dungeon
    if (!TransitionToNextDungeon(*run))
    {
        // Failed to create next dungeon — end the run gracefully
        char failBuf[256];
        snprintf(failBuf, sizeof(failBuf),
            "|cFFFF0000[Roguelike]|r No more dungeons available! "
            "Run ended at |cFFFFD700Tier %u|r after |cFFFFFFFF%u|r floors.",
            run->CurrentTier, run->DungeonsCleared);
        AnnounceToRun(*run, failBuf);
        EndRun(run->RunId, true);
    }
}

// Handle party wipe
void RoguelikeMgr::OnPartyWipe(uint32 runId)
{
    RoguelikeRun* run = nullptr;
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        auto it = _activeRuns.find(runId);
        if (it == _activeRuns.end()) return;
        run = &it->second;
    }

    run->WipeEnding = true;
    if (Session* pending = sDungeonMasterMgr->GetSession(run->CurrentSessionId);
        pending && (pending->PendingRewardEvents || sDungeonMasterMgr->HasPendingLootRolls(*pending)))
    {
        sDungeonMasterMgr->EndSession(pending->SessionId, false);
        return;
    }
    // Accumulate stats from the final session
    Session* session = sDungeonMasterMgr->GetSession(run->CurrentSessionId);
    if (session)
    {
        AccumulateFloor(*run, *session, false);
    }

    // Announce the wipe
    uint32 duration = static_cast<uint32>(
        GameTime::GetGameTime().count() - run->RunStartTime);
    uint32 dm = duration / 60, ds = duration % 60;

    char buf[512];
    snprintf(buf, sizeof(buf),
        "|cFFFF0000[Roguelike]|r |cFFFF4444TOTAL PARTY WIPE!|r "
        "Your run has ended.\n"
        "|cFF00FFFF[Roguelike]|r Final Results:\n"
        "  Tier Reached: |cFFFFD700%u|r\n"
        "  Floors Cleared: |cFFFFFFFF%u|r\n"
        "  Mobs Killed: |cFFFFFFFF%u|r\n"
        "  Bosses Slain: |cFFFFFFFF%u|r\n"
        "  Total Deaths: |cFFFF0000%u|r\n"
        "  Run Duration: |cFF00FFFF%um %02us|r",
        run->CurrentTier, run->DungeonsCleared,
        run->TotalMobsKilled, run->TotalBossesKilled,
        run->TotalDeaths, dm, ds);

    // Resurrect dead players
    for (const auto& pd : run->Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (!p || !p->IsInWorld()) continue;
        p->RemoveFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW);
        if (!p->IsAlive())
        {
            p->ResurrectPlayer(1.0f);
            p->SpawnCorpseBones();
        }
    }

    AnnounceToRun(*run, buf);

    // Save leaderboard
    SaveRoguelikeLeaderboard(*run);

    // Remove all buff stacks (skip mid-teleport players)
    for (const auto& pd : run->Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (p && p->IsInWorld())
            RemoveBuffStacks(p, run->RunId);
    }

    // Clean up the DM session
    if (run->CurrentSessionId != 0)
        sDungeonMasterMgr->CleanupRoguelikeSession(run->CurrentSessionId, false);

    // Teleport everyone back to their original positions
    TeleportRunPlayersOut(*run);

    // Set cooldowns
    for (const auto& pd : run->Players)
        sDungeonMasterMgr->SetCooldown(pd.PlayerGuid, run->CooldownSeconds);

    // Save before erase invalidates the pointer
    uint32 savedTier    = run->CurrentTier;
    uint32 savedCleared = run->DungeonsCleared;
    uint32 savedSessId  = run->CurrentSessionId;

    // Clean up run
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        _sessionToRun.erase(savedSessId);
        for (const auto& pd : run->Players)
            _playerToRun.erase(pd.PlayerGuid);
        _activeRuns.erase(runId);
    }


    LOG_INFO("module", "RoguelikeMgr: Run {} ended (wipe) — tier {}, {} floors cleared.",
        runId, savedTier, savedCleared);
}

// End run gracefully (voluntary exit or no dungeons left)
void RoguelikeMgr::EndRun(uint32 runId, bool announceResults)
{
    RoguelikeRun* run = nullptr;
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        auto it = _activeRuns.find(runId);
        if (it == _activeRuns.end()) return;
        run = &it->second;
    }

    if (run->WipeEnding)
    {
        OnPartyWipe(runId);
        return;
    }
    if (Session* pending = sDungeonMasterMgr->GetSession(run->CurrentSessionId);
        pending && (pending->PendingRewardEvents || sDungeonMasterMgr->HasPendingLootRolls(*pending)))
    {
        sDungeonMasterMgr->EndSession(pending->SessionId, false);
        return;
    }

    if (Session* current = sDungeonMasterMgr->GetSession(run->CurrentSessionId);
        current && current->RunId != run->LastRecordedFloorRunId)
    {
        AccumulateFloor(*run, *current, false);
    }

    if (announceResults)
    {
        uint32 duration = static_cast<uint32>(
            GameTime::GetGameTime().count() - run->RunStartTime);
        uint32 dm = duration / 60, ds = duration % 60;

        char buf[512];
        snprintf(buf, sizeof(buf),
            "|cFF00FFFF[Roguelike]|r Run complete!\n"
            "  Tier Reached: |cFFFFD700%u|r\n"
            "  Floors Cleared: |cFFFFFFFF%u|r\n"
            "  Mobs Killed: |cFFFFFFFF%u|r\n"
            "  Bosses Slain: |cFFFFFFFF%u|r\n"
            "  Run Duration: |cFF00FFFF%um %02us|r",
            run->CurrentTier, run->DungeonsCleared,
            run->TotalMobsKilled, run->TotalBossesKilled,
            dm, ds);
        AnnounceToRun(*run, buf);

    }

    SaveRoguelikeLeaderboard(*run);

    // Resurrect all dead players (skip mid-teleport players)
    for (const auto& pd : run->Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (!p || !p->IsInWorld()) continue;
        p->RemoveFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW);
        if (!p->IsAlive())
        {
            p->ResurrectPlayer(1.0f);
            p->SpawnCorpseBones();
        }
    }

    // Remove buff stacks (skip mid-teleport players)
    for (const auto& pd : run->Players)
        if (Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid))
            if (p->IsInWorld())
                RemoveBuffStacks(p, run->RunId);

    // Distribute roguelike rewards (scaled by tier)
    if (run->DungeonsCleared > 0)
    {
        sDungeonMasterMgr->DistributeRoguelikeRewards(run->CurrentTier, run->RewardRunId, run->GoldRemaining, run->Players);
    }

    // Clean up DM session if one is active
    if (run->CurrentSessionId != 0)
        sDungeonMasterMgr->CleanupRoguelikeSession(run->CurrentSessionId, false);

    // Teleport out
    TeleportRunPlayersOut(*run);

    // Set cooldowns
    for (const auto& pd : run->Players)
        sDungeonMasterMgr->SetCooldown(pd.PlayerGuid, run->CooldownSeconds);

    // Save before erase invalidates the pointer
    uint32 savedTier    = run->CurrentTier;
    uint32 savedCleared = run->DungeonsCleared;
    uint32 savedSessId  = run->CurrentSessionId;

    // Erase run
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        _sessionToRun.erase(savedSessId);
        for (const auto& pd : run->Players)
            _playerToRun.erase(pd.PlayerGuid);
        _activeRuns.erase(runId);
    }


    LOG_INFO("module", "RoguelikeMgr: Run {} ended (graceful) — tier {}, {} floors.",
        runId, savedTier, savedCleared);
}

void RoguelikeMgr::AbandonRun(uint32 runId)
{
    EndRun(runId, true);
}

void RoguelikeMgr::QuitRun(ObjectGuid playerGuid)
{
    uint32 runId = 0;
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        auto it = _playerToRun.find(playerGuid);
        if (it != _playerToRun.end())
            runId = it->second;
    }
    if (runId != 0)
        AbandonRun(runId);
}

// QUERIES

RoguelikeRun* RoguelikeMgr::GetRun(uint32 runId)
{
    std::lock_guard<std::mutex> lock(_runMutex);
    auto it = _activeRuns.find(runId);
    return it != _activeRuns.end() ? &it->second : nullptr;
}

RoguelikeRun* RoguelikeMgr::GetRunBySession(uint32 sessionId)
{
    std::lock_guard<std::mutex> lock(_runMutex);
    auto it = _sessionToRun.find(sessionId);
    if (it != _sessionToRun.end())
    {
        auto rit = _activeRuns.find(it->second);
        return rit != _activeRuns.end() ? &rit->second : nullptr;
    }
    return nullptr;
}

RoguelikeRun* RoguelikeMgr::GetRunByPlayer(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_runMutex);
    auto it = _playerToRun.find(guid);
    if (it != _playerToRun.end())
    {
        auto rit = _activeRuns.find(it->second);
        return rit != _activeRuns.end() ? &rit->second : nullptr;
    }
    return nullptr;
}

uint32 RoguelikeMgr::GetRunIdBySession(uint32 sessionId) const
{
    std::lock_guard<std::mutex> lock(_runMutex);
    auto it = _sessionToRun.find(sessionId);
    return it != _sessionToRun.end() ? it->second : 0;
}

bool RoguelikeMgr::IsPlayerInRun(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> lock(_runMutex);
    return _playerToRun.count(guid) > 0;
}

uint32 RoguelikeMgr::GetActiveRunCount() const
{
    std::lock_guard<std::mutex> lock(_runMutex);
    return static_cast<uint32>(_activeRuns.size());
}

// Scaling (called from PopulateDungeon)

Gear::Assessment RoguelikeMgr::PreserveGearHighWater(uint32 runId, ObjectGuid player, Gear::Assessment const& current)
{
    std::lock_guard<std::mutex> guard(_runMutex);
    auto found = _activeRuns.find(runId);
    if (found == _activeRuns.end())
        return current;

    auto& previous = found->second.GearHighWater[player];
    previous = Expedition::MergeGearHighWater(previous, current);
    return previous;
}

float RoguelikeMgr::GetTierHealthMultiplier(uint32 runId) const
{
    std::lock_guard<std::mutex> guard(_runMutex);
    auto found = _activeRuns.find(runId);
    if (found == _activeRuns.end())
        return 1;

    auto const& run = found->second;
    return Expedition::LegacyFloorScale(run.CurrentTier, run.HpGrowth, run.ExponentialThreshold, run.ExponentialFactor);
}

float RoguelikeMgr::GetTierDamageMultiplier(uint32 runId) const
{
    std::lock_guard<std::mutex> guard(_runMutex);
    auto found = _activeRuns.find(runId);
    if (found == _activeRuns.end())
        return 1;

    auto const& run = found->second;
    return Expedition::LegacyFloorScale(run.CurrentTier, run.DamageGrowth, run.ExponentialThreshold, run.ExponentialFactor);
}

float RoguelikeMgr::GetTierArmorMultiplier(uint32 runId) const
{
    std::lock_guard<std::mutex> guard(_runMutex);
    auto found = _activeRuns.find(runId);
    if (found == _activeRuns.end())
        return 1;

    return Expedition::LegacyFloorScale(found->second.CurrentTier, found->second.ArmorGrowth, UINT32_MAX, 1);
}

void RoguelikeMgr::GetAffixMultipliers(
    uint32 runId, bool isBoss, bool /*isElite*/,
    float& outHpMult, float& outDmgMult, float& outEliteChanceMult) const
{
    outHpMult   = 1.0f;
    outDmgMult  = 1.0f;
    outEliteChanceMult = 1.0f;

    std::lock_guard<std::mutex> lock(_runMutex);
    auto it = _activeRuns.find(runId);
    if (it == _activeRuns.end()) return;

    for (RoguelikeAffix afxId : it->second.ActiveAffixes)
    {
        for (const auto& def : _affixDefs)
        {
            if (def.Id == afxId)
            {
                if (isBoss)
                {
                    outHpMult  *= def.BossHpMult;
                    outDmgMult *= def.BossDmgMult;
                }
                else
                {
                    outHpMult  *= def.TrashHpMult;
                    outDmgMult *= def.TrashDmgMult;
                }
                outEliteChanceMult *= def.EliteChanceMult;
                break;
            }
        }
    }
}

bool RoguelikeMgr::HasActiveAffixes(uint32 runId) const
{
    std::lock_guard<std::mutex> lock(_runMutex);
    auto it = _activeRuns.find(runId);
    return it != _activeRuns.end() && !it->second.ActiveAffixes.empty();
}

std::string RoguelikeMgr::GetActiveAffixNames(uint32 runId) const
{
    std::lock_guard<std::mutex> lock(_runMutex);
    auto it = _activeRuns.find(runId);
    if (it == _activeRuns.end()) return "";

    std::string result;
    for (RoguelikeAffix afxId : it->second.ActiveAffixes)
    {
        for (const auto& def : _affixDefs)
        {
            if (def.Id == afxId)
            {
                if (!result.empty()) result += ", ";
                result += "|cFFFF8800" + def.Name + "|r";
                break;
            }
        }
    }
    return result;
}

// A module-owned aura keeps progression separate from normal paladin blessings.
static constexpr uint32 BUFF_SPELL_ID = 60000;

void RoguelikeMgr::ApplyBuffAura(Player* player, uint32 stacks)
{
    if (!player || !player->IsInWorld() || stacks == 0) return;

    // Remove old aura before reapplying with new stack count
    player->RemoveAura(BUFF_SPELL_ID);

    Aura* aura = player->AddAura(BUFF_SPELL_ID, player);
    if (aura)
    {
        aura->SetStackAmount(uint8(std::min<uint32>(255, stacks)));
        aura->SetMaxDuration(-1);
        aura->SetDuration(-1);
    }
}

void RoguelikeMgr::RecordCompletedFloorRecipient(uint32 runId, ObjectGuid player, uint8 level,
    std::array<std::vector<uint32>, 3> choices)
{
    std::lock_guard<std::mutex> guard(_runMutex);
    auto found = _activeRuns.find(runId);
    if (found == _activeRuns.end())
        return;

    if (auto participant = found->second.GetPlayerData(player))
    {
        participant->EarnedCompletion = true;
        participant->RewardLevel = level;
        participant->LastCompletedTier = found->second.CurrentTier;
        participant->RewardChoices = std::move(choices);
    }
}

void RoguelikeMgr::IncrementBuffStacks(uint32 runId)
{
    RoguelikeRun* run = nullptr;
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        auto it = _activeRuns.find(runId);
        if (it == _activeRuns.end()) return;
        run = &it->second;
    }

    run->BuffStacks = std::min(run->MaximumBuffs, run->BuffStacks + 1);

    for (const auto& pd : run->Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (p && p->IsInWorld())
            ApplyBuffAura(p, run->BuffStacks);
    }

    // Announce
    float totalPct = BUFF_PCT_PER_STACK * run->BuffStacks;
    char buf[256];
    snprintf(buf, sizeof(buf),
        "|cFF00FFFF[Roguelike]|r |cFF00FF00+%.0f%% All Stats|r (Stack %u)",
        totalPct, run->BuffStacks);
    AnnounceToRun(*run, buf);
}

void RoguelikeMgr::ApplyBuffStacks(Player* player, uint32 runId)
{
    if (!player || !player->IsInWorld()) return;

    std::lock_guard<std::mutex> lock(_runMutex);
    auto it = _activeRuns.find(runId);
    if (it == _activeRuns.end()) return;

    if (it->second.BuffStacks == 0) return;
    ApplyBuffAura(player, it->second.BuffStacks);
}

void RoguelikeMgr::RemoveBuffStacks(Player* player, uint32 /*runId*/)
{
    if (!player || !player->IsInWorld()) return;
    player->RemoveAura(BUFF_SPELL_ID);
}

// AFFIX SELECTION

void RoguelikeMgr::SelectAffixesForTier(RoguelikeRun& run)
{
    run.ActiveAffixes.clear();

    uint32 affixStart = run.AffixStartTier;
    uint32 secondAffix = run.SecondAffixTier;
    uint32 thirdAffix = run.ThirdAffixTier;

    if (run.CurrentTier < affixStart || _affixDefs.empty())
        return;

    uint32 numAffixes = 1;
    if (run.CurrentTier >= thirdAffix)
        numAffixes = 3;
    else if (run.CurrentTier >= secondAffix)
        numAffixes = 2;


    std::vector<RoguelikeAffix> pool;
    for (const auto& def : _affixDefs)
        if (def.Id != AFFIX_NONE)
            pool.push_back(def.Id);

    std::shuffle(pool.begin(), pool.end(), tRng);

    for (uint32 i = 0; i < numAffixes && i < pool.size(); ++i)
        run.ActiveAffixes.push_back(pool[i]);
}

// DUNGEON SELECTION

uint32 RoguelikeMgr::SelectRandomDungeon(RoguelikeRun const& run) const
{
    std::vector<DungeonInfo> catalog;
    for (uint32 mapId : run.MapCatalog)
    {
        DungeonInfo info;
        info.MapId = mapId;
        catalog.push_back(info);
    }
    std::vector<DungeonInfo const*> candidates;
    for (auto const& dungeon : catalog)
        candidates.push_back(&dungeon);
    std::erase_if(candidates, [&](DungeonInfo const* dungeon)
    {
        auto entry = sMapStore.LookupEntry(dungeon->MapId);
        Difficulty native = run.ProfileSnapshot.RunMode == Expedition::Mode::Raid25
            ? RAID_DIFFICULTY_25MAN_NORMAL : REGULAR_DIFFICULTY;
        auto mapDifficulty = GetDownscaledMapDifficultyData(dungeon->MapId, native);
        if (!entry || !mapDifficulty || !Expedition::MapSupportsMode(run.ProfileSnapshot.RunMode,
            entry->IsRaid(), mapDifficulty->maxPlayers))
            return true;

        for (auto const& participant : run.Players)
        {
            Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid);
            if (!player || sInstanceSaveMgr->PlayerGetBoundInstance(participant.PlayerGuid, dungeon->MapId, native)
                || !player->Satisfy(sObjectMgr->GetAccessRequirement(dungeon->MapId, native), dungeon->MapId, false))
                return true;
        }
        return false;
    });
    if (candidates.size() > 1)
        std::erase_if(candidates, [&](auto dungeon) { return dungeon->MapId == run.PreviousMapId; });

    return candidates.empty() ? 0 : candidates[RandInt<size_t>(0, candidates.size() - 1)]->MapId;
}

// Transition between dungeons

bool RoguelikeMgr::TransitionToNextDungeon(RoguelikeRun& run)
{
    uint32 mapId = SelectRandomDungeon(run);
    if (!mapId)
    {
        LOG_WARN("module", "RoguelikeMgr: No dungeon available for run {} tier {}",
            run.RunId, run.CurrentTier);
        return false;
    }

    // Find leader or first online player
    Player* leader = ObjectAccessor::FindPlayer(run.LeaderGuid);
    if (!leader)
    {
        for (const auto& pd : run.Players)
        {
            leader = ObjectAccessor::FindPlayer(pd.PlayerGuid);
            if (leader) { run.LeaderGuid = leader->GetGUID(); break; }
        }
    }

    if (!leader)
    {
        LOG_WARN("module", "RoguelikeMgr: No online leader for run {}", run.RunId);
        return false;
    }

    if (!ExpeditionGroupFailure(leader, run.ProfileSnapshot.RunMode).empty())
        return false;

    if (Group* group = leader->GetGroup())
    {
        if (!run.HasPlayer(group->GetLeaderGUID()))
            return false;

        for (auto const& slot : group->GetMemberSlots())
            if (!run.HasPlayer(slot.guid))
                return false;

        leader = ObjectAccessor::FindPlayer(group->GetLeaderGUID());
        if (!leader)
            return false;

        run.LeaderGuid = leader->GetGUID();
    }
    else if (run.Players.size() > 1)
        return false;

    // Clear cooldowns (EndSession might have set them)
    for (const auto& pd : run.Players)
        sDungeonMasterMgr->ClearCooldown(pd.PlayerGuid);

    // Select theme: run-locked theme or random
    uint32 themeId = run.ThemeId;
    if (themeId == 0)
    {
        auto const& themes = run.ThemeCatalog;
        if (!themes.empty())
            themeId = themes[RandInt<size_t>(0, themes.size() - 1)].Id;
    }

    // Create the new DM session
    auto theme = std::find_if(run.ThemeCatalog.begin(), run.ThemeCatalog.end(),
        [themeId](Theme const& candidate) { return candidate.Id == themeId; });
    if (theme == run.ThemeCatalog.end())
        return false;

    Session* session = sDungeonMasterMgr->CreateSession(leader, run.BaseDifficultyId, themeId,
        mapId, run.ScaleToParty, &run.DifficultySnapshot, &*theme, &run.RulesSnapshot, &run.ProfileSnapshot);
    if (!session)
    {
        LOG_ERROR("module", "RoguelikeMgr: Failed to create session for run {} tier {}",
            run.RunId, run.CurrentTier);
        return false;
    }

    session->RunProfile = run.ProfileSnapshot;
    for (auto& participant : session->Players)
        if (auto previous = run.GearHighWater.find(participant.PlayerGuid); previous != run.GearHighWater.end())
            participant.GearHighWater = Expedition::MergeGearHighWater(previous->second, participant.GearHighWater);

    session->MechanicCatalog = run.MechanicCatalog;
    session->EncounterRules = run.EncounterSnapshot;
    session->GeometryRules = run.GeometrySnapshot;
    // Tag as roguelike
    session->RoguelikeRunId = run.RunId;
    session->ParentRunId = run.RewardRunId;
    session->FloorEpoch = run.CurrentTier;
    std::string scalingError;
    if (!sDungeonMasterMgr->RefreshScalingContext(*session, true, scalingError))
    {
        sDungeonMasterMgr->CleanupRoguelikeSession(session->SessionId, false);
        return false;
    }
    session->LootLimits = Expedition::ResolveAdaptiveLootBand(session->RunProfile,
        session->EffectiveLevel, session->RunSnapshot.AverageReadiness);
    session->RunProfile.GoldCap = std::min(session->RunProfile.GoldCap, run.GoldRemaining);
    run.GoldRemaining -= session->RunProfile.GoldCap;
    run.CurrentSessionId = session->SessionId;

    // Register session mapping
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        _sessionToRun[session->SessionId] = run.RunId;
    }

    for (auto& participant : session->Players)
        if (auto original = run.GetPlayerData(participant.PlayerGuid))
        {
            participant.ReturnMapId = original->OriginalMapId;
            participant.ReturnPosition = original->OriginalPosition;
            participant.ReturnCaptured = true;
            original->HighestAttemptedTier = std::max(original->HighestAttemptedTier, run.CurrentTier);
        }

    // Start and teleport
    if (!sDungeonMasterMgr->StartDungeon(session))
    {
        LOG_ERROR("module", "RoguelikeMgr: StartDungeon failed for run {}", run.RunId);
        sDungeonMasterMgr->CleanupRoguelikeSession(session->SessionId, false);
        {
            std::lock_guard<std::mutex> lock2(_runMutex);
            _sessionToRun.erase(session->SessionId);
        }
        return false;
    }

    if (!sDungeonMasterMgr->TeleportPartyIn(session))
    {
        LOG_ERROR("module", "RoguelikeMgr: Teleport failed for run {}", run.RunId);
        sDungeonMasterMgr->CleanupRoguelikeSession(session->SessionId, false);
        {
            std::lock_guard<std::mutex> lock2(_runMutex);
            _sessionToRun.erase(session->SessionId);
        }
        return false;
    }

    run.State = RoguelikeRunState::Active;

    const DungeonInfo* dg = sDMConfig->GetDungeon(mapId);
    char buf[256];
    snprintf(buf, sizeof(buf),
        "|cFF00FFFF[Roguelike]|r Entering |cFFFFFFFF%s|r — Tier |cFFFF0000%u|r",
        dg ? dg->Name.c_str() : "Unknown", run.CurrentTier);
    AnnounceToRun(run, buf);

    LOG_INFO("module", "RoguelikeMgr: Run {} transitioned to tier {} — map {} ({})",
        run.RunId, run.CurrentTier, mapId,
        dg ? dg->Name.c_str() : "?");

    return true;
}

void RoguelikeMgr::TeleportRunPlayersOut(RoguelikeRun& run)
{
    for (const auto& pd : run.Players)
    {
        Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid);
        if (!p) continue;

        // Skip players that are mid-teleport or not fully in the world.
        if (!p->IsInWorld())
            continue;

        p->RemoveFlag(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW);
        if (!p->IsAlive())
        {
            p->ResurrectPlayer(1.0f);
            p->SpawnCorpseBones();
        }

        p->TeleportTo(pd.OriginalMapId,
            pd.OriginalPosition.GetPositionX(),
            pd.OriginalPosition.GetPositionY(),
            pd.OriginalPosition.GetPositionZ(),
            pd.OriginalPosition.GetOrientation());
    }
}

// ANNOUNCEMENTS

void RoguelikeMgr::AnnounceToRun(const RoguelikeRun& run, const char* msg)
{
    for (const auto& pd : run.Players)
        if (Player* p = ObjectAccessor::FindPlayer(pd.PlayerGuid))
            if (p->GetSession())
                ChatHandler(p->GetSession()).SendSysMessage(msg);
}

void RoguelikeMgr::AnnounceCountdown(const RoguelikeRun& run, uint32 remainingSec)
{
    char buf[128];
    snprintf(buf, sizeof(buf),
        "|cFF00FFFF[Roguelike]|r Next dungeon in |cFFFFFFFF%u|r second%s...",
        remainingSec, remainingSec != 1 ? "s" : "");
    AnnounceToRun(run, buf);
}


void RoguelikeMgr::Update(uint32 diff)
{
    _updateTimer += diff;
    if (_updateTimer < UPDATE_INTERVAL)
        return;
    _updateTimer = 0;

    std::vector<uint32> toAbandon;
    std::vector<RoguelikeRun> snapshots;
    {
        std::lock_guard<std::mutex> lock(_runMutex);
        for (auto const& [id, run] : _activeRuns)
            snapshots.push_back(run);
    }
    // Never hold the Rogue mutex while acquiring the session mutex: death hooks
    // acquire session ownership before recording Rogue participation.
    for (auto const& run : snapshots)
    {
        uint64 now = GameTime::GetGameTime().count();
        if (run.TransitionStartTime && now - run.TransitionStartTime < 30)
            continue;

        Session* floor = sDungeonMasterMgr->GetSession(run.CurrentSessionId);
        // Every private floor uses the manager's human-presence EmptyGrace policy.
        // Only a genuinely floorless run uses this orphan fallback.
        if (!floor)
        {
            bool anyOnline = false;
            for (auto const& participant : run.Players)
                if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid); player && player->IsInWorld())
                    anyOnline = true;

            if (!anyOnline)
            {
                toAbandon.push_back(run.RunId);
                continue;
            }
        }
        if (run.State == RoguelikeRunState::Active && run.BuffStacks)
            for (auto const& participant : run.Players)
                if (Player* player = ObjectAccessor::FindPlayer(participant.PlayerGuid);
                    player && player->IsInWorld() && player->IsAlive())
                {
                    if (!floor || !Expedition::SameInstance(floor->MapId, floor->InstanceId,
                        player->GetMapId(), player->GetInstanceId()))
                        player->RemoveAurasDueToSpell(BUFF_SPELL_ID);
                    else if (!player->HasAura(BUFF_SPELL_ID))
                        ApplyBuffAura(player, run.BuffStacks);
                }
    }

    for (uint32 rid : toAbandon)
    {
        LOG_INFO("module", "RoguelikeMgr: Run {} — all players offline, abandoning.", rid);
        EndRun(rid, false);
    }
}

// LEADERBOARD

void RoguelikeMgr::SaveRoguelikeLeaderboard(const RoguelikeRun& run)
{
    uint32 duration = 0;
    if (GameTime::GetGameTime().count() > static_cast<time_t>(run.RunStartTime))
        duration = static_cast<uint32>(GameTime::GetGameTime().count() - run.RunStartTime);

    std::string leaderName = "Unknown";
    if (Player* leader = ObjectAccessor::FindPlayer(run.LeaderGuid))
        leaderName = leader->GetName();

    std::string safeName = leaderName;
    size_t pos = 0;
    while ((pos = safeName.find('\'', pos)) != std::string::npos)
    {
        safeName.replace(pos, 1, "''");
        pos += 2;
    }

    uint8 partySize = static_cast<uint8>(run.Players.size());

    char query[512];
    snprintf(query, sizeof(query),
        "INSERT INTO dm_roguelike_leaderboard "
        "(guid, char_name, tier_reached, dungeons_cleared, total_kills, "
        "total_bosses, total_deaths, run_duration, party_size) "
        "VALUES (%u, '%s', %u, %u, %u, %u, %u, %u, %u)",
        run.LeaderGuid.GetCounter(), safeName.c_str(),
        run.CurrentTier, run.DungeonsCleared,
        run.TotalMobsKilled + run.TotalBossesKilled,
        run.TotalBossesKilled, run.TotalDeaths,
        duration, partySize);
    CharacterDatabase.Execute(query);

    // Also update per-player roguelike stats
    UpdateRoguelikePlayerStats(run);
}

std::vector<RoguelikeLeaderboardEntry> RoguelikeMgr::GetRoguelikeLeaderboard(
    uint32 limit, bool sortByFloors) const
{
    std::vector<RoguelikeLeaderboardEntry> entries;

    char query[512];
    if (sortByFloors)
        snprintf(query, sizeof(query),
            "SELECT id, guid, char_name, tier_reached, dungeons_cleared, "
            "total_kills, total_bosses, total_deaths, run_duration, party_size "
            "FROM dm_roguelike_leaderboard "
            "ORDER BY dungeons_cleared DESC, tier_reached DESC, run_duration ASC "
            "LIMIT %u", limit);
    else
        snprintf(query, sizeof(query),
            "SELECT id, guid, char_name, tier_reached, dungeons_cleared, "
            "total_kills, total_bosses, total_deaths, run_duration, party_size "
            "FROM dm_roguelike_leaderboard "
            "ORDER BY tier_reached DESC, dungeons_cleared DESC, run_duration ASC "
            "LIMIT %u", limit);

    QueryResult result = CharacterDatabase.Query(query);
    if (!result) return entries;

    do
    {
        Field* f = result->Fetch();
        RoguelikeLeaderboardEntry e;
        e.Id              = f[0].Get<uint32>();
        e.Guid            = f[1].Get<uint32>();
        e.CharName        = f[2].Get<std::string>();
        e.TierReached     = f[3].Get<uint32>();
        e.DungeonsCleared = f[4].Get<uint32>();
        e.TotalKills      = f[5].Get<uint32>();
        e.TotalBosses     = f[6].Get<uint32>();
        e.TotalDeaths     = f[7].Get<uint32>();
        e.RunDuration     = f[8].Get<uint32>();
        e.PartySize       = f[9].Get<uint8>();
        entries.push_back(e);
    } while (result->NextRow());

    return entries;
}

// ---------------------------------------------------------------------------
// Roguelike Player Stats
// ---------------------------------------------------------------------------

void RoguelikeMgr::LoadAllRoguelikePlayerStats()
{
    std::lock_guard<std::mutex> lock(_rlStatsMutex);
    _roguelikeStats.clear();

    QueryResult result = CharacterDatabase.Query(
        "SELECT guid, total_runs, highest_tier, most_floors_cleared, "
        "total_floors_cleared, total_mobs_killed, total_bosses_killed, "
        "total_deaths, longest_run_time "
        "FROM dm_roguelike_player_stats");

    if (!result)
    {
        LOG_INFO("module", "RoguelikeMgr: No roguelike player stats found.");
        return;
    }

    uint32 count = 0;
    do
    {
        Field* f = result->Fetch();
        uint32 guidLow = f[0].Get<uint32>();

        RoguelikePlayerStats ps;
        ps.TotalRuns          = f[1].Get<uint32>();
        ps.HighestTier        = f[2].Get<uint32>();
        ps.MostFloorsCleared  = f[3].Get<uint32>();
        ps.TotalFloorsCleared = f[4].Get<uint32>();
        ps.TotalMobsKilled    = f[5].Get<uint32>();
        ps.TotalBossesKilled  = f[6].Get<uint32>();
        ps.TotalDeaths        = f[7].Get<uint32>();
        ps.LongestRunTime     = f[8].Get<uint32>();

        _roguelikeStats[guidLow] = ps;
        ++count;
    } while (result->NextRow());

    LOG_INFO("module", "RoguelikeMgr: Loaded roguelike stats for {} players.", count);
}

RoguelikePlayerStats RoguelikeMgr::GetRoguelikePlayerStats(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> lock(_rlStatsMutex);
    uint32 guidLow = guid.GetCounter();
    auto it = _roguelikeStats.find(guidLow);
    if (it != _roguelikeStats.end())
        return it->second;
    return {};
}

void RoguelikeMgr::UpdateRoguelikePlayerStats(const RoguelikeRun& run)
{
    uint32 duration = 0;
    if (GameTime::GetGameTime().count() > static_cast<time_t>(run.RunStartTime))
        duration = static_cast<uint32>(GameTime::GetGameTime().count() - run.RunStartTime);

    for (const auto& pd : run.Players)
    {
        uint32 guidLow = pd.PlayerGuid.GetCounter();

        {
            std::lock_guard<std::mutex> lock(_rlStatsMutex);
            auto& ps = _roguelikeStats[guidLow];
            ps.TotalRuns++;
            ps.HighestTier = std::max(ps.HighestTier, pd.HighestAttemptedTier);
            ps.MostFloorsCleared = std::max(ps.MostFloorsCleared, pd.FloorsCleared);
            ps.TotalFloorsCleared += pd.FloorsCleared;
            ps.TotalMobsKilled += pd.MobsKilled;
            ps.TotalBossesKilled += pd.BossesKilled;
            ps.TotalDeaths += pd.Deaths;
            if (duration > ps.LongestRunTime)
                ps.LongestRunTime = duration;
        }

        // Persist
        RoguelikePlayerStats ps;
        {
            std::lock_guard<std::mutex> lock(_rlStatsMutex);
            ps = _roguelikeStats[guidLow];
        }

        char query[1024];
        snprintf(query, sizeof(query),
            "INSERT INTO dm_roguelike_player_stats "
            "(guid, total_runs, highest_tier, most_floors_cleared, "
            "total_floors_cleared, total_mobs_killed, total_bosses_killed, "
            "total_deaths, longest_run_time) "
            "VALUES (%u, %u, %u, %u, %u, %u, %u, %u, %u) "
            "ON DUPLICATE KEY UPDATE total_runs=VALUES(total_runs),highest_tier=VALUES(highest_tier),"
            "most_floors_cleared=VALUES(most_floors_cleared),total_floors_cleared=VALUES(total_floors_cleared),"
            "total_mobs_killed=VALUES(total_mobs_killed),total_bosses_killed=VALUES(total_bosses_killed),"
            "total_deaths=VALUES(total_deaths),longest_run_time=VALUES(longest_run_time)",
            guidLow, ps.TotalRuns, ps.HighestTier, ps.MostFloorsCleared,
            ps.TotalFloorsCleared, ps.TotalMobsKilled, ps.TotalBossesKilled,
            ps.TotalDeaths, ps.LongestRunTime);
        CharacterDatabase.Execute(query);
    }
}

} // namespace DungeonMaster
