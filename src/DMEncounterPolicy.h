/* mod-dungeon-master — deterministic encounter plans, AGPL v3 */
#ifndef DM_ENCOUNTER_POLICY_H
#define DM_ENCOUNTER_POLICY_H

#include "DMExpeditionPolicy.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace DungeonMaster::Expedition
{
enum class Mechanic : uint8_t
{
    Firebomb, FlameBreath, RainOfFire, Conflagration, FlamingCinder, FlameJets, LavaBurst, BurningBite,
    Frostbolt, IceNova, FrostNova, IntenseCold, Blizzard, FrostBlast, FrozenBlows, BitingCold, IcyTouch,
    PhantomBlast, ShadowFissure, ShadowCrash, ShadowBoltVolley, DeathAndDecay, WellOfSouls, WailingSouls,
    SharedSuffering, DarkMatter, MortalStrike, Whirlwind, Shockwave, Pound, GroundSlam, Cleave, Enrage
};
enum class MechanicPattern : uint8_t { Victim, RandomTarget, Cone, SelfArea, Ground, SelfBuff, Summon };
enum class MechanicScaling : uint8_t { Direct, Periodic, WeaponPercent, Unmodified, AdapterRequired };
enum MechanicFlags : uint32_t
{
    MechanicNone = 0, MechanicMovement = 1, MechanicControl = 2, MechanicExternalHelp = 4,
    MechanicGround = 8, MechanicAdds = 16, MechanicMandatoryInterrupt = 32
};

struct MechanicDefinition
{
    Mechanic Id;
    uint32_t RootSpell;
    char const* Name;
    char const* Source;
    MechanicPattern Pattern;
    MechanicScaling Scaling;
    uint32_t SchoolMask;
    uint32_t Flags;
    uint32_t CooldownMs;
    uint32_t TelegraphMs;
    uint32_t LifetimeMs;
    float DamageMultiplier;
    float MinimumArenaRadius;
    uint8_t MinimumLevel;
    bool Ported;
    char const* Restriction;
};

std::vector<MechanicDefinition> const& EncounterMechanics();
MechanicDefinition const& GetMechanic(Mechanic mechanic);
// Multiply in wide arithmetic; invalid inputs fail closed and the final cast is always representable.
int32_t ClampMechanicDamage(double baseDamage, double multiplier);

struct EncounterSettings
{
    uint8_t MinimumPhases = 1;
    uint8_t MaximumPhases = 3;
    uint8_t MinimumThreshold = 15;
    uint8_t MaximumThreshold = 85;
    uint8_t MinimumThresholdGap = 20;
    uint32_t TransitionGraceMs = 3000;
    uint32_t MinimumActionGapMs = 2500;
    uint32_t MaximumGroundHazards = 1;
    uint32_t AddLifetimeMs = 20000;
};

struct EncounterContext
{
    uint64_t RunSeed = 1;
    uint64_t RunId = 0;
    uint32_t EncounterId = 1;
    Mode RunMode = Mode::Party;
    Tier Difficulty = Tier::Normal;
    uint8_t Level = 80;
    uint32_t Participants = 1;
    float RoomRadius = 12.0f;
    // Empty means all ported definitions. The runtime adapter supplies its validated list.
    std::vector<Mechanic> AvailableMechanics;
};

struct EncounterPhase
{
    uint8_t EnterBelowPercent = 100;
    uint32_t SchoolMask = 1;
    std::vector<Mechanic> Mechanics;
};

struct EncounterPlan
{
    uint32_t Version = 2;
    uint32_t EncounterId = 0;
    uint64_t Seed = 0;
    std::vector<EncounterPhase> Phases;
    std::string Failure;
    bool IsValid() const { return Failure.empty() && !Phases.empty(); }
};

std::string ValidateEncounterSettings(EncounterSettings const& settings);
bool MechanicsCompatible(MechanicDefinition const& left, MechanicDefinition const& right);
bool MechanicAllowed(MechanicDefinition const& mechanic, EncounterContext const& context);
EncounterPlan GenerateEncounterPlan(EncounterContext const& context, EncounterSettings const& settings);

// Monotonic state: healing never rewinds and a lethal hit never starts another phase.
class EncounterTimeline
{
public:
    EncounterTimeline(EncounterPlan plan, EncounterSettings settings);
    void Reset();
    void Start(uint64_t nowMs);
    bool Advance(float healthPercent, bool alive, uint64_t nowMs);
    std::optional<Mechanic> Next(uint64_t nowMs, bool casting, uint32_t activeGroundHazards);
    void Stop();
    uint32_t PhaseIndex() const { return _phase; }
    bool IsActive() const { return _active; }
    EncounterPlan const& Plan() const { return _plan; }
private:
    void ArmPhase(uint64_t nowMs, uint32_t graceMs);
    EncounterPlan _plan;
    EncounterSettings _settings;
    std::vector<uint64_t> _deadlines;
    uint64_t _nextAction = 0;
    uint32_t _phase = 0;
    bool _active = false;
};
}
#endif
