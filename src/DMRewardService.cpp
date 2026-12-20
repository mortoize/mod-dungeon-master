/* mod-dungeon-master — Durable personal reward delivery, AGPL v3 */
#include "DMRewardService.h"
#include "CharacterAdmissionMgr.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "Config.h"
#include "DMRewardDatabase.h"
#include "DMTypes.h"
#include "DatabaseEnv.h"
#include "DungeonMasterMgr.h"
#include "GameTime.h"
#include "Item.h"
#include "Log.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "StringFormat.h"
#include <atomic>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <tuple>
#include <vector>

namespace DungeonMaster
{
namespace
{
std::atomic<bool> Ready{false};
uint32 PollTimer = 0;
std::mutex RewardMutex;
RewardDatabasePool Rewards;
using ClaimKey = std::tuple<uint64, uint32, uint32, uint8>;
struct EarnRequest
{
    uint64 Run;
    uint32 Event;
    uint32 Guid;
    RewardKind Kind;
    uint32 Item;
    uint32 Amount;
    uint32 Gold;
    uint32 DailyCap;
    uint64 Earned;
};
struct EncounterRequest
{
    uint64 Run;
    uint32 SessionId;
    uint32 Encounter;
    uint32 Actor;
    uint32 Entry;
    uint64 Defeated;
    bool Completion = false;
    std::vector<EarnRequest> Earnings;
    std::string ResultKey;
    uint32 Layout = 0;
    uint32 ClearSeconds = 0;
    uint32 Mobs = 0;
    uint32 Bosses = 0;
    uint32 Deaths = 0;
};
using EncounterKey = std::pair<uint64, uint32>;
thread_local std::unique_ptr<EncounterRequest> CapturingEncounter;
std::deque<EncounterRequest> EncounterQueue;
std::map<EncounterKey, EncounterRequest> QueuedEncounters;
Expedition::EncounterCommitOrder CommitOrder;
std::deque<EarnRequest> EarnQueue;
std::map<ClaimKey, EarnRequest> QueuedEarnings;
std::set<ClaimKey> InFlight;
std::vector<TransactionCallback> Commits;
std::unique_ptr<QueryCallback> PendingQuery;

void BindKey(CharacterDatabasePreparedStatement* stmt, uint8 offset, ClaimKey const& key)
{
    auto [run, event, guid, kind] = key;
    stmt->SetData(offset, run);
    stmt->SetData(offset + 1, event);
    stmt->SetData(offset + 2, guid);
    stmt->SetData(offset + 3, kind);
}
void Retry(ClaimKey const& key, std::string const& reason)
{
    if (!Ready)
        return;

    auto* stmt = Rewards.Statement(RewardStatement::Retry);
    stmt->SetData(0, reason);
    BindKey(stmt, 1, key);
    Rewards.Execute(stmt);
}
void AppendEarning(CharacterDatabaseTransaction const& trans, EarnRequest const& request)
{
    auto const& r = request;
    uint32 day = uint32(r.Earned / DAY);
    ClaimKey key{r.Run, r.Event, r.Guid, uint8(r.Kind)};
    bool budgeted = r.Item && r.Kind == RewardKind::Emblem;
    bool capped = budgeted && r.DailyCap;
    if (budgeted)
    {
        auto* budget = Rewards.Statement(RewardStatement::EnsureBudget);
        budget->SetData(0, r.Guid);
        budget->SetData(1, r.Item);
        budget->SetData(2, day);
        trans->Append(budget); // This row is locked until the claim and counter commit together.
    }
    auto* claim = Rewards.Statement(capped ? RewardStatement::CappedClaim : RewardStatement::Claim);
    BindKey(claim, 0, key);
    claim->SetData(4, r.Item);
    claim->SetData(5, r.Amount);
    if (capped)
    {
        claim->SetData(6, r.DailyCap);
        claim->SetData(7, r.Gold);
        claim->SetData(8, r.Earned);
        claim->SetData(9, day);
        claim->SetData(10, r.DailyCap);
        claim->SetData(11, r.Guid);
        claim->SetData(12, r.Item);
        claim->SetData(13, day);
    }
    else
    {
        claim->SetData(6, r.Gold);
        claim->SetData(7, r.Earned);
        claim->SetData(8, day);
        claim->SetData(9, uint8(!r.Amount && !r.Gold));
    }
    trans->Append(claim);
    if (budgeted)
    {
        auto* spend = Rewards.Statement(RewardStatement::SpendBudget);
        BindKey(spend, 0, key);
        spend->SetData(4, r.Guid);
        spend->SetData(5, r.Item);
        spend->SetData(6, day);
        // ROW_COUNT is the preceding INSERT IGNORE: duplicate callbacks spend zero budget.
        trans->Append(spend);
    }
}
void StageEarning(EarnRequest const& request, bool synchronous = false)
{
    ClaimKey key{request.Run, request.Event, request.Guid, uint8(request.Kind)};
    auto trans = CharacterDatabase.BeginTransaction();
    AppendEarning(trans, request);
    if (synchronous)
    {
        Rewards.DirectCommitTransaction(trans);
        return;
    }
    auto callback = Rewards.AsyncCommitTransaction(trans);
    callback.AfterComplete([key, request](bool success)
    {
        std::lock_guard<std::mutex> guard(RewardMutex);
        if (success)
            QueuedEarnings.erase(key);
        else
        {
            EarnQueue.push_back(request);
            LOG_ERROR("module", "DungeonMaster: earn transaction failed; queued reward will retry");
        }
    });
    Commits.push_back(std::move(callback));
}
void StageEncounter(EncounterRequest const& request, bool synchronous = false)
{
    auto trans = CharacterDatabase.BeginTransaction();
    auto* encounter = Rewards.Statement(RewardStatement::Encounter);
    encounter->SetData(0, request.Run);
    encounter->SetData(1, request.Encounter);
    encounter->SetData(2, request.Actor);
    encounter->SetData(3, request.Entry);
    encounter->SetData(4, request.Defeated);
    trans->Append(encounter);
    for (auto const& earning : request.Earnings)
        AppendEarning(trans, earning);

    if (request.Completion)
    {
        auto* completed = Rewards.Statement(RewardStatement::EndRun);
        completed->SetData(0, std::string("completed"));
        completed->SetData(1, request.Defeated);
        completed->SetData(2, request.Run);
        trans->Append(completed);
        if (!request.ResultKey.empty())
        {
            auto* result = Rewards.Statement(RewardStatement::Result);
            result->SetData(0, request.Run);
            result->SetData(1, request.ResultKey);
            result->SetData(2, request.Layout);
            result->SetData(3, request.ClearSeconds);
            result->SetData(4, request.Mobs);
            result->SetData(5, request.Bosses);
            result->SetData(6, request.Deaths);
            trans->Append(result);
        }
    }
    if (synchronous)
    {
        Rewards.DirectCommitTransaction(trans);
        return;
    }
    auto callback = Rewards.AsyncCommitTransaction(trans);
    callback.AfterComplete([request](bool success)
    {
        {
            std::lock_guard<std::mutex> guard(RewardMutex);
            CommitOrder.Finish(request.Run, request.Encounter, success);
            if (success)
                QueuedEncounters.erase({request.Run, request.Encounter});
            else
                EncounterQueue.push_front(request);
        }
        if (success && Ready)
            sDungeonMasterMgr->ConfirmEncounterRewards(request.Run, request.SessionId,
                request.Encounter, request.Completion);
        else if (!success)
            LOG_ERROR("module", "DungeonMaster: encounter reward intent commit failed; pending event will retry");
    });
    Commits.push_back(std::move(callback));

}
}
void InitializeRewardService()
{
    CharacterAdmissionMgr::Instance().RegisterCheck("dungeon-rewards.persistence",
                                                    [](uint32 guid)
                                                    {
                                                        std::lock_guard<std::mutex> guard(RewardMutex);
                                                        if (!Ready)
                                                            return Acore::AdmissionFailure::Saving;
                                                        for (auto const& [key, request] : QueuedEarnings)
                                                            if (request.Guid == guid)
                                                                return Acore::AdmissionFailure::Saving;
                                                        for (auto const& [key, request] : QueuedEncounters)
                                                            for (auto const& earning : request.Earnings)
                                                                if (earning.Guid == guid)
                                                                    return Acore::AdmissionFailure::Saving;
                                                        for (auto const& key : InFlight)
                                                            if (std::get<2>(key) == guid)
                                                                return Acore::AdmissionFailure::Saving;
                                                        return Acore::AdmissionFailure::None;
                                                    });
    bool schema = true;
    for (char const* table : {"dm_reward_claims", "dm_runs", "dm_run_participants", "dm_run_encounters",
                              "dm_run_results", "dm_run_actor_plans", "dm_cooldowns", "dm_reward_budgets"})
        schema = bool(CharacterDatabase.Query("SHOW TABLES LIKE '{}'", table)) && schema;
    if (!schema)
    {
        LOG_ERROR("module", "DungeonMaster: reward ledger migration missing; admission disabled");
        return;
    }
    Rewards.SetConnectionInfo(sConfigMgr->GetOption<std::string>("CharacterDatabaseInfo", ""), 1, 1);
    if (Rewards.Open() || !Rewards.PrepareStatements())
    {
        LOG_ERROR("module", "DungeonMaster: prepared reward database unavailable; admission disabled");
        return;
    }
    Rewards.DirectExecute(Rewards.Statement(RewardStatement::ResetRuns));
    Rewards.DirectExecute(Rewards.Statement(RewardStatement::SeedBudgets));
    Ready = true;
}

bool RewardServiceReady()
{
    if (!Ready)
        return false;

    std::lock_guard<std::mutex> guard(RewardMutex);
    return QueuedEncounters.size() + QueuedEarnings.size() < 4096;
}

void JournalRun(Session const& session)
{
    if (!Ready || !session.RunId)
        return;

    std::string blueprint = Acore::StringFormat(
        "DM2;seed={};map={};level={};mode={};tier={};ilvl={:.2f};loot={}-{};emblem={}:{}:{};bosses={}",
        session.Seed, session.MapId, session.EffectiveLevel, uint32(session.RunProfile.RunMode),
        uint32(session.RunProfile.Difficulty), session.RunSnapshot.AverageItemLevel,
        session.LootLimits.Minimum, session.LootLimits.Maximum, session.Rules.Emblems.Item,
        session.Rules.Emblems.PerBoss, session.Rules.Emblems.Completion, session.TotalBosses);
    blueprint += Acore::StringFormat(";kind={};parent={};floor={};legacyDifficulty={}",
        session.ExpeditionRun ? "expedition" : session.RoguelikeRunId ? "roguelike" : "legacy",
        session.ParentRunId, session.FloorEpoch, session.DifficultyId);
    blueprint += Acore::StringFormat(";layout={};hp={:.6f};dmg={:.6f};gear={:.4f}:{:.4f}:{:.4f};"
        "phases={}:{}:{}:{}:{};geometry={}:{}:{}:{};ttl={};exit={};xp={};bossHP={};bossDmg={};emblemCap={}",
        session.LayoutId, session.RunProfile.HealthMultiplier, session.RunProfile.DamageMultiplier,
        session.RunProfile.GearReference, session.RunProfile.GearMin, session.RunProfile.GearMax,
        session.EncounterRules.MinimumPhases, session.EncounterRules.MaximumPhases,
        session.EncounterRules.MinimumThreshold, session.EncounterRules.MaximumThreshold,
        session.EncounterRules.MinimumThresholdGap, session.GeometryRules.NarrowBossHeight,
        session.GeometryRules.MediumBossHeight, session.GeometryRules.LargeBossHeight, session.GeometryRules.TrashHeight,
        session.Rules.EmptyGraceSeconds, session.Rules.CompletionDelaySeconds, session.Rules.ExperienceMultiplier,
        session.Rules.BossHealthMultiplier, session.Rules.BossDamageMultiplier, session.Rules.Emblems.DailyCap);
    blueprint += Acore::StringFormat(";goldCap={};parentGoldCap={};timeLimit={}",
        session.RunProfile.GoldCap, session.Rules.LegacyRunGoldCap, session.TimeLimit);
    auto const& scale = session.Scaling;
    blueprint += Acore::StringFormat(";scalingVersion={};power={:.4f}:{:.4f};readiness={:.2f}:{:.2f};"
        "gearFactors={:.4f}:{:.4f};combatBudget={:.4f}:{:.4f};powerFingerprint={};epoch={};"
        "acquisition={};adaptiveLoot={}", scale.Version, scale.OffensivePower, scale.DurabilityPower,
        scale.AverageReadiness, scale.MinimumReadiness, scale.HealthGear, scale.DamageGear,
        scale.Health, scale.Damage, scale.Fingerprint, scale.Epoch,
        session.Rules.Pursuit.AcquisitionRadius, session.RunProfile.AdaptiveLoot);
    for (auto const& actor : session.SpawnedCreatures)
        blueprint += Acore::StringFormat(";actor={}:{}:{}:{}:{:.3f}:{:.3f}:{:.3f}:{}:{}:{:.3f}:{:.3f}",
            actor.Identity.Actor, actor.EncounterId, actor.Entry, uint8(actor.Identity.Role),
            actor.SpawnPosition.GetPositionX(), actor.SpawnPosition.GetPositionY(), actor.SpawnPosition.GetPositionZ(),
            actor.Level, actor.MaximumHealth, actor.DamageMinimum, actor.DamageMaximum);
    auto trans = CharacterDatabase.BeginTransaction();
    auto* run = Rewards.Statement(RewardStatement::Run);
    run->SetData(0, session.RunId);
    run->SetData(1, session.ParentRunId);
    run->SetData(2, session.FloorEpoch);
    run->SetData(3, session.MapId);
    run->SetData(4, session.InstanceId);
    run->SetData(5, session.LayoutId);
    run->SetData(6, uint8(session.RunProfile.RunMode));
    run->SetData(7, uint8(session.RunProfile.Difficulty));
    run->SetData(8, session.EffectiveLevel);
    run->SetData(9, session.Seed);
    run->SetData(10, session.StartTime);
    run->SetData(11, blueprint);
    trans->Append(run);
    for (auto const& participant : session.Players)
    {
        auto* member = Rewards.Statement(RewardStatement::Participant);
        member->SetData(0, session.RunId);
        member->SetData(1, participant.PlayerGuid.GetCounter());
        member->SetData(2, participant.StartingLevel);
        member->SetData(3, participant.StartingItemLevel);
        member->SetData(4, uint8(participant.IsBot));
        trans->Append(member);
    }
    Rewards.CommitTransaction(trans);
}
void JournalActorPlan(Session const& session, SpawnedCreature const& actor, std::string description)
{
    if (!Ready)
        return;

    auto* stmt = Rewards.Statement(RewardStatement::Actor);
    stmt->SetData(0, session.RunId);
    stmt->SetData(1, actor.Identity.Actor);
    stmt->SetData(2, actor.EncounterId);
    stmt->SetData(3, actor.Entry);
    stmt->SetData(4, actor.Level);
    stmt->SetData(5, actor.MaximumHealth);
    stmt->SetData(6, description);
    Rewards.Execute(stmt);
}
void JournalRunResult(Session const& session)
{
    if (!Ready || !session.ExpeditionRun)
        return;

    // Seed varies within a ranking category. Rule, layout and level changes create a separate category.
    std::string key = Acore::StringFormat("DM2/map={}/layout={}/mode={}/tier={}/level={}/hp={}/dmg={}/"
        "gear={}:{}:{}/loot={}-{}/bosses={}/phase={}:{}:{}:{}:{}", session.MapId, session.LayoutId,
        uint32(session.RunProfile.RunMode), uint32(session.RunProfile.Difficulty), session.EffectiveLevel,
        session.RunProfile.HealthMultiplier, session.RunProfile.DamageMultiplier, session.RunProfile.GearReference,
        session.RunProfile.GearMin, session.RunProfile.GearMax, session.LootLimits.Minimum, session.LootLimits.Maximum,
        session.TotalBosses, session.EncounterRules.MinimumPhases, session.EncounterRules.MaximumPhases,
        session.EncounterRules.MinimumThreshold, session.EncounterRules.MaximumThreshold, session.EncounterRules.MinimumThresholdGap);
    key += Acore::StringFormat("/scaling={}/powerBucket={}/durabilityBucket={}/curve={}/adaptiveLoot={}",
        session.Scaling.Version, uint32(session.Scaling.OffensivePower * 10),
        uint32(session.Scaling.DurabilityPower * 10), uint32(session.Rules.Scaling.Curve),
        session.RunProfile.AdaptiveLoot);
    key += Acore::StringFormat("/catalog=2/roster={}/boss={}:{}/elite={}:{}/rare={}:{}/aggro={}/"
        "geometry={}:{}:{}:{}/timing={}:{}/hazards={}", session.RunSnapshot.Participants,
        session.Rules.BossHealthMultiplier, session.Rules.BossDamageMultiplier,
        session.Rules.EliteHealthMultiplier, session.Rules.EliteDamageMultiplier,
        session.Rules.RareHealthMultiplier, session.Rules.RareDamageMultiplier, session.Rules.AggroRadius,
        session.GeometryRules.NarrowBossHeight, session.GeometryRules.MediumBossHeight,
        session.GeometryRules.LargeBossHeight, session.GeometryRules.TrashHeight,
        session.EncounterRules.TransitionGraceMs, session.EncounterRules.MinimumActionGapMs,
        session.EncounterRules.MaximumGroundHazards);
    for (float scale : session.Rules.ModelScales)
        key += Acore::StringFormat(":{}", scale);

    uint32 deaths = 0;
    for (auto const& participant : session.Players)
        deaths += participant.Deaths;

    if (CapturingEncounter && CapturingEncounter->Run == session.RunId)
    {
        CapturingEncounter->ResultKey = key;
        CapturingEncounter->Layout = session.LayoutId;
        CapturingEncounter->ClearSeconds = session.EndTime - session.StartTime;
        CapturingEncounter->Mobs = session.MobsKilled;
        CapturingEncounter->Bosses = session.BossesKilled;
        CapturingEncounter->Deaths = deaths;
        return;
    }
    auto* stmt = Rewards.Statement(RewardStatement::Result);
    stmt->SetData(0, session.RunId);
    stmt->SetData(1, key);
    stmt->SetData(2, session.LayoutId);
    stmt->SetData(3, session.EndTime - session.StartTime);
    stmt->SetData(4, session.MobsKilled);
    stmt->SetData(5, session.BossesKilled);
    stmt->SetData(6, deaths);
    Rewards.Execute(stmt);
}
void JournalRunEnd(Session const& session, bool success)
{
    if (!Ready || !session.RunId)
        return;

    auto* stmt = Rewards.Statement(RewardStatement::EndRun);
    stmt->SetData(0, std::string(success ? "completed" : "aborted"));
    stmt->SetData(1, uint64(GameTime::GetGameTime().count()));
    stmt->SetData(2, session.RunId);
    Rewards.Execute(stmt);
}
void BeginEncounterRewards(Session const& session, uint32 encounter, uint32 actor, uint32 entry)
{
    CapturingEncounter = std::make_unique<EncounterRequest>();
    CapturingEncounter->Run = session.RunId;
    CapturingEncounter->SessionId = session.SessionId;
    CapturingEncounter->Encounter = encounter;
    CapturingEncounter->Actor = actor;
    CapturingEncounter->Entry = entry;
    CapturingEncounter->Defeated = GameTime::GetGameTime().count();
}
void CommitEncounterRewards(bool completion)
{
    if (!CapturingEncounter)
        return;

    CapturingEncounter->Completion = completion;
    std::lock_guard<std::mutex> guard(RewardMutex);
    EncounterKey key{CapturingEncounter->Run, CapturingEncounter->Encounter};
    if (QueuedEncounters.emplace(key, *CapturingEncounter).second)
    {
        CommitOrder.Enqueue(key.first, key.second);
        EncounterQueue.push_back(std::move(*CapturingEncounter));
    }

    CapturingEncounter.reset();
}

void EarnReward(Session const& session, uint32 event, ObjectGuid recipient, RewardKind kind,
                uint32 item, uint32 amount, uint32 gold, uint32 dailyCap)
{
    if (!Ready || !session.RunId || !recipient || ((!item || !amount) && !gold))
        return;

    EarnRequest request{session.RunId, event, recipient.GetCounter(), kind,
        item, amount, gold, dailyCap, uint64(GameTime::GetGameTime().count())};
    if (CapturingEncounter && CapturingEncounter->Run == session.RunId)
    {
        request.Earned = CapturingEncounter->Defeated;
        CapturingEncounter->Earnings.push_back(request);
        return;
    }
    // Map-thread producers only copy values; no query or database round trip.
    std::lock_guard<std::mutex> guard(RewardMutex);
    ClaimKey key{session.RunId, event, recipient.GetCounter(), uint8(kind)};
    if (QueuedEarnings.emplace(key, request).second)
        EarnQueue.push_back(request);
}

void UpdateRewardService(uint32 diff)
{
    for (auto it = Commits.begin(); it != Commits.end();)
        it = it->InvokeIfReady() ? Commits.erase(it) : std::next(it);

    if (!Ready || Commits.size() >= 256)
        return;

    uint32 submissionBudget = uint32(256 - Commits.size());
    std::deque<EncounterRequest> events;
    {
        std::lock_guard<std::mutex> guard(RewardMutex);
        std::size_t available = EncounterQueue.size();
        for (std::size_t checked = 0; checked < available && events.size() < 64 && submissionBudget; ++checked)
        {
            EncounterRequest request = std::move(EncounterQueue.front());
            EncounterQueue.pop_front();
            if (CommitOrder.Start(request.Run, request.Encounter))
            {
                events.push_back(std::move(request));
                --submissionBudget;
            }
            else
                EncounterQueue.push_back(std::move(request));
        }
    }
    for (auto const& event : events)
        StageEncounter(event);

    std::deque<EarnRequest> work;
    {
        std::lock_guard<std::mutex> guard(RewardMutex);
        for (uint32 count = 0; count < 64 && submissionBudget && !EarnQueue.empty(); ++count, --submissionBudget)
        {
            work.push_back(EarnQueue.front());
            EarnQueue.pop_front();
        }
    }
    for (auto const& request : work)
        StageEarning(request);

    if (PendingQuery && PendingQuery->InvokeIfReady())
        PendingQuery.reset();

    PollTimer += diff;
    if (PendingQuery || PollTimer < 1000)
        return;

    PollTimer = 0;
    auto query = Rewards.AsyncQuery(Rewards.Statement(RewardStatement::Pending));
    query.WithPreparedCallback([](PreparedQueryResult pending)
    {
        if (!pending)
            return;

        do
        {
            Field* fields = pending->Fetch();
            uint64 run = fields[0].Get<uint64>();
            uint32 event = fields[1].Get<uint32>(), guid = fields[2].Get<uint32>();
            uint8 kind = fields[3].Get<uint8>();
            uint32 itemEntry = fields[4].Get<uint32>(), count = fields[5].Get<uint32>();
            uint32 gold = fields[6].Get<uint32>();
            ClaimKey key{run, event, guid, kind};
            if (InFlight.count(key))
                continue;

            auto admission = std::make_shared<std::vector<CharacterAdmissionMgr::Ticket>>();
            auto& manager = CharacterAdmissionMgr::Instance();
            if (manager.IsActive())
            {
                uint32 const account =
                    sCharacterCache->GetCharacterAccountIdByGuid(ObjectGuid::Create<HighGuid::Player>(guid));
                auto character = manager.BeginLoad(guid, account);
                auto capacity = account ? manager.BeginAccountChange(account) : nullptr;
                if (!character || !capacity)
                {
                    Retry(key, "receiver has a coordinated offline operation");
                    continue;
                }
                admission->push_back(std::move(character));
                admission->push_back(std::move(capacity));
            }
            ItemTemplate const* prototype = itemEntry && count ? sObjectMgr->GetItemTemplate(itemEntry) : nullptr;
            if (itemEntry && count &&
                (!prototype || !prototype->GetMaxStackSize() ||
                 uint64(count) > uint64(prototype->GetMaxStackSize()) * MAX_MAIL_ITEMS))
            {
                Retry(key, "invalid reward item or attachment count");
                LOG_ERROR("module", "DungeonMaster: pending reward has invalid item/count {}:{} for run {}", itemEntry,
                          count, run);
                continue;
            }
            auto trans = CharacterDatabase.BeginTransaction();
            trans->KeepAlive(admission);
            MailDraft draft(
                "Dungeon Master expedition reward",
                "You earned this reward in your expedition. Leaving or reconnecting does not remove earned rewards.");
            std::vector<std::unique_ptr<Item>> items;
            uint32 remaining = count;
            while (prototype && remaining)
            {
                uint32 stack = std::min(remaining, prototype->GetMaxStackSize());
                std::unique_ptr<Item> item(Item::CreateItem(itemEntry, stack, nullptr));
                if (!item || item->GetCount() != stack)
                    break;

                remaining -= stack;
                item->SetOwnerGUID(ObjectGuid::Create<HighGuid::Player>(guid));
                item->SaveToDB(trans);
                items.push_back(std::move(item));
            }
            if (prototype && remaining)
            {
                Retry(key, "reward item creation failed");
                continue;
            }
            for (auto& item : items)
                draft.AddItem(item.release());

            if (gold)
                draft.AddMoney(gold);

            std::unique_ptr<MailDelivery> staged;
            draft.SendMailTo(trans, MailReceiver(guid), MailSender(MAIL_NORMAL, 0, MAIL_STATIONERY_GM),
                MAIL_CHECK_MASK_NONE, 0, 0, false, true, &staged);
            if (!staged)
            {
                Retry(key, "mail hook rejected delivery");
                LOG_ERROR("module", "DungeonMaster: mail hook rejected delivery; earned claim remains pending");
                continue;
            }
            std::shared_ptr<MailDelivery> delivery(std::move(staged));
            auto* delivered = Rewards.Statement(RewardStatement::Delivered);
            BindKey(delivered, 0, key);
            trans->Append(delivered);
            InFlight.insert(key);
            auto callback = Rewards.AsyncCommitTransaction(trans);
            callback.AfterComplete([key, delivery](bool success)
            {
                InFlight.erase(key);
                if (success && delivery)
                    delivery->Publish();
                else if (!success)
                {
                    Retry(key, "delivery transaction failed");
                    LOG_ERROR("module", "DungeonMaster: reward delivery transaction failed; claim remains pending");
                }
            });
            Commits.push_back(std::move(callback));
        } while (pending->NextRow());
    });
    PendingQuery = std::make_unique<QueryCallback>(std::move(query));
}
void ShutdownRewardService()
{
    Ready = false;
    // Shutdown occurs after map workers stop. Flush unsubmitted DTOs before
    // closing the worker queue; completed mail publications remain safe on restart.
    std::vector<EncounterRequest> events;
    {
        std::lock_guard<std::mutex> guard(RewardMutex);
        for (auto const& [key, event] : QueuedEncounters)
            events.push_back(event);

        EncounterQueue.clear();
    }
    for (auto const& event : events)
        StageEncounter(event, true);

    std::deque<EarnRequest> work;
    {
        std::lock_guard<std::mutex> guard(RewardMutex);
        for (auto const& [key, request] : QueuedEarnings)
            work.push_back(request);

        EarnQueue.clear();
    }
    for (auto const& request : work)
        StageEarning(request, true);

    Rewards.Close();
    for (auto& callback : Commits)
        callback.InvokeIfReady();

    Commits.clear();
    PendingQuery.reset();
    CharacterAdmissionMgr::Instance().UnregisterCheck("dungeon-rewards.persistence");
}
}  // namespace DungeonMaster
