/* mod-dungeon-master — deterministic encounter plans, AGPL v3.
 * Spell references: AzerothCore AUTHORS, GPL-2.0-or-later, Playerbot core
 * 03fe795879c9b076116d7fcbc19499dfc871a48c. No native boss AI is copied/run.
 */
#include "DMEncounterPolicy.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <utility>

namespace DungeonMaster::Expedition
{
int32_t ClampMechanicDamage(double baseDamage, double multiplier)
{
    if (!std::isfinite(baseDamage) || !std::isfinite(multiplier) || baseDamage <= 0 || multiplier <= 0)
        return 1;

    double damage = baseDamage * multiplier;
    if (!std::isfinite(damage))
        return std::numeric_limits<int32_t>::max();

    return static_cast<int32_t>(std::clamp(damage, 1.0, double(std::numeric_limits<int32_t>::max())));
}

std::vector<MechanicDefinition> const& EncounterMechanics()
{
    using P = MechanicPattern;
    using S = MechanicScaling;
    static std::vector<MechanicDefinition> const definitions =
    {
        {Mechanic::Firebomb, 47773, "Firebomb", "boss_magus_telestra.cpp", P::Ground, S::Direct, 4, MechanicGround | MechanicMovement, 14500, 2500, 1000, 1.15f, 6, 1, true, "Fixed ground target; damage normalized."},
        {Mechanic::FlameBreath, 56908, "Flame Breath", "boss_sartharion.cpp", P::Cone, S::Direct, 4, MechanicMovement, 17000, 2500, 1500, 1.25f, 7, 1, true, "Victim-facing cone; orientation locked during warning."},
        {Mechanic::RainOfFire, 28794, "Rain of Fire", "boss_faerlina.cpp", P::Ground, S::Periodic, 4, MechanicGround | MechanicMovement, 22000, 2500, 8000, .30f, 9, 1, true, "Owned dynamic object; one shared ground-hazard budget."},
        {Mechanic::Conflagration, 71785, "Conflagration", "icecrown_citadel.cpp", P::RandomTarget, S::AdapterRequired, 4, MechanicControl, 22000, 2000, 6000, 0, 0, 1, false, "Native confuse/periodic-trigger73916 requires an independent adapter."},
        {Mechanic::FlamingCinder, 66681, "Flaming Cinder", "boss_koralon.cpp", P::Ground, S::AdapterRequired, 4, MechanicGround | MechanicMovement, 20000, 2500, 8000, 0, 8, 1, false, "Native trigger66690/VOA script is not approved as a standalone root."},
        {Mechanic::FlameJets, 62680, "Flame Jets", "boss_ignis.cpp", P::SelfArea, S::AdapterRequired, 4, MechanicMovement, 22000, 2500, 1000, 0, 8, 1, false, "Periodic damage/force-cast62681 must be ported together."},
        {Mechanic::LavaBurst, 61924, "Lava Burst", "boss_hodir.cpp", P::Victim, S::Direct, 4, MechanicNone, 9500, 0, 0, .85f, 0, 1, true, "Single-target direct damage; interrupt is optional counterplay."},
        {Mechanic::BurningBite, 66879, "Burning Bite", "boss_northrend_beasts.cpp", P::Victim, S::AdapterRequired, 4, MechanicNone, 16000, 0, 0, 0, 0, 1, false, "Trigger66869 toxin dependency is excluded."},
        {Mechanic::Frostbolt, 28478, "Frostbolt", "boss_kelthuzad.cpp", P::Victim, S::Direct, 16, MechanicNone, 10000, 0, 4000, .80f, 0, 1, true, "Slow retained; direct damage normalized; owned aura cleanup."},
        {Mechanic::IceNova, 47772, "Ice Nova", "boss_magus_telestra.cpp", P::SelfArea, S::Direct, 16, MechanicControl, 22000, 2000, 2000, .55f, 6, 1, true, "Shortened2s stun; never paired with movement-required mechanics."},
        {Mechanic::FrostNova, 62597, "Frost Nova", "boss_thorim.cpp", P::SelfArea, S::Direct, 16, MechanicControl, 21000, 2000, 2000, .55f, 6, 1, true, "Shortened2s root; never paired with movement-required mechanics."},
        {Mechanic::IntenseCold, 48094, "Intense Cold", "boss_keristrasza.cpp", P::SelfArea, S::AdapterRequired, 16, MechanicMovement, 22000, 2500, 8000, 0, 9, 1, false, "48095 stacking/movement logic requires a bespoke port."},
        {Mechanic::Blizzard, 49034, "Blizzard", "boss_novos.cpp", P::Ground, S::Periodic, 16, MechanicGround | MechanicMovement, 22000, 2500, 8000, .28f, 9, 1, true, "Novos ground root, not Sapphiron's autonomous helper."},
        {Mechanic::FrostBlast, 27808, "Frost Blast", "boss_kelthuzad.cpp", P::RandomTarget, S::AdapterRequired, 16, MechanicControl | MechanicExternalHelp, 25000, 2000, 5000, 0, 0, 1, false, "Percent-HP script/external rescue excluded, including solo."},
        {Mechanic::FrozenBlows, 62478, "Frozen Blows", "boss_hodir.cpp", P::SelfBuff, S::AdapterRequired, 16, MechanicNone, 25000, 0, 8000, 0, 0, 1, false, "Proc/periodic62867/64544 requires scaling adapter."},
        {Mechanic::BitingCold, 62188, "Biting Cold", "boss_hodir.cpp", P::SelfArea, S::AdapterRequired, 16, MechanicMovement, 22000, 2500, 8000, 0, 9, 1, false, "Zero-base native scripted stacking effect is not ordinary damage."},
        {Mechanic::IcyTouch, 66021, "Icy Touch", "boss_faction_champions.cpp", P::Victim, S::AdapterRequired, 16, MechanicNone, 13000, 0, 6000, 0, 0, 1, false, "Trigger67767 disease dependency not approved."},
        {Mechanic::PhantomBlast, 68982, "Phantom Blast", "boss_devourer_of_souls.cpp", P::Victim, S::Direct, 32, MechanicNone, 10500, 0, 0, .95f, 0, 1, true, "Direct shadow damage; no native soul-reflection linkage."},
        {Mechanic::ShadowFissure, 27810, "Shadow Fissure", "boss_kelthuzad.cpp", P::Ground, S::AdapterRequired, 32, MechanicGround | MechanicMovement, 21000, 2500, 1000, 0, 8, 1, false, "Summons a native fissure NPC; root alone is not the damaging mechanic."},
        {Mechanic::ShadowCrash, 62659, "Shadow Crash", "boss_general_vezax.cpp", P::Ground, S::AdapterRequired, 32, MechanicGround | MechanicMovement, 19000, 2500, 1000, 0, 8, 1, false, "Knockback destination/caster-field semantics require adapter."},
        {Mechanic::ShadowBoltVolley, 57942, "Shadow Bolt Volley", "boss_herald_volazj.cpp", P::SelfArea, S::Direct, 32, MechanicNone, 18500, 1500, 0, .45f, 0, 1, true, "All-target direct damage, normalized independently of raid mode."},
        {Mechanic::DeathAndDecay, 71001, "Death and Decay", "boss_lady_deathwhisper.cpp", P::Ground, S::Periodic, 32, MechanicGround | MechanicMovement, 22000, 2500, 8000, .28f, 9, 1, true, "Owned fixed ground area with normalized tick damage."},
        {Mechanic::WellOfSouls, 68820, "Well of Souls", "boss_devourer_of_souls.cpp", P::Ground, S::AdapterRequired, 32, MechanicGround | MechanicMovement, 20000, 2500, 8000, 0, 9, 1, false, "68853 trigger/helper lifecycle requires adapter."},
        {Mechanic::WailingSouls, 68899, "Wailing Souls", "boss_devourer_of_souls.cpp", P::Cone, S::AdapterRequired, 32, MechanicMovement, 25000, 3000, 8000, 0, 12, 1, false, "68899 root/68871 child rotation and channel not ported as random casts."},
        {Mechanic::SharedSuffering, 72368, "Shared Suffering", "boss_marwyn.cpp", P::RandomTarget, S::AdapterRequired, 32, MechanicNone, 20000, 0, 6000, 0, 0, 1, false, "Dispel-distribution script requires roster-aware scaling adapter."},
        {Mechanic::DarkMatter, 64450, "Unleashed Dark Matter", "boss_algalon_the_observer.cpp", P::Summon, S::AdapterRequired, 32, MechanicAdds, 25000, 2000, 20000, 0, 10, 1, false, "Native add entry/black-hole target requires owned-actor adapter."},
        {Mechanic::MortalStrike, 16856, "Mortal Strike", "boss_bjarngrim.cpp", P::Victim, S::WeaponPercent, 1, MechanicNone, 14500, 0, 5000, 1, 0, 1, true, "Native weapon percentage retained; heal reduction cleaned by caster GUID."},
        {Mechanic::Whirlwind, 15578, "Whirlwind", "boss_thorim.cpp", P::SelfArea, S::WeaponPercent, 1, MechanicMovement, 18000, 2500, 1000, 1, 7, 1, true, "Native weapon damage, warning and shared action gap."},
        {Mechanic::Shockwave, 72149, "Shockwave", "boss_the_lich_king.cpp", P::Cone, S::WeaponPercent, 1, MechanicMovement, 19000, 2500, 1000, 1, 8, 1, true, "Victim-facing native weapon cone, orientation locked while warning."},
        {Mechanic::Pound, 53509, "Pound", "boss_anubarak.cpp", P::Victim, S::Direct, 1, MechanicNone, 18000, 0, 0, 1.10f, 0, 1, true, "Direct victim damage normalized; native channel/burrow sequence is not inherited."},
        {Mechanic::GroundSlam, 50827, "Ground Slam", "boss_krystallus.cpp", P::SelfArea, S::AdapterRequired, 1, MechanicControl, 23000, 2500, 3000, 0, 10, 1, false, "50833 petrification/shatter and knockback not a standalone damage spell."},
        {Mechanic::Cleave, 15284, "Cleave", "boss_icecrown_gunship_battle.cpp", P::Victim, S::WeaponPercent, 1, MechanicNone, 12000, 0, 0, 1, 0, 1, true, "Native weapon percentage retained; never overwritten by flat damage."},
        {Mechanic::Enrage, 8599, "Enrage", "boss_ossirian.cpp", P::SelfBuff, S::Unmodified, 1, MechanicNone, 28000, 1500, 8000, 1, 0, 10, true, "Short bounded native buff; caster cleanup on phase/reset/death."}
    };
    return definitions;
}

MechanicDefinition const& GetMechanic(Mechanic mechanic)
{
    return EncounterMechanics().at(static_cast<size_t>(mechanic));
}

std::string ValidateEncounterSettings(EncounterSettings const& settings)
{
    if (!settings.MinimumPhases || settings.MaximumPhases > 3 || settings.MinimumPhases > settings.MaximumPhases)
        return "Boss phase counts must satisfy1 <= minimum <= maximum <=3.";

    if (!settings.MinimumThreshold || settings.MaximumThreshold >= 100 || settings.MinimumThreshold > settings.MaximumThreshold)
        return "Boss HP thresholds must satisfy1 <= minimum <= maximum <=99.";

    if (!settings.MinimumThresholdGap || settings.MinimumThresholdGap > 98)
        return "Boss HP threshold gap must be between1 and98 percentage points.";

    if (settings.MaximumPhases == 3 && settings.MaximumThreshold - settings.MinimumThreshold < settings.MinimumThresholdGap)
        return "The configured HP window cannot fit two distinct phase thresholds.";

    if (settings.TransitionGraceMs < 1000 || settings.TransitionGraceMs > 30000
        || settings.MinimumActionGapMs < 1000 || settings.MinimumActionGapMs > 30000)
        return "Boss transition grace/action spacing must be between1000 and30000ms.";

    if (!settings.MaximumGroundHazards || settings.MaximumGroundHazards > 3
        || settings.AddLifetimeMs < 1000 || settings.AddLifetimeMs > 60000)
        return "Boss hazard/add limits are invalid.";

    return {};
}

bool MechanicsCompatible(MechanicDefinition const& left, MechanicDefinition const& right)
{
    if (left.Id == right.Id)
        return false;

    if ((left.Flags & MechanicControl) && (right.Flags & (MechanicMovement | MechanicControl)))
        return false;

    if ((right.Flags & MechanicControl) && (left.Flags & MechanicMovement))
        return false;

    // One persistent area pattern per phase keeps a reachable escape sector.
    return !((left.Flags & MechanicGround) && (right.Flags & MechanicGround));
}

bool MechanicAllowed(MechanicDefinition const& mechanic, EncounterContext const& context)
{
    if (!mechanic.Ported || mechanic.MinimumLevel > context.Level || mechanic.MinimumArenaRadius > context.RoomRadius)
        return false;

    if ((mechanic.Flags & MechanicExternalHelp) && context.Participants < 3)
        return false;

    if (mechanic.Flags & MechanicMandatoryInterrupt)
        return false;

    return context.AvailableMechanics.empty() || std::find(context.AvailableMechanics.begin(),
        context.AvailableMechanics.end(), mechanic.Id) != context.AvailableMechanics.end();
}

EncounterPlan GenerateEncounterPlan(EncounterContext const& context, EncounterSettings const& settings)
{
    EncounterPlan plan;
    plan.EncounterId = context.EncounterId;
    plan.Seed = context.RunSeed ^ (uint64_t(context.EncounterId) * 0x9E3779B97F4A7C15ULL);
    plan.Failure = ValidateEncounterSettings(settings);
    if (!plan.Failure.empty())
        return plan;

    if (!context.EncounterId || !context.Participants || !context.Level || context.Level > 80
        || static_cast<uint8_t>(context.RunMode) > static_cast<uint8_t>(Mode::Raid25)
        || static_cast<uint8_t>(context.Difficulty) > static_cast<uint8_t>(Tier::Mythic)
        || !std::isfinite(context.RoomRadius) || context.RoomRadius <= 0)
    {
        plan.Failure = "Invalid encounter roster, identifier, level or arena geometry.";
        return plan;
    }

    RandomStream random(plan.Seed, 0x5048415345535632ULL);
    uint32_t count = settings.MinimumPhases + random.Next(settings.MaximumPhases - settings.MinimumPhases + 1);
    std::vector<uint8_t> thresholds;
    if (count > 1)
    {
        uint32_t compressedMaximum = settings.MaximumThreshold - (count - 2) * (settings.MinimumThresholdGap - 1);
        std::vector<uint8_t> options(compressedMaximum - settings.MinimumThreshold + 1);
        std::iota(options.begin(), options.end(), settings.MinimumThreshold);
        for (uint32_t i = 0; i < count - 1; ++i)
        {
            uint32_t index = random.Next(options.size());
            thresholds.push_back(options[index]);
            options.erase(options.begin() + index);
        }
        std::sort(thresholds.begin(), thresholds.end());
        for (uint32_t i = 0; i < thresholds.size(); ++i)
            thresholds[i] += i * (settings.MinimumThresholdGap - 1);

        std::reverse(thresholds.begin(), thresholds.end());
    }

    std::array<uint32_t, 4> schools = {4, 16, 32, 1};
    uint32_t previousSchool = 0;
    std::vector<Mechanic> previousLoadout;
    for (uint32_t phaseIndex = 0; phaseIndex < count; ++phaseIndex)
    {
        uint32_t schoolIndex = random.Next(schools.size());
        if (schools[schoolIndex] == previousSchool)
            schoolIndex = (schoolIndex + 1 + random.Next(3)) % schools.size();

        EncounterPhase phase;
        phase.EnterBelowPercent = phaseIndex ? thresholds[phaseIndex - 1] : 100;
        phase.SchoolMask = schools[schoolIndex];
        std::vector<Mechanic> candidates;
        for (auto const& definition : EncounterMechanics())
            if (MechanicAllowed(definition, context) && (definition.SchoolMask == phase.SchoolMask || definition.SchoolMask == 1))
                candidates.push_back(definition.Id);

        // Put a thematic ability first so a fire phase cannot become two physical fillers.
        std::vector<Mechanic> primary;
        for (Mechanic candidate : candidates)
            if (GetMechanic(candidate).SchoolMask == phase.SchoolMask)
                primary.push_back(candidate);

        if (!primary.empty())
            phase.Mechanics.push_back(primary[random.Next(primary.size())]);

        uint32_t desired = 2 + static_cast<uint32_t>(context.Difficulty) + random.Next(2);
        while (!candidates.empty() && phase.Mechanics.size() < desired)
        {
            uint32_t index = random.Next(candidates.size());
            Mechanic candidate = candidates[index];
            candidates.erase(candidates.begin() + index);
            if (std::all_of(phase.Mechanics.begin(), phase.Mechanics.end(), [candidate](Mechanic active)
                { return MechanicsCompatible(GetMechanic(candidate), GetMechanic(active)); }))
                phase.Mechanics.push_back(candidate);
        }

        if (phase.Mechanics.size() < 2)
        {
            plan.Phases.clear();
            plan.Failure = "The approved mechanic pool cannot build a fair two-ability phase in this arena.";
            return plan;
        }

        // Sort for stable diagnostics and compare behavior, not a random list ordering.
        std::sort(phase.Mechanics.begin(), phase.Mechanics.end());
        if (phase.Mechanics == previousLoadout)
        {
            auto replacement = std::find_if(candidates.begin(), candidates.end(), [&](Mechanic candidate)
            {
                return std::all_of(phase.Mechanics.begin(), phase.Mechanics.end(), [&](Mechanic active)
                    { return active == phase.Mechanics.back() || MechanicsCompatible(GetMechanic(candidate), GetMechanic(active)); });
            });
            if (replacement != candidates.end())
                phase.Mechanics.back() = *replacement;
            else
            {
                plan.Phases.clear();
                plan.Failure = "The approved mechanic pool cannot produce distinct phase behavior.";
                return plan;
            }
        }
        previousSchool = phase.SchoolMask;
        previousLoadout = phase.Mechanics;
        plan.Phases.push_back(std::move(phase));
    }
    return plan;
}

EncounterTimeline::EncounterTimeline(EncounterPlan plan, EncounterSettings settings)
    : _plan(std::move(plan)), _settings(settings) { }

void EncounterTimeline::Reset()
{
    Stop();
    _phase = 0;
}

void EncounterTimeline::ArmPhase(uint64_t nowMs, uint32_t graceMs)
{
    _deadlines.clear();
    for (size_t i = 0; i < _plan.Phases[_phase].Mechanics.size(); ++i)
        _deadlines.push_back(nowMs + graceMs + i * _settings.MinimumActionGapMs);

    _nextAction = nowMs + graceMs;
}

void EncounterTimeline::Start(uint64_t nowMs)
{
    Reset();
    _active = _plan.IsValid();
    if (_active)
        ArmPhase(nowMs, _settings.TransitionGraceMs);
}

bool EncounterTimeline::Advance(float healthPercent, bool alive, uint64_t nowMs)
{
    if (!alive || healthPercent <= 0)
    {
        Stop();
        return false;
    }
    if (!_active || !std::isfinite(healthPercent))
        return false;

    uint32_t nextPhase = _phase;
    while (nextPhase + 1 < _plan.Phases.size() && healthPercent <= _plan.Phases[nextPhase + 1].EnterBelowPercent)
        ++nextPhase;

    if (nextPhase == _phase)
        return false;

    _phase = nextPhase;
    ArmPhase(nowMs, _settings.TransitionGraceMs);
    return true;
}

std::optional<Mechanic> EncounterTimeline::Next(uint64_t nowMs, bool casting, uint32_t activeGroundHazards)
{
    if (!_active || casting || nowMs < _nextAction)
        return {};

    auto const& phase = _plan.Phases[_phase];
    for (size_t i = 0; i < phase.Mechanics.size(); ++i)
    {
        auto const& definition = GetMechanic(phase.Mechanics[i]);
        if (nowMs < _deadlines[i] || ((definition.Flags & MechanicGround) && activeGroundHazards >= _settings.MaximumGroundHazards))
            continue;

        _deadlines[i] = nowMs + definition.CooldownMs;
        _nextAction = nowMs + std::max(_settings.MinimumActionGapMs, definition.TelegraphMs + 1000);
        return definition.Id;
    }
    return {};
}

void EncounterTimeline::Stop()
{
    _active = false;
    _deadlines.clear();
    _nextAction = 0;
}
}
