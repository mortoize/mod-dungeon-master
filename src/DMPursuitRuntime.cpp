/* mod-dungeon-master — Validated generated-actor movement, AGPL v3 */
#include "DMPursuitRuntime.h"

#include "CombatManager.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "DMExpeditionRuntime.h"
#include "DungeonMasterMgr.h"
#include "Map.h"
#include "MapCollisionData.h"
#include "MapMgr.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Pet.h"
#include "Player.h"
#include "Timer.h"
#include "ThreatManager.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <mutex>
#include <sstream>
#include <unordered_map>

namespace DungeonMaster
{
namespace
{
using namespace Expedition;

struct PursuitState
{
    ObjectGuid Guid;
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    uint64 RunId = 0;
    PursuitSettings Settings;
    VisualScaleLimit HomeVisual;
    Position Home;
    PursuitFailureWindow Failure;
    uint64 NextScan = 0;
    uint64 NextPath = 0;
    bool Alive = true;
    bool Returning = false;
    uint64 Generation = 0;
    PursuitAction Action = PursuitAction::Idle;
    std::string Reason = "idle";
    std::string LastFailure;
    std::string LastReset;
};

struct DiagnosticRegistry
{
    std::mutex Mutex;
    std::unordered_map<uint32, std::unordered_map<ObjectGuid, std::string>> Instances;
};

DiagnosticRegistry& Diagnostics()
{
    // Map/AI teardown can run during singleton destruction. Entries still have
    // bounded actor lifetimes; only the empty registry shell survives process shutdown.
    static auto* registry = new DiagnosticRegistry;
    return *registry;
}

uint64 Now() { return uint64(GetTimeMS().count()); }

char const* ActionName(PursuitAction action)
{
    switch (action)
    {
        case PursuitAction::Idle: return "idle";
        case PursuitAction::Paused: return "paused";
        case PursuitAction::Moving: return "moving";
        case PursuitAction::Melee: return "melee";
        case PursuitAction::Blocked: return "blocked";
        case PursuitAction::ResetNoPath: return "reset-no-path";
        case PursuitAction::LostRun: return "lost-run";
    }
    return "unknown";
}

char const* ResetName(uint32 reason)
{
    switch (reason)
    {
        case CreatureAI::EVADE_REASON_NO_HOSTILES: return "no hostiles";
        case CreatureAI::EVADE_REASON_BOUNDARY: return "explicit encounter boundary";
        case CreatureAI::EVADE_REASON_SEQUENCE_BREAK: return "encounter sequence";
        case CreatureAI::EVADE_REASON_NO_PATH: return "persistent no-path";
        default: return "run/policy/other";
    }
}

Session* OwnedSession(Creature* creature, uint64 expectedRun = 0)
{
    if (!creature || !creature->IsInWorld() || !IsExpeditionInstance(creature->GetInstanceId()))
        return nullptr;

    Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId());
    ActorIdentity identity;
    if (!session || !session->IsActive() || session->EndAfterRewards || session->EndAfterLoot
        || (expectedRun && session->RunId != expectedRun)
        || !SameInstance(session->MapId, session->InstanceId, creature->GetMapId(), creature->GetInstanceId())
        || !sDungeonMasterMgr->GetOwnedIdentity(creature->GetGUID(), creature->GetInstanceId(), identity)
        || !Owns(identity, session->RunId, creature->GetMapId(), creature->GetInstanceId())
        || identity.Role == ActorRole::Environment)
        return nullptr;

    return session;
}

Creature* Resolve(PursuitState const& state)
{
    Map* map = sMapMgr->FindMap(state.MapId, state.InstanceId);
    Creature* creature = map ? map->GetCreature(state.Guid) : nullptr;
    return creature && creature->IsAlive() && OwnedSession(creature, state.RunId) ? creature : nullptr;
}

void Record(PursuitState& state, Creature* creature, PursuitAction action, std::string reason)
{
    state.Action = action;
    state.Reason = std::move(reason);
    if (action == PursuitAction::Blocked || action == PursuitAction::ResetNoPath || action == PursuitAction::LostRun)
        state.LastFailure = state.Reason;

    std::ostringstream text;
    text << "pursuit action=" << ActionName(action) << " reason=" << state.Reason
         << " acquire=" << state.Settings.AcquisitionRadius << " scale=" << creature->GetObjectScale()
         << " no-path=" << state.Failure.Blocked() << " no-path-paused=" << state.Failure.Paused()
         << " returning=" << state.Returning << " last-reset=" << state.LastReset
         << " last-failure=" << state.LastFailure;
    auto& diagnostics = Diagnostics();
    std::lock_guard lock(diagnostics.Mutex);
    diagnostics.Instances[state.InstanceId][state.Guid] = text.str();
}

void Halt(Creature* creature)
{
    creature->SetCannotReachTarget(); // The module owns the grace timer, never native teleport-to-target fallback.
    creature->GetMotionMaster()->Clear(false);
    creature->GetMotionMaster()->MoveIdle();
    if (!creature->movespline->Finalized())
        creature->StopMoving();
}

float Ray(Creature* creature, G3D::Vector3 const& point, float dx, float dy, float dz, float altitude)
{
    auto const& collision = creature->GetMap()->GetMapCollisionData();
    float z = point.z + altitude;
    float x2 = point.x + dx, y2 = point.y + dy, z2 = z + dz;
    collision.GetStaticTree().GetObjectHitPos(point.x, point.y, z, x2, y2, z2, x2, y2, z2, -.01f);
    collision.GetDynamicTree().GetObjectHitPos(creature->GetPhaseMask(), point.x, point.y, z,
        x2, y2, z2, x2, y2, z2, -.01f);
    return G3D::Vector3(x2 - point.x, y2 - point.y, z2 - z).length();
}

PursuitClearance Measure(Creature* creature, G3D::Vector3 const& point, float bodyHeight, float bodyHalfWidth)
{
    PursuitClearance measured;
    auto floor = ProbeNearbyFloor(point.z, 2, [&](float origin)
    {
        return creature->GetMap()->GetHeight(point.x, point.y, origin);
    });
    measured.ValidFloor = bool(floor) && *floor > INVALID_HEIGHT;
    if (!measured.ValidFloor)
        return measured;

    measured.FloorError = *floor - point.z;
    // Measure the actual linear spline position, rather than silently relocating it to a different floor.
    measured.Height = Ray(creature, point, 0, 0, std::max(30.0f, bodyHeight + 1), .05f) + .05f;
    measured.HalfWidth = std::max(2.0f, bodyHalfWidth + 1);
    for (float altitude : {std::min(.5f, bodyHeight * .35f), bodyHeight * .5f, bodyHeight * .95f})
        for (uint32 direction = 0; direction < 16; ++direction)
        {
            float angle = float(direction) * float(M_PI) / 8;
            float radius = std::max(2.0f, bodyHalfWidth + 1);
            measured.HalfWidth = std::min(measured.HalfWidth,
                Ray(creature, point, std::cos(angle) * radius, std::sin(angle) * radius, 0, altitude));
        }
    return measured;
}

// Linear interpolation is also the mode passed to MoveSplineInit. No unchecked
// Chase/Escort generator is allowed to replace these measured control points.
Movement::PointsArray FirstSegment(Movement::PointsArray const& path, float maximum)
{
    Movement::PointsArray result;
    if (path.empty())
        return result;

    result.push_back(path.front());
    for (size_t i = 1; i < path.size(); ++i)
    {
        auto delta = path[i] - result.back();
        float distance = delta.length();
        if (distance < .001f)
            continue;

        if (distance >= maximum)
        {
            result.push_back(result.back() + delta * (maximum / distance));
            break;
        }
        result.push_back(path[i]);
        maximum -= distance;
    }
    return result;
}

std::vector<PursuitClearance> MeasureSegment(Creature* creature, Movement::PointsArray const& segment,
    PursuitBody const& body, PursuitSettings const& settings)
{
    std::vector<PursuitClearance> samples;
    if (segment.empty())
        return samples;

    samples.push_back(Measure(creature, segment.front(), body.Height, body.HalfWidth));
    for (size_t i = 1; i < segment.size(); ++i)
    {
        auto delta = segment[i] - segment[i - 1];
        // Adjacent padded samples overlap even with a very small actor body.
        float spacing = std::min(settings.SampleSpacing, settings.ClearanceMargin * 2);
        uint32 count = std::max(1u, uint32(std::ceil(delta.length() / spacing)));
        for (uint32 sample = 1; sample <= count; ++sample)
            samples.push_back(Measure(creature, segment[i - 1] + delta * (float(sample) / count),
                body.Height, body.HalfWidth));
    }
    return samples;
}

bool ClearSweep(Creature* creature, Movement::PointsArray const& segment, PursuitBody const& body, float factor)
{
    for (size_t i = 1; i < segment.size(); ++i)
    {
        auto delta = segment[i] - segment[i - 1];
        float length = delta.length();
        float horizontal = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        G3D::Vector3 lateral = horizontal > .001f
            ? G3D::Vector3(-delta.y / horizontal, delta.x / horizontal, 0) : G3D::Vector3(1, 0, 0);
        for (float side : {-1.0f, 0.0f, 1.0f})
            for (float altitude : {std::min(.5f, body.Height * factor * .35f),
                body.Height * factor * .5f, body.Height * factor * .95f})
            {
                auto start = segment[i - 1] + lateral * (side * body.HalfWidth * factor);
                if (Ray(creature, start, delta.x, delta.y, delta.z, altitude) + .001f < length)
                    return false;
            }
    }
    return true;
}

bool LaunchSegment(Creature* creature, Position const& target, PursuitState& state, bool launch = true)
{
    if (!creature->GetMap()->GetMapCollisionData().GetStaticTreeSharedPtr())
    {
        state.Reason = "missing static collision tree";
        return false;
    }
    // StopMoving synchronizes server position from the previous spline. Do this
    // BEFORE planning: Launch otherwise replaces our measured first point with a
    // newer, unchecked ComputePosition from that old spline.
    if (launch)
        Halt(creature);

    PathGenerator path(creature);
    path.SetSlopeCheck(true);
    // Corners avoid the smooth-point cap on long connected routes. INCOMPLETE
    // corridors can make bounded safe progress, but shortcuts/forced endpoints cannot.
    path.SetUseStraightPath(true);
    if (!path.CalculatePath(target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), false)
        || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH
            | PATHFIND_SHORT | PATHFIND_FARFROMPOLY)) || path.GetPath().size() < 2)
    {
        state.Reason = "navmesh path rejected type=" + std::to_string(path.GetPathType());
        return false;
    }
    auto segment = FirstSegment(path.GetPath(), state.Settings.SegmentLength);
    if (segment.size() < 2 || (segment.back() - segment.front()).length() < .05f)
    {
        state.Reason = "navmesh made no progress";
        return false;
    }
    PursuitBody body;
    if (!GetGeneratedPursuitBody(creature, body))
    {
        state.Reason = "missing owned body metadata";
        return false;
    }
    auto samples = MeasureSegment(creature, segment, body, state.Settings);
    auto fit = FitTravelBody(body.Height, body.HalfWidth, body.Scale, samples, state.Settings);
    if (!fit.Fits())
    {
        state.Reason = fit.Reason;
        return false;
    }
    if (!ClearSweep(creature, segment, body, fit.Scale / body.Scale))
    {
        state.Reason = "static or dynamic obstacle intersects actual spline body sweep";
        return false;
    }
    if (!launch)
        return true;

    if (!LimitGeneratedTravelScale(creature, fit.Scale))
    {
        state.Reason = "owned visual changed during route planning";
        return false;
    }
    Movement::MoveSplineInit movement(creature);
    movement.MovebyPath(segment);
    movement.SetWalk(false);
    movement.SetVelocity(creature->GetSpeed(MOVE_RUN));
    if (movement.Launch() <= 0)
    {
        state.Reason = "validated spline launch rejected";
        return false;
    }
    state.Reason = fit.Reason;
    return true;
}

void RestoreAtHome(Creature* creature, PursuitState& state)
{
    if (!state.HomeVisual.DisplayId || creature->GetDisplayId() != state.HomeVisual.DisplayId
        || creature->GetExactDist(state.Home) > .5f)
        return;

    PursuitBody body;
    if (!GetGeneratedPursuitBody(creature, body))
        return;

    float factor = state.HomeVisual.MaximumScale / body.Scale;
    auto measured = Measure(creature, {creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ()},
        body.Height * factor, body.HalfWidth * factor);
    auto fit = FitTravelBody(body.Height * factor, body.HalfWidth * factor, state.HomeVisual.MaximumScale,
        {measured}, state.Settings);
    if (!fit.Fits() || fit.Scale + .0001f < state.HomeVisual.MaximumScale)
        return;

    sDungeonMasterMgr->SetOwnedVisual(state.Guid, state.InstanceId, state.HomeVisual);
    creature->SetObjectScale(state.HomeVisual.MaximumScale);
    ReapplyOwnedVisual(creature);
}

void HomeStep(std::shared_ptr<PursuitState> const& state, uint64 generation)
{
    if (!state->Alive || !state->Returning || state->Generation != generation)
        return;

    Creature* creature = Resolve(*state);
    if (!creature)
        return;

    if (creature->IsMovementPreventedByCasting() || creature->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED
        | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_IN_FLIGHT | UNIT_STATE_CHARGING | UNIT_STATE_JUMPING))
    {
        state->Failure.Pause(Now());
        Record(*state, creature, PursuitAction::Paused, "home: controlled movement or casting");
        creature->GetMap()->Events.AddEventAtOffset([state, generation] { HomeStep(state, generation); },
            std::chrono::milliseconds(state->Settings.RepathIntervalMs));
        return;
    }
    if (creature->GetExactDist(state->Home) <= .35f)
    {
        Halt(creature);
        state->Returning = false;
        creature->GetCombatManager().StopEvade();
        creature->ClearUnitState(UNIT_STATE_EVADE);
        creature->SetFacingTo(state->Home.GetOrientation());
        RestoreAtHome(creature, *state);
        Record(*state, creature, PursuitAction::Idle, "returned to verified home");
        creature->AI()->JustReachedHome(); // AI callbacks can destroy the actor: no access afterwards.
        return;
    }
    bool moved = LaunchSegment(creature, state->Home, *state);
    state->Failure.Observe(moved, Now());
    if (!moved)
    {
        Halt(creature);
        Record(*state, creature, PursuitAction::Blocked, "home: " + state->Reason);
        if (state->Failure.Expired(Now(), state->Settings.NoPathGraceMs))
        {
            state->Returning = false;
            if (!sDungeonMasterMgr->RecoverActorHome(creature))
                if (Creature* remaining = Resolve(*state))
                {
                    // Transient owned adds have no planned anchor to reactivate.
                    sDungeonMasterMgr->ForgetOwnedCreature(state->Guid, state->InstanceId);
                    remaining->DespawnOrUnsummon(1ms);
                }
            return;
        }
    }
    else
        Record(*state, creature, PursuitAction::Moving, "home: " + state->Reason);

    creature->GetMap()->Events.AddEventAtOffset([state, generation] { HomeStep(state, generation); },
        std::chrono::milliseconds(state->Settings.RepathIntervalMs));
}
}

struct GeneratedPursuit::State : PursuitState { };

float GeneratedMechanicClearance(Creature* creature, Position const& destination, float maximum)
{
    if (!creature || !OwnedSession(creature) || !std::isfinite(maximum) || maximum <= 0
        || !creature->GetMap()->GetMapCollisionData().GetStaticTreeSharedPtr())
        return 0;

    G3D::Vector3 point(destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ());
    float rayLength = std::min(maximum, 30.0f);
    float radius = rayLength;
    for (float altitude : {.5f, 1.5f})
        for (uint32 direction = 0; direction < 16; ++direction)
        {
            float angle = float(direction) * float(M_PI) / 8;
            radius = std::min(radius, Ray(creature, point, std::cos(angle) * rayLength,
                std::sin(angle) * rayLength, 0, altitude));
        }
    // A visible floor gap or ledge is not usable counterplay space. Require both rings.
    for (; radius >= 2; radius *= .5f)
    {
        bool safe = true;
        for (float ring : {.5f, 1.0f})
            for (uint32 direction = 0; direction < 16; ++direction)
            {
                float angle = float(direction) * float(M_PI) / 8;
                float x = point.x + std::cos(angle) * radius * ring;
                float y = point.y + std::sin(angle) * radius * ring;
                auto floor = ProbeNearbyFloor(point.z, 2, [&](float origin)
                {
                    return creature->GetMap()->GetHeight(x, y, origin);
                });
                safe = safe && bool(floor) && *floor > INVALID_HEIGHT;
            }
        if (safe)
            return std::max(0.0f, radius - .2f);
    }
    return 0;
}

GeneratedPursuit::GeneratedPursuit(Creature* creature) : _state(std::make_shared<State>())
{
    _state->Guid = creature->GetGUID();
    _state->MapId = creature->GetMapId();
    _state->InstanceId = creature->GetInstanceId();
    _state->Home = creature->GetHomePosition();
    if (Session* session = OwnedSession(creature))
    {
        _state->RunId = session->RunId;
        _state->Settings = session->Rules.Pursuit;
    }
    sDungeonMasterMgr->GetOwnedVisual(_state->Guid, _state->InstanceId, _state->HomeVisual);
}

GeneratedPursuit::~GeneratedPursuit()
{
    _state->Alive = false;
    auto& diagnostics = Diagnostics();
    std::lock_guard lock(diagnostics.Mutex);
    auto found = diagnostics.Instances.find(_state->InstanceId);
    if (found != diagnostics.Instances.end())
    {
        found->second.erase(_state->Guid);
        if (found->second.empty())
            diagnostics.Instances.erase(found);
    }
}

bool GeneratedPursuit::AllowsTarget(Creature* creature, Unit* target, bool acquisition) const
{
    Session* session = OwnedSession(creature, _state->RunId);
    if (!session || !target)
        return false;

    Player* owner = target->GetCharmerOrOwnerPlayerOrPlayerItself();
    PursuitTargetFacts facts;
    facts.OwnedActiveRun = true;
    facts.SameMapInstance = target->IsInWorld() && SameInstance(creature->GetMapId(), creature->GetInstanceId(),
        target->GetMapId(), target->GetInstanceId());
    facts.ParticipantOrControlled = owner && session->HasPlayer(owner->GetGUID())
        && SameInstance(creature->GetMapId(), creature->GetInstanceId(), owner->GetMapId(), owner->GetInstanceId());
    facts.Alive = target->IsAlive();
    facts.GameMaster = owner && owner->IsGameMaster();
    facts.SamePhase = creature->InSamePhase(target);
    facts.Distance = creature->GetExactDist(target);
    // Cheap gates precede detection/LOS; the native predicates preserve stealth,
    // feign death, immunity, attackability and accessibility without native aggro range.
    if (!facts.SameMapInstance || !facts.ParticipantOrControlled || !facts.Alive || facts.GameMaster
        || !facts.SamePhase || (acquisition && facts.Distance > _state->Settings.AcquisitionRadius))
        return false;

    facts.Attackable = creature->_IsTargetAcceptable(target) && creature->CanCreatureAttack(target, true);
    facts.Detectable = creature->CanSeeOrDetect(target);
    facts.LineOfSight = !acquisition || creature->IsWithinLOSInMap(target);
    return acquisition ? CanAcquirePursuitTarget(facts, _state->Settings) : CanRetainPursuitTarget(facts);
}

Unit* GeneratedPursuit::Acquire(Creature* creature)
{
    uint64 now = Now();
    if (now < _state->NextScan || creature->IsEngaged() || creature->IsInCombat() || creature->IsInEvadeMode())
        return nullptr;

    _state->NextScan = now + _state->Settings.ScanIntervalMs;
    Unit* nearest = nullptr;
    float distance = _state->Settings.AcquisitionRadius;
    for (auto const& entry : creature->GetMap()->GetPlayers())
    {
        Player* player = entry.GetSource();
        if (!player)
            continue;

        for (Unit* candidate : {static_cast<Unit*>(player), static_cast<Unit*>(player->GetPet())})
            if (AllowsTarget(creature, candidate, true) && creature->GetExactDist(candidate) <= distance)
            {
                distance = creature->GetExactDist(candidate);
                nearest = candidate;
            }
    }
    // Exactly one selected candidate pays for the navmesh/body probe; LOS callbacks
    // and fallback ticks both pass through this same throttled scan.
    return nearest && LaunchSegment(creature, nearest->GetPosition(), *_state, false) ? nearest : nullptr;
}

PursuitAction GeneratedPursuit::Update(Creature* creature, Unit* target, bool fixedTelegraph)
{
    if (!OwnedSession(creature, _state->RunId))
    {
        Halt(creature);
        Record(*_state, creature, PursuitAction::LostRun, "run inactive or ownership lost");
        return PursuitAction::LostRun;
    }
    if (!AllowsTarget(creature, target, false))
    {
        Halt(creature);
        Record(*_state, creature, PursuitAction::Blocked, "target no longer eligible");
        if (target)
            creature->GetThreatMgr().ClearThreat(target); // Caller must re-resolve actor after this hook boundary.
        return PursuitAction::Blocked;
    }
    creature->SetCannotReachTarget();
    if (creature->HasUnitState(UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_IN_FLIGHT
        | UNIT_STATE_CHARGING | UNIT_STATE_JUMPING))
    {
        // The core's controlled generator owns fear/confusion/knockback. Do not
        // clear it merely to resume our chase, or mistake its duration for no-path.
        _state->Failure.Pause(Now());
        Record(*_state, creature, PursuitAction::Paused, "native controlled movement");
        return PursuitAction::Paused;
    }
    if (PausePursuitForCast(fixedTelegraph, creature->IsMovementPreventedByCasting())
        || creature->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_DISTRACTED))
    {
        Halt(creature);
        _state->Failure.Pause(Now());
        Record(*_state, creature, PursuitAction::Paused, fixedTelegraph ? "fixed telegraph" : "cast or control");
        return PursuitAction::Paused;
    }
    if (creature->IsWithinMeleeRange(target) && creature->IsWithinLOSInMap(target))
    {
        Halt(creature);
        _state->Failure.Reset();
        Record(*_state, creature, PursuitAction::Melee, "valid melee range");
        return PursuitAction::Melee;
    }
    uint64 now = Now();
    if (now < _state->NextPath)
        return _state->Action;

    _state->NextPath = now + _state->Settings.RepathIntervalMs;
    bool moved = LaunchSegment(creature, target->GetPosition(), *_state);
    _state->Failure.Observe(moved, now);
    if (moved)
        Record(*_state, creature, PursuitAction::Moving, _state->Reason);
    else
    {
        Halt(creature);
        auto action = _state->Failure.Expired(now, _state->Settings.NoPathGraceMs)
            ? PursuitAction::ResetNoPath : PursuitAction::Blocked;
        if (action == PursuitAction::ResetNoPath)
            for (auto reference : creature->GetThreatMgr().GetUnsortedThreatList())
            {
                Unit* alternative = reference->GetVictim();
                if (alternative != target && AllowsTarget(creature, alternative, false)
                    && LaunchSegment(creature, alternative->GetPosition(), *_state, false))
                {
                    _state->Failure.Reset();
                    Record(*_state, creature, PursuitAction::Blocked,
                        "unreachable threat removed; valid alternative route");
                    creature->GetThreatMgr().ClearThreat(target);
                    return PursuitAction::Blocked; // No actor/controller access after ClearThreat.
                }
            }
        Record(*_state, creature, action, _state->Reason);
    }
    return _state->Action;
}

void GeneratedPursuit::Reset(Creature* creature)
{
    ++_state->Generation;
    _state->Returning = false;
    _state->Failure.Reset();
    _state->NextPath = _state->NextScan = 0;
    // Disable native circle/backwards generators; our exact validated spline is
    // independent of this flag and remains the only source of combat pursuit.
    creature->SetCombatMovement(false);
    Halt(creature);
    Record(*_state, creature, PursuitAction::Idle, "reset; travel cap retained until home");
}

void GeneratedPursuit::Stop(Creature* creature)
{
    Halt(creature);
}

void GeneratedPursuit::ReturnHome(Creature* creature, uint32 evadeReason)
{
    _state->LastReset = ResetName(evadeReason);
    Reset(creature);
    _state->Returning = true;
    creature->GetCombatManager().SetEvadeState(EVADE_STATE_HOME);
    HomeStep(_state, _state->Generation);
}

void GeneratedPursuit::ReachedHome(Creature* creature)
{
    ++_state->Generation;
    _state->Returning = false;
    RestoreAtHome(creature, *_state);
}

std::string GeneratedPursuit::Describe(Creature* creature) const
{
    return DescribeGeneratedPursuit(creature);
}

std::string DescribeGeneratedPursuit(Creature* creature)
{
    if (!creature)
        return "pursuit unavailable";

    auto& diagnostics = Diagnostics();
    std::lock_guard lock(diagnostics.Mutex);
    auto instance = diagnostics.Instances.find(creature->GetInstanceId());
    if (instance != diagnostics.Instances.end())
        if (auto found = instance->second.find(creature->GetGUID()); found != instance->second.end())
            return found->second;

    return "pursuit not initialized";
}
}
