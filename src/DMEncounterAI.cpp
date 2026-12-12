/* mod-dungeon-master — phased generated-boss runtime, AGPL v3.
 * Spell mechanics reference AzerothCore AUTHORS (GPL-2.0-or-later), core
 * 03fe795879c9b076116d7fcbc19499dfc871a48c. Native boss AI is never delegated.
 */
#include "DMEncounterAI.h"

#include "Creature.h"
#include "DMExpeditionRuntime.h"
#include "DMPursuitRuntime.h"
#include "DynamicObject.h"
#include "DungeonMasterMgr.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "Pet.h"
#include "Player.h"
#include "PublicEncounterHazards.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "TemporarySummon.h"
#include "Timer.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace DungeonMaster
{
namespace
{
using namespace Expedition;

bool HasScriptBinding(uint32 spellId, char const* script)
{
    auto bounds = sObjectMgr->GetSpellScriptsBounds(spellId);
    for (auto current = bounds.first; current != bounds.second; ++current)
        if (sObjectMgr->GetScriptName(current->second) == script)
            return true;

    return false;
}

bool ValidRuntimeRoot(MechanicDefinition const& definition)
{
    SpellInfo const* info = sSpellMgr->GetSpellInfo(definition.RootSpell);
    if (!definition.Ported || !info)
        return false;

    if (!HasScriptBinding(definition.RootSpell, "spell_dm_cast_lifecycle"))
        return false;

    auto bindings = sObjectMgr->GetSpellScriptsBounds(definition.RootSpell);
    for (auto current = bindings.first; current != bindings.second; ++current)
    {
        auto const& name = sObjectMgr->GetScriptName(current->second);
        if (name != "spell_dm_cast_lifecycle" && name != "spell_dm_fixed_destination")
            return false;
    }
    if (info->AreaGroupId > 0)
        return false;

    bool damage = false;
    for (auto const& effect : info->GetEffects())
    {
        if (effect.TriggerSpell || effect.Effect == SPELL_EFFECT_INSTAKILL || effect.Effect == SPELL_EFFECT_SUMMON
            || effect.Effect == SPELL_EFFECT_FORCE_CAST || effect.Effect == SPELL_EFFECT_TRIGGER_SPELL)
            return false;

        damage = damage || (definition.Scaling == MechanicScaling::Direct && effect.Effect == SPELL_EFFECT_SCHOOL_DAMAGE)
            || (definition.Scaling == MechanicScaling::Periodic && effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE
                && effect.Effect == SPELL_EFFECT_PERSISTENT_AREA_AURA)
            || (definition.Scaling == MechanicScaling::WeaponPercent
                && (effect.Effect == SPELL_EFFECT_WEAPON_PERCENT_DAMAGE || effect.Effect == SPELL_EFFECT_WEAPON_DAMAGE
                    || effect.Effect == SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL));
    }
    if (definition.Scaling != MechanicScaling::Unmodified && !damage)
        return false;

    if (definition.Id == Mechanic::Firebomb
        && !HasScriptBinding(definition.RootSpell, "spell_dm_fixed_destination"))
        return false;

    return true;
}

uint64 NowMs() { return uint64(GetTimeMS().count()); }

struct VisualHelperScope
{
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    uint64 Expires = 0;
};
std::mutex VisualHelpersMutex;
std::unordered_map<uint64, VisualHelperScope> VisualHelpers;
std::atomic<uint64> CastGeneration{0};

struct PendingMechanic
{
    Mechanic Id = Mechanic::Firebomb;
    ObjectGuid Target;
    Position Destination;
    uint64 CastAt = 0;
    uint64 HazardId = 0;
    float Radius = 0;
    std::vector<PublicEncounter::Hazard> PublishedHazards;
};

class PhasedEncounterAI : public ScriptedAI
{
public:
    PhasedEncounterAI(Creature* creature, EncounterContext context, EncounterSettings const& settings)
        : ScriptedAI(creature), _context(std::move(context)), _settings(settings),
          _timeline(BuildPlan(_context, settings), settings), _mapId(creature->GetMapId()),
          _instanceId(creature->GetInstanceId()), _casterGuid(creature->GetGUID().GetRawValue()),
          _visuals(creature), _pursuit(creature)
    {
        if (!_timeline.Plan().IsValid())
            LOG_ERROR("module", "Dungeon Master encounter{} cannot activate: {}", _context.EncounterId, _timeline.Plan().Failure);
    }

    ~PhasedEncounterAI() override
    {
        PublicEncounter::RemoveCaster(_mapId, _instanceId, _casterGuid);
        std::lock_guard lock(VisualHelpersMutex);
        for (auto guid : _visualGuids)
            VisualHelpers.erase(guid.GetRawValue());
    }

    bool CanUseNativeSpellDifficulty(SpellInfo const*) const override { return false; }

    void Reset() override
    {
        if (!Cleanup())
            return;

        CreatureAI* expected = this;
        Creature* actor = NormalizeGeneratedCombatActor(me);
        if (!actor || actor->AI() != expected)
            return;

        Map* map = actor->GetMap();
        ObjectGuid guid = actor->GetGUID();
        _timeline.Reset();
        actor->SetFaction(14);
        actor->SetReactState(_timeline.Plan().IsValid() ? REACT_AGGRESSIVE : REACT_PASSIVE);
        actor->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
        actor->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC
            | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_PACIFIED);
        actor->RemoveAllAuras();
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        actor->SetPower(POWER_MANA, actor->GetMaxPower(POWER_MANA));
        actor->SetCombatMovement(false);
        sDungeonMasterMgr->FinishActorPull(actor);
        _pursuit.Reset(actor);
        SetGeneratedEncounterState(actor, _context.EncounterId, EncounterStatus::NotStarted);
    }

    void JustEngagedWith(Unit*) override
    {
        if (!_timeline.Plan().IsValid() || !CanActivateGeneratedEncounter(me, _context.EncounterId))
        {
            EnterEvadeMode();
            return;
        }
        Creature* actor = me;
        Map* map = actor->GetMap();
        ObjectGuid guid = actor->GetGUID();
        CreatureAI* expected = this;
        bool prepared = sDungeonMasterMgr->PrepareActorPull(actor);
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        if (!prepared)
        {
            EnterEvadeMode();
            return;
        }
        _timeline.Start(NowMs());
        SetGeneratedEncounterState(actor, _context.EncounterId, EncounterStatus::InProgress);
        AnnouncePhase(false);
    }

    void EnterEvadeMode(EvadeReason reason = EVADE_REASON_OTHER) override
    {
        if (!Cleanup())
            return;

        _timeline.Stop();
        SetGeneratedEncounterState(me, _context.EncounterId, EncounterStatus::NotStarted);
        Creature* actor = me;
        Map* map = actor->GetMap();
        ObjectGuid guid = actor->GetGUID();
        CreatureAI* expected = this;
        actor->SetCannotReachTarget();
        if (!_EnterEvadeMode(reason) || map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        Reset();
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        sScriptMgr->OnUnitEnterEvadeMode(actor, reason);
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        _pursuit.ReturnHome(actor, reason);
    }

    void EvadeTimerExpired() override { me->SetCannotReachTarget(); }
    void JustReachedHome() override { _pursuit.ReachedHome(me); }

    void JustDied(Unit*) override
    {
        if (!Cleanup())
            return;

        _timeline.Stop();
        sDungeonMasterMgr->FinishActorPull(me);
        _pursuit.Reset(me);
        SetGeneratedEncounterState(me, _context.EncounterId, EncounterStatus::Done);
        sDungeonMasterMgr->OnCreatureDeathHook(me);
    }

    void MoveInLineOfSight(Unit*) override
    {
        if (_timeline.Plan().IsValid() && me->IsAlive() && !me->HasReactState(REACT_PASSIVE))
            if (Unit* target = _pursuit.Acquire(me))
                AttackStart(target);
    }

    void AttackStart(Unit* target) override
    {
        if (!_timeline.Plan().IsValid() || !CanActivateGeneratedEncounter(me, _context.EncounterId)
            || !_pursuit.AllowsTarget(me, target, false))
            return;

        Creature* actor = me;
        Map* map = actor->GetMap();
        ObjectGuid guid = actor->GetGUID();
        CreatureAI* expected = this;
        if (!actor->Attack(target, true))
            return;

        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        _pursuit.Update(actor, actor->GetVictim(), FixedTelegraph());
    }

    void UpdateAI(uint32) override
    {
        if (!me->IsAlive())
            return;

        Creature* actor = me;
        Map* map = actor->GetMap();
        ObjectGuid guid = actor->GetGUID();
        CreatureAI* expected = this;
        bool victim = UpdateVictim();
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        if (!victim)
        {
            MoveInLineOfSight(nullptr);
            return;
        }
        // SelectVictim faces the current threat target before returning. Restore
        // the advertised direction without launching a new facing/movement spline.
        if (FixedTelegraph() && !actor->HasUnitState(UNIT_STATE_CANNOT_TURN))
            actor->SetOrientation(_pending->Destination.GetOrientation());

        uint64 now = NowMs();
        if (!PublicEncounter::IsCustomEncounterMode(_mapId, _instanceId))
        {
            EnterEvadeMode();
            return;
        }
        if (_timeline.Advance(actor->GetHealthPct(), actor->IsAlive(), now))
        {
            // Burst crossings jump once; threat and the connected pursuit domain survive.
            if (!CleanupPhase())
                return;

            AnnouncePhase(true);
        }
        std::erase_if(_groundHazards, [now](auto const& hazard) { return hazard.second <= now; });
        if (_pending && now >= _pending->CastAt)
        {
            PendingMechanic pending = *_pending;
            _pending.reset();
            Execute(pending);
            if (map->GetCreature(guid) != actor || actor->AI() != expected)
                return;
        }
        if (auto mechanic = _timeline.Next(now, bool(_pending) || actor->HasUnitState(UNIT_STATE_CASTING),
            _groundHazards.size()))
        {
            Prepare(*mechanic, now);
            if (map->GetCreature(guid) != actor || actor->AI() != expected)
                return;
        }
        auto action = _pursuit.Update(actor, actor->GetVictim(), FixedTelegraph());
        if (map->GetCreature(guid) != actor || actor->AI() != expected)
            return;

        if (action == PursuitAction::ResetNoPath || action == PursuitAction::LostRun)
        {
            EnterEvadeMode(action == PursuitAction::ResetNoPath ? EVADE_REASON_NO_PATH : EVADE_REASON_OTHER);
            return;
        }
        if (!_pending && action == PursuitAction::Melee)
            DoMeleeAttackIfReady();
    }

    bool FixedDestination(uint32 spellId, SpellDestination& destination) const
    {
        if (!_fixedDestination || _fixedDestination->first != spellId)
            return false;

        destination.Relocate(_fixedDestination->second);
        return true;
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != 16129)
        {
            summon->DespawnOrUnsummon(1ms);
            return;
        }
        _visuals.Summon(summon);
        _visualGuids.push_back(summon->GetGUID());
        {
            std::lock_guard lock(VisualHelpersMutex);
            std::erase_if(VisualHelpers, [](auto const& item) { return item.second.Expires <= NowMs(); });
            VisualHelpers[summon->GetGUID().GetRawValue()] = {_mapId, _instanceId, NowMs() + 10000};
        }
        summon->SetFaction(35);
        summon->SetReactState(REACT_PASSIVE);
        summon->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        summon->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
        summon->SetLootRewardDisabled(true);
        summon->SetReputationRewardDisabled(true);
        summon->SetLootMode(0);
        summon->SetDisplayId(15294);
        summon->SetVisible(true);
        summon->AIM_Initialize(new PassiveAI(summon));
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _visuals.Despawn(summon);
        std::erase(_visualGuids, summon->GetGUID());
        std::lock_guard lock(VisualHelpersMutex);
        VisualHelpers.erase(summon->GetGUID().GetRawValue());
    }

    std::string Describe() const
    {
        std::ostringstream text;
        text << "Plan v" << _timeline.Plan().Version << ", encounter " << _context.EncounterId
            << ", phase " << _timeline.PhaseIndex() + 1 << '/' << _timeline.Plan().Phases.size()
            << ", arena radius " << _context.RoomRadius << ", ground hazards " << _groundHazards.size()
            << "\n" << _pursuit.Describe(me);
        for (size_t index = 0; index < _timeline.Plan().Phases.size(); ++index)
        {
            auto const& phase = _timeline.Plan().Phases[index];
            text << "\nPhase " << index + 1 << " at " << unsigned(phase.EnterBelowPercent) << "%:";
            for (auto mechanic : phase.Mechanics)
                text << ' ' << GetMechanic(mechanic).Name << '(' << GetMechanic(mechanic).RootSpell << ')';
        }
        return text.str();
    }

    uint64 Generation() const { return _generation; }
    bool AcceptsCast(uint64 generation) const
    {
        return generation == _generation && _timeline.IsActive() && me->IsAlive() && me->IsInWorld()
            && PublicEncounter::IsCustomEncounterMode(_mapId, _instanceId);
    }

    void SpellHitTarget(Unit* target, SpellInfo const* info) override
    {
        if (target && info && std::any_of(EncounterMechanics().begin(), EncounterMechanics().end(),
            [info](auto const& definition) { return definition.Ported && definition.RootSpell == info->Id; }))
            _auraTargets.insert(target->GetGUID());
    }

private:
    bool FixedTelegraph() const
    {
        return _pending && (GetMechanic(_pending->Id).Pattern == MechanicPattern::Cone
            || GetMechanic(_pending->Id).Pattern == MechanicPattern::SelfArea);
    }

    static EncounterPlan BuildPlan(EncounterContext& context, EncounterSettings const& settings)
    {
        if (context.AvailableMechanics.empty())
            context.AvailableMechanics = AvailableEncounterMechanics();

        if (context.AvailableMechanics.empty())
        {
            EncounterPlan failed;
            failed.Failure = "No encounter root passed runtime SpellInfo validation.";
            return failed;
        }
        return GenerateEncounterPlan(context, settings);
    }

    void AnnouncePhase(bool transition)
    {
        auto const& phase = _timeline.Plan().Phases[_timeline.PhaseIndex()];
        char const* nature = phase.SchoolMask == 4 ? "flame" : phase.SchoolMask == 16 ? "frost"
            : phase.SchoolMask == 32 ? "shadow" : "brute force";
        std::string text = transition ? "The guardian changes its tactics, gathering " : "The guardian gathers ";
        text += nature;
        text += ". Watch its attacks!";
        me->TextEmote(text.c_str(), nullptr, true);
    }

    float SpellRadius(MechanicDefinition const& definition, Position const& destination) const
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(definition.RootSpell);
        float native = info ? info->GetEffect(EFFECT_0).CalcRadius(me) : 0;
        if (native <= 0)
            native = 6.0f;

        // A telegraphed area must leave meaningful escape room even in a small arena.
        float cap = definition.Pattern == MechanicPattern::Cone ? _context.RoomRadius * .65f : _context.RoomRadius * .35f;
        float radius = std::clamp(std::min(native, cap), 2.0f,
            definition.Pattern == MechanicPattern::Cone ? 20.0f : 10.0f);
        if (definition.Pattern == MechanicPattern::Cone || definition.Pattern == MechanicPattern::SelfArea
            || definition.Pattern == MechanicPattern::Ground)
            return FitMechanicRadius(radius, GeneratedMechanicClearance(me, destination, 30));

        return radius;
    }

    void Prepare(Mechanic mechanic, uint64 now)
    {
        auto const& definition = GetMechanic(mechanic);
        Unit* target = definition.Pattern == MechanicPattern::Ground || definition.Pattern == MechanicPattern::RandomTarget
            ? SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true) : me->GetVictim();
        if (!target || !target->IsAlive() || !me->IsWithinLOSInMap(target))
            return;

        PendingMechanic pending;
        pending.Id = mechanic;
        pending.Target = target->GetGUID();
        pending.Destination.Relocate(*target);
        pending.CastAt = now + definition.TelegraphMs;
        if (definition.Pattern == MechanicPattern::SelfArea || definition.Pattern == MechanicPattern::Cone)
        {
            pending.Destination.Relocate(*me);
            pending.Destination.SetOrientation(me->GetAngle(target));
        }
        pending.Radius = SpellRadius(definition, pending.Destination);
        if (pending.Radius <= 0)
            return; // A corridor without genuine escape space must not become an unavoidable area attack.

        if (definition.Pattern == MechanicPattern::SelfArea || definition.Pattern == MechanicPattern::Cone)
        {
            _pursuit.Stop(me);
            me->SetFacingTo(pending.Destination.GetOrientation());
        }
        if (definition.TelegraphMs)
        {
            std::string warning = definition.Name;
            warning += definition.Pattern == MechanicPattern::Cone ? " — move out of the guardian's front!"
                : definition.Pattern == MechanicPattern::Ground ? " — move away from the marked ground!"
                : definition.Flags & MechanicControl ? " — keep your distance!" : " — brace yourselves!";
            me->TextEmote(warning.c_str(), nullptr, true);
            if (definition.Pattern == MechanicPattern::Ground)
                if (Creature* marker = me->SummonCreature(16129, pending.Destination, TEMPSUMMON_TIMED_DESPAWN,
                    definition.TelegraphMs + 500))
                    marker->SetObjectScale(std::clamp(pending.Radius / 3.0f, .5f, 4.0f));
        }
        if (definition.Flags & MechanicMovement)
        {
            PublicEncounter::Hazard hazard;
            hazard.Id = (_casterGuid << 16) ^ ++_hazardSequence;
            if (!hazard.Id)
                hazard.Id = ++_hazardSequence;

            hazard.CasterGuid = _casterGuid;
            hazard.RunId = _context.RunId;
            hazard.MapId = _mapId;
            hazard.InstanceId = _instanceId;
            hazard.EncounterId = _context.EncounterId;
            hazard.SpellId = definition.RootSpell;
            hazard.X = pending.Destination.GetPositionX();
            hazard.Y = pending.Destination.GetPositionY();
            hazard.Z = pending.Destination.GetPositionZ();
            hazard.Orientation = pending.Destination.GetOrientation();
            hazard.Radius = pending.Radius;
            auto cone = sSpellMgr->GetSpellCone(definition.RootSpell);
            auto info = sSpellMgr->GetSpellInfo(definition.RootSpell);
            uint32 targetType = info ? info->GetEffect(EFFECT_0).TargetA.GetTarget() : 0;
            float degrees = targetType == TARGET_UNIT_CONE_ENEMY_104 ? 104.0f
                : targetType == TARGET_UNIT_CONE_ENEMY_24 ? 24.0f
                : targetType == TARGET_UNIT_CONE_ENEMY_54 ? 54.0f : 60.0f;
            hazard.HalfAngle = (cone ? std::abs(cone->cone_degrees) : degrees) * float(M_PI) / 360.0f;
            hazard.ActivatesAtMs = pending.CastAt;
            hazard.ExpiresAtMs = pending.CastAt + std::max<uint32>(1000, definition.LifetimeMs);
            hazard.Geometry = definition.Pattern == MechanicPattern::Cone ? PublicEncounter::Shape::Cone : PublicEncounter::Shape::Circle;
            pending.HazardId = hazard.Id;
            pending.PublishedHazards.push_back(hazard);
            PublicEncounter::Publish(hazard);
            if (hazard.Geometry == PublicEncounter::Shape::Cone)
            {
                // Native cone selection also includes units inside the caster's collision
                // boundary, regardless of facing. Publish that same public danger area.
                auto contact = hazard;
                contact.Id ^= 0x8000000000000000ULL;
                contact.Geometry = PublicEncounter::Shape::Circle;
                contact.Radius = me->GetFloatValue(UNIT_FIELD_BOUNDINGRADIUS);
                pending.PublishedHazards.push_back(contact);
                PublicEncounter::Publish(contact);
            }
        }
        if (!definition.TelegraphMs)
            Execute(pending);
        else
            _pending = pending;
    }

    void ForgetHazards(PendingMechanic const& pending)
    {
        for (auto const& hazard : pending.PublishedHazards)
            PublicEncounter::Remove(_mapId, _instanceId, hazard.Id);
    }

    void Execute(PendingMechanic const& pending)
    {
        auto const& definition = GetMechanic(pending.Id);
        Unit* target = ObjectAccessor::GetUnit(*me, pending.Target);
        if (!target || !target->IsAlive() || target->GetMapId() != _mapId || target->GetInstanceId() != _instanceId
            || !me->IsWithinDistInMap(target, 65.0f) || !me->IsWithinLOSInMap(target))
        {
            ForgetHazards(pending);
            return;
        }
        SpellInfo const* info = sSpellMgr->GetSpellInfo(definition.RootSpell);
        if (!info)
        {
            ForgetHazards(pending);
            return;
        }
        if ((definition.Pattern == MechanicPattern::Cone || definition.Pattern == MechanicPattern::SelfArea
            || definition.Pattern == MechanicPattern::Ground)
            && FitMechanicRadius(pending.Radius,
                GeneratedMechanicClearance(me, pending.Destination, 30)) + .001f < pending.Radius)
        {
            // A door may have closed during the warning. Cancel rather than change its fixed advertised shape.
            ForgetHazards(pending);
            return;
        }
        if (definition.Pattern == MechanicPattern::Cone || definition.Pattern == MechanicPattern::SelfArea)
        {
            // Taunts may change the victim during a warning. A knockback may move the
            // caster. Never silently rotate or move an already-announced attack area.
            if (me->GetExactDist2d(&pending.Destination) > .5f)
            {
                ForgetHazards(pending);
                return;
            }
            me->SetFacingTo(pending.Destination.GetOrientation());
        }

        uint64 now = NowMs();
        uint64 flightMs = info->Speed > 0 ? uint64(1000 * me->GetExactDist(&pending.Destination) / info->Speed) : 0;
        for (auto hazard : pending.PublishedHazards)
        {
            hazard.ActivatesAtMs = now + flightMs;
            hazard.ExpiresAtMs = hazard.ActivatesAtMs + std::max<uint32>(1000, definition.LifetimeMs);
            PublicEncounter::Publish(hazard);
        }

        CustomSpellValues values;
        // Apply only to literal school-damage/periodic-damage effects. Weapon percentage,
        // control percentages and buff amounts keep their researched native semantics.
        // The raw weapon range is divided by the borrowed template's modifiers;
        // UpdateDamagePhysical writes the normalized generated budget here.
        int32 damage = ClampMechanicDamage(me->GetFloatValue(UNIT_FIELD_MINDAMAGE), definition.DamageMultiplier);
        if (definition.Scaling == MechanicScaling::Periodic && definition.Pattern == MechanicPattern::Ground)
        {
            // EffectPersistentAA does not consume per-cast radius/duration overrides.
            // Build the native visual/aura explicitly so damage, public warning geometry
            // and lifetime use the same immutable encounter snapshot.
            auto area = new DynamicObject();
            if (!area->CreateDynamicObject(me->GetMap()->GenerateLowGuid<HighGuid::DynamicObject>(), me,
                definition.RootSpell, pending.Destination, pending.Radius, DYNAMIC_OBJECT_AREA_SPELL))
            {
                delete area;
                ForgetHazards(pending);
                return;
            }
            int32 points[MAX_SPELL_EFFECTS] = {};
            uint8 mask = 0;
            for (auto const& effect : info->GetEffects())
                if (effect.Effect == SPELL_EFFECT_PERSISTENT_AREA_AURA && effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE)
                {
                    points[effect.EffectIndex] = damage;
                    mask |= 1u << effect.EffectIndex;
                }
            Aura* aura = Aura::TryCreate(info, mask, area, me, points);
            if (!aura)
            {
                area->Remove();
                ForgetHazards(pending);
                return;
            }
            aura->SetMaxDuration(definition.LifetimeMs);
            aura->SetDuration(definition.LifetimeMs);
            aura->_RegisterForTargets();
            for (uint8 index = 0; index < MAX_SPELL_EFFECTS; ++index)
                if (mask & (1u << index))
                    aura->_ApplyEffectForTargets(index);

            _groundHazards.emplace_back(pending.HazardId, NowMs() + definition.LifetimeMs);
            return;
        }
        for (auto const& effect : info->GetEffects())
            if ((definition.Scaling == MechanicScaling::Direct && effect.Effect == SPELL_EFFECT_SCHOOL_DAMAGE)
                || (definition.Scaling == MechanicScaling::Periodic && effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE))
                values.AddSpellMod(SpellValueMod(SPELLVALUE_BASE_POINT0 + effect.EffectIndex), damage);

        if (definition.LifetimeMs)
            values.AddSpellMod(SPELLVALUE_AURA_DURATION, definition.LifetimeMs);

        float nativeRadius = info->GetEffect(EFFECT_0).CalcRadius(me);
        if (nativeRadius > 0 && (definition.Pattern == MechanicPattern::Ground
            || definition.Pattern == MechanicPattern::Cone || definition.Pattern == MechanicPattern::SelfArea))
            values.AddSpellMod(SPELLVALUE_RADIUS_MOD, int32(10000 * pending.Radius / nativeRadius));

        SpellCastTargets targets;
        targets.SetUnitTarget(definition.Pattern == MechanicPattern::SelfArea || definition.Pattern == MechanicPattern::SelfBuff ? me : target);
        if (definition.Pattern == MechanicPattern::Ground)
        {
            targets.SetDst(pending.Destination);
            _fixedDestination = std::make_pair(definition.RootSpell, pending.Destination);
        }
        // Telegraphs are the wind-up for area attacks. Direct casts retain their native
        // cast bar and remain interruptible, without relying on player mana budgets.
        // Combat is established by the encounter AI. A suppressed old missile must not
        // re-enter combat through Spell::AtTargetAttacked after a reset.
        TriggerCastFlags flags = TriggerCastFlags((definition.TelegraphMs ? TRIGGERED_FULL_MASK
            : TRIGGERED_IGNORE_POWER_AND_REAGENT_COST) | TRIGGERED_DONT_ENTER_COMBAT);
        SpellCastResult result = me->CastSpell(targets, info, &values, flags);
        if (result != SPELL_CAST_OK)
        {
            ForgetHazards(pending);
        }
        else if (definition.Flags & MechanicGround)
            _groundHazards.emplace_back(pending.HazardId, NowMs() + definition.LifetimeMs);
    }

    bool CleanupPhase()
    {
        Creature* actor = me;
        Map* map = actor->GetMap();
        ObjectGuid actorGuid = actor->GetGUID();
        CreatureAI* expected = this;
        auto present = [&] { return map->GetCreature(actorGuid) == actor && actor->AI() == expected; };
        _generation = ++CastGeneration;
        _pending.reset();
        _fixedDestination.reset();
        _groundHazards.clear();
        std::vector<ObjectGuid> targets(_auraTargets.begin(), _auraTargets.end());
        _auraTargets.clear();
        for (auto const& reference : map->GetPlayers())
            if (Player* player = reference.GetSource())
            {
                targets.push_back(player->GetGUID());
                if (Unit* pet = player->GetGuardianPet())
                    targets.push_back(pet->GetGUID());
            }
        {
            std::lock_guard lock(VisualHelpersMutex);
            for (auto guid : _visualGuids)
                VisualHelpers.erase(guid.GetRawValue());
        }
        _visualGuids.clear();
        PublicEncounter::RemoveCaster(_mapId, _instanceId, _casterGuid);
        _visuals.DespawnAll();
        if (!present())
            return false;

        actor->InterruptNonMeleeSpells(true);
        if (!present())
            return false;

        actor->RemoveAllDynObjects();
        if (!present())
            return false;

        for (auto const& definition : EncounterMechanics())
        {
            if (!definition.Ported)
                continue;

            actor->RemoveAurasDueToSpell(definition.RootSpell, actorGuid);
            if (!present())
                return false;

            for (auto guid : targets)
            {
                if (Unit* target = ObjectAccessor::GetUnit(*actor, guid))
                    target->RemoveAurasDueToSpell(definition.RootSpell, actorGuid);

                if (!present())
                    return false;
            }
        }
        actor->SetCombatMovement(false);
        return true;
    }

    bool Cleanup() { return CleanupPhase(); }

    EncounterContext _context;
    EncounterSettings _settings;
    EncounterTimeline _timeline;
    uint32 _mapId;
    uint32 _instanceId;
    uint64 _casterGuid;
    SummonList _visuals;
    GeneratedPursuit _pursuit;
    std::vector<ObjectGuid> _visualGuids;
    uint64 _hazardSequence = 0;
    uint64 _generation = ++CastGeneration;
    std::optional<PendingMechanic> _pending;
    std::optional<std::pair<uint32, Position>> _fixedDestination;
    std::vector<std::pair<uint64, uint64>> _groundHazards;
    std::unordered_set<ObjectGuid> _auraTargets;
};

// TARGET_DEST_TARGET_ENEMY normally follows the unit at spell selection time. The
// scoped adapter fixes only our own already-announced destination, leaving native
// Telestra/Deathwhisper and every other caster unchanged.
class spell_dm_fixed_destination : public SpellScript
{
    PrepareSpellScript(spell_dm_fixed_destination);
    void SetDestination(SpellDestination& destination)
    {
        Creature* creature = GetCaster()->ToCreature();
        if (!creature || !IsExpeditionInstance(creature->GetInstanceId()))
            return;

        if (auto ai = dynamic_cast<PhasedEncounterAI*>(creature->AI()))
            ai->FixedDestination(GetSpellInfo()->Id, destination);
    }
    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_dm_fixed_destination::SetDestination,
            EFFECT_0, TARGET_DEST_TARGET_ENEMY);
    }
};

class spell_dm_cast_lifecycle : public SpellScript
{
    PrepareSpellScript(spell_dm_cast_lifecycle);
    bool Load() override
    {
        Creature* creature = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (creature)
            if (auto ai = dynamic_cast<PhasedEncounterAI*>(creature->AI()))
                _generation = ai->Generation();

        return true;
    }
    void CheckGeneration(SpellMissInfo)
    {
        if (!_generation)
            return;

        Creature* creature = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        auto ai = creature ? dynamic_cast<PhasedEncounterAI*>(creature->AI()) : nullptr;
        if (ai && ai->AcceptsCast(_generation))
            return;

        PreventHitDamage();
        PreventHitHeal();
        PreventHitAura();
        for (uint8 index = 0; index < MAX_SPELL_EFFECTS; ++index)
            PreventHitEffect(SpellEffIndex(index));
    }
    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_dm_cast_lifecycle::CheckGeneration);
        OnHit += SpellHitFn(spell_dm_cast_lifecycle::CheckAfterAuraCreation);
    }
    void CheckAfterAuraCreation() { CheckGeneration(SPELL_MISS_NONE); }
    uint64 _generation = 0;
};
}

std::vector<Expedition::Mechanic> AvailableEncounterMechanics()
{
    std::vector<Expedition::Mechanic> available;
    for (auto const& definition : Expedition::EncounterMechanics())
        if (ValidRuntimeRoot(definition))
            available.push_back(definition.Id);

    return available;
}

CreatureAI* CreatePhasedEncounterAI(Creature* creature, Expedition::EncounterContext const& context,
    Expedition::EncounterSettings const& settings)
{
    return new PhasedEncounterAI(creature, context, settings);
}

void RegisterEncounterMechanicScripts()
{
    RegisterSpellScript(spell_dm_fixed_destination);
    RegisterSpellScript(spell_dm_cast_lifecycle);
}

bool IsEncounterVisualHelper(uint64_t guid, uint32_t mapId, uint32_t instanceId)
{
    std::lock_guard lock(VisualHelpersMutex);
    auto found = VisualHelpers.find(guid);
    return found != VisualHelpers.end() && found->second.Expires > NowMs()
        && found->second.MapId == mapId && found->second.InstanceId == instanceId;
}

std::string DescribePhasedEncounter(Creature* creature)
{
    if (creature)
        if (auto ai = dynamic_cast<PhasedEncounterAI*>(creature->AI()))
            return ai->Describe();

    return "No phased Dungeon Master encounter is attached to this creature.";
}
}
