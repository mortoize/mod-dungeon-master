/* mod-dungeon-master — Run ownership and reward policy, AGPL v3 */
#include "DMRunPolicy.h"
#include "DMMapProfile.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace DungeonMaster::Expedition
{
std::vector<std::pair<uint32_t, uint32_t>> BossSourceRoster()
{
    std::set<std::pair<uint32_t, uint32_t>> sources;
    for (auto const& profile : MapProfiles())
        if (profile.Status != MapSupport::Excluded)
            for (auto const& layout : profile.Layouts)
                for (auto const& encounter : layout.Encounters)
                    if (encounter.NativeEntry)
                        sources.emplace(profile.MapId, encounter.NativeEntry);

    return {sources.begin(), sources.end()};
}

ActorBaseStats TargetLevelBaseStats(uint8_t level, std::array<float, 3> const& health,
    std::array<float, 3> const& damage, float attackPower, uint32_t armor, uint8_t transitionLevels)
{
    ActorBaseStats result;
    if (!level || level > 83 || !transitionLevels || transitionLevels > 10
        || !std::isfinite(attackPower) || attackPower < 0)
        return result;

    for (uint8_t expansion = 0; expansion < 3; ++expansion)
        if (!std::isfinite(health[expansion]) || health[expansion] <= 0
            || !std::isfinite(damage[expansion]) || damage[expansion] < 0)
            return result;

    uint8_t expansion = level > 70 ? 2 : level > 60 ? 1 : 0;
    float mix = expansion ? std::min(1.0f, float(level - (expansion == 1 ? 60 : 70)) / transitionLevels) : 0;
    uint8_t previous = expansion ? expansion - 1 : 0;
    result.Available = true;
    result.Health = health[previous] + (health[expansion] - health[previous]) * mix;
    result.Damage = damage[previous] + (damage[expansion] - damage[previous]) * mix;
    result.AttackPower = attackPower;
    result.Armor = armor;
    return result;
}

uint8_t GeneratedActorLevel(uint8_t referenceLevel, uint8_t maximumParticipantLevel,
    Tier tier, bool boss, ScalingSettings const& settings)
{
    if (!referenceLevel || referenceLevel > 80 || maximumParticipantLevel > 80
        || uint32_t(tier) >= settings.BossLevelOffsets.size() || !ValidateScalingSettings(settings))
        return 0;

    uint32_t level = boss ? std::max(referenceLevel, maximumParticipantLevel) : referenceLevel;
    return uint8_t(level + (boss ? settings.BossLevelOffsets[uint32_t(tier)] : 0));
}

ActorBaseStats ExtendBossBaseStats(uint8_t level, ActorBaseStats const& at80, ActorBaseStats const& at83)
{
    ActorBaseStats result;
    if (level < 84 || level > 85 || !at80.Available || !at83.Available)
        return result;

    auto extend = [level](float low, float high)
    {
        if (!std::isfinite(low) || !std::isfinite(high) || low <= 1 || high < low)
            return 0.0f;

        return high * std::pow(high / low, float(level - 83) / 3);
    };
    // Continue the measured 80-to-83 Wrath curve; native 84/85 rows contain placeholder HP/armor.
    result.Health = extend(at80.Health, at83.Health);
    result.Damage = extend(at80.Damage, at83.Damage);
    result.AttackPower = extend(at80.AttackPower, at83.AttackPower);
    float armor = extend(float(at80.Armor), float(at83.Armor));
    result.Available = std::isfinite(result.Health) && result.Health > 1
        && std::isfinite(result.Damage) && result.Damage > 0
        && std::isfinite(result.AttackPower) && result.AttackPower > 0
        && std::isfinite(armor) && armor > 1 && armor < float(UINT32_MAX);
    if (result.Available)
        result.Armor = uint32_t(armor);

    return result;
}

ActorBudget BuildActorBudget(uint8_t level, ActorBaseStats const& base, float healthFactor,
    float damageFactor, float armorFactor)
{
    ActorBudget result;
    if (!level || level > 85 || (level > 83 && !base.Available)
        || !std::isfinite(healthFactor) || healthFactor <= 0
        || !std::isfinite(damageFactor) || damageFactor <= 0 || !std::isfinite(armorFactor) || armorFactor < 0)
        return result;

    float baseHealth = base.Available ? base.Health : 100.0f * level;
    float baseDamage = base.Available ? (base.Damage + base.AttackPower / 14) * 2 : float(level);
    if (!std::isfinite(baseHealth) || baseHealth <= 0 || !std::isfinite(baseDamage) || baseDamage < 0)
        return result;

    result.Health = uint32_t(std::clamp<double>(double(baseHealth) * healthFactor, 1, UINT32_MAX));
    result.DamageMinimum = std::max(1.0f, baseDamage * damageFactor);
    result.DamageMaximum = result.DamageMinimum * 1.15f;
    if (!std::isfinite(result.DamageMinimum) || !std::isfinite(result.DamageMaximum))
        return result;

    result.Armor = uint32_t(std::clamp<double>(double(base.Available ? base.Armor : 0) * armorFactor, 0, UINT32_MAX));
    result.Valid = true;
    return result;
}

std::vector<uint32_t> BossTemplateOrder(std::vector<uint32_t> eligible, uint32_t initialEntry,
    uint64_t runSeed, uint32_t encounter, uint32_t maximumCandidates)
{
    if (!initialEntry || !maximumCandidates)
        return {};

    std::sort(eligible.begin(), eligible.end());
    eligible.erase(std::remove(eligible.begin(), eligible.end(), uint32_t{0}), eligible.end());
    eligible.erase(std::unique(eligible.begin(), eligible.end()), eligible.end());
    auto initial = std::lower_bound(eligible.begin(), eligible.end(), initialEntry);
    if (initial == eligible.end() || *initial != initialEntry)
        return {};

    eligible.erase(initial);
    std::vector<uint32_t> order{initialEntry};
    RandomStream random(runSeed, 0x424f535346414c4cULL ^ encounter);
    uint32_t limit = std::min(maximumCandidates, 8u);
    while (!eligible.empty() && order.size() < limit)
    {
        uint32_t choice = random.Next(uint32_t(eligible.size()));
        order.push_back(eligible[choice]);
        eligible.erase(eligible.begin() + choice);
    }
    return order;
}

uint32_t FirstPreparedBossTemplate(std::vector<uint32_t> const& order,
    std::function<bool(uint32_t)> const& prepare)
{
    if (!prepare)
        return 0;

    std::set<uint32_t> visited;
    for (uint32_t entry : order)
    {
        if (visited.size() >= 8)
            break;
        if (entry && visited.insert(entry).second && prepare(entry))
            return entry;
    }
    return 0;
}

bool ActorActivationAllowed(bool boss, uint32_t maximumActors, uint32_t activeActors, uint32_t pendingBosses)
{
    if (!maximumActors || activeActors >= maximumActors)
        return false;

    return boss || maximumActors - activeActors > std::min(pendingBosses, maximumActors);
}

SummonDisposition ClassifyDeferredSummon(DeferredSummon const& summon)
{
    if (!summon.Private || summon.PlayerControlled)
        return SummonDisposition::External;

    if (!summon.Run || !summon.Instance)
        return SummonDisposition::Quarantine;

    if (Owns(summon.Identity, summon.Run, summon.Map, summon.Instance))
        return SummonDisposition::Owned;

    if (summon.VisualHelper)
        return SummonDisposition::Visual;

    return summon.ReviewedEnvironment ? SummonDisposition::Environment : SummonDisposition::Quarantine;
}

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
