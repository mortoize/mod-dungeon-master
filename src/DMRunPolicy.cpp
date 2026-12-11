/* mod-dungeon-master — Run ownership and reward policy, AGPL v3 */
#include "DMRunPolicy.h"

#include <algorithm>
#include <cmath>

namespace DungeonMaster::Expedition
{
bool Owns(ActorIdentity const& actor, uint64_t run, uint32_t map, uint32_t instance)
{
    return run && actor.Actor && actor.Run == run && actor.Map == map && instance && actor.Instance == instance;
}

bool ConfirmActorDeath(ActorLife& state, bool objectPresent, bool actuallyDead)
{
    if (!objectPresent || !actuallyDead || state == ActorLife::DeadConfirmed
        || state == ActorLife::Despawned || state == ActorLife::Cleanup || state == ActorLife::Planned)
        return false;

    state = ActorLife::DeadConfirmed;
    return true;
}

bool Rewardable(ActorRole role)
{
    return role == ActorRole::Boss || role == ActorRole::Trash || role == ActorRole::Rare;
}

std::string AdmissionFailure(uint8_t minimumLevel, Snapshot const& snapshot)
{
    if (minimumLevel < 1 || minimumLevel > 80)
        return "The global admission rule is invalid.";

    if (!snapshot.Participants || snapshot.MinimumLevel < minimumLevel)
        return "Every member, including bots, must be level " + std::to_string(minimumLevel) + " or higher.";

    return {};
}

bool KeepsRunPresent(ParticipantPresence const& participant, uint32_t map, uint32_t instance)
{
    return participant.Online && !participant.Bot && participant.ReturnAllowed && instance
        && SameInstance(map, instance, participant.Map, participant.Instance);
}
bool CanAdvanceFloor(bool complete, bool confirmed, uint32_t pendingEvents)
{
    return complete && confirmed && !pendingEvents;
}
float SpellTemplateAdjustment(bool generatedBudget, uint8_t targetLevel, uint8_t templateLevel,
    float targetBaseDamage, float templateBaseDamage, float soloMultiplier)
{
    if (generatedBudget || !targetLevel || !templateLevel || targetLevel >= templateLevel)
        return 1;

    float ratio = float(targetLevel) / templateLevel;
    float scale = targetBaseDamage > 0 && templateBaseDamage > 1
        ? targetBaseDamage / templateBaseDamage : ratio * ratio;
    return std::clamp(scale * soloMultiplier, .03f, 1.0f);
}

bool EncounterCommitOrder::Enqueue(uint64_t run, uint32_t encounter)
{
    if (!run)
        return false;

    auto& events = _events[run];
    if (std::find(events.begin(), events.end(), encounter) != events.end())
        return false;

    events.push_back(encounter);
    return true;
}
bool EncounterCommitOrder::Start(uint64_t run, uint32_t encounter)
{
    auto found = _events.find(run);
    return found != _events.end() && !found->second.empty() && found->second.front() == encounter
        && _inFlight.insert(run).second;
}
bool EncounterCommitOrder::Finish(uint64_t run, uint32_t encounter, bool committed)
{
    auto found = _events.find(run);
    if (found == _events.end() || found->second.empty() || found->second.front() != encounter || !_inFlight.erase(run))
        return false;

    if (committed)
    {
        found->second.pop_front();
        if (found->second.empty())
            _events.erase(found);
    }
    return true;
}

EmblemRule DefaultEmblemRule(Mode mode)
{
    EmblemRule rule;
    rule.Item = mode == Mode::Party ? 47241 : 49426;
    rule.Enabled = Capacity(mode) != 0;
    return rule;
}

uint32_t EmblemCount(EmblemRule const& rule, uint8_t encounterLevel, uint8_t playerLevel,
                     bool bot, bool completion)
{
    if (!rule.Enabled || !rule.Item || encounterLevel < rule.MinimumEncounterLevel
        || playerLevel < rule.MinimumPlayerLevel || (bot && !rule.BotRecipients))
        return 0;

    return completion ? rule.Completion : rule.PerBoss;
}

uint32_t ApplyDailyCap(uint32_t requested, uint32_t alreadyEarned, uint32_t cap)
{
    if (!cap)
        return requested;

    return alreadyEarned >= cap ? 0 : std::min(requested, cap - alreadyEarned);
}
LegacyRewardBudget LegacyEndRewards(uint32_t tier, uint8_t level)
{
    LegacyRewardBudget budget;
    if (!tier || !level || level > 80)
        return {};

    budget.RareItems = 1;
    budget.Gold = uint32_t(std::min<uint64_t>(uint64_t(level) * 500 * tier, 100000000));
    budget.BonusEpicChance = uint32_t(std::min<uint64_t>(5 + uint64_t(tier) * 5, 80));
    if (tier >= 9)
    {
        budget.RareItems = 3;
        budget.EpicItems = 1;
        budget.BonusEpicChance = 25;
    }
    else if (tier >= 7)
    {
        budget.RareItems = 2;
        budget.EpicItems = 1;
        budget.BonusEpicChance = 0;
    }
    else if (tier >= 5)
        budget.RareItems = 2;
    else if (tier >= 3)
        budget.UncommonItems = 1;

    return budget;
}

float LegacyFloorScale(uint32_t tier, float growth, uint32_t threshold, float factor)
{
    if (tier <= 1 || !std::isfinite(growth) || !std::isfinite(factor)
        || growth <= 0 || !threshold || factor < 1)
        return 1;

    double value = 1;
    if (tier <= threshold)
        value += double(tier - 1) * growth;
    else
    {
        double count = std::min<uint32_t>(tier - threshold, 1000);
        double exponential = std::abs(factor - 1) < .00001f ? count
            : factor * (std::pow(double(factor), count) - 1) / (factor - 1);
        value += double(threshold - 1) * growth + growth * exponential;
    }
    return float(std::clamp(value, 1.0, 1000000.0));
}

}
