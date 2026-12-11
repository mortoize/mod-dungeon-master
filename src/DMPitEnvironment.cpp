/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DMPitEnvironment.h"

#include "Creature.h"
#include "CreatureData.h"
#include "DMExpeditionRuntime.h"
#include "DMPitEnvironmentPolicy.h"
#include "DungeonMasterMgr.h"
#include "Map.h"
#include "MapMgr.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "Player.h"
#include "PublicEncounterHazards.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "Timer.h"

#include <algorithm>
#include <chrono>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace DungeonMaster
{
namespace
{
using namespace Expedition;

// Adapted from AzerothCore pit_of_saron.cpp (npc_pos_icicle_trigger and
// npc_pos_collapsing_icicle), retained in source snapshot e0e2c2011a8ee473076863b206d302cfc8d1ca45.
// The original script and authors remain credited by the AzerothCore license above.
constexpr uint32 TunnelIcicleSpell = 69424;
constexpr uint32 IcicleAuraSpell = 69426;
constexpr uint32 IcicleDummySpell = 69428;
constexpr uint32 IceShardsSpell = 69425;
constexpr uint32 InvisibleModel = 11686;

struct PitRuntime
{
    PitEnvironmentScope Scope;
    PitTunnelStage Stage = PitTunnelStage::Dormant;
    PitTunnelObservation Observation;
    float LargestReach = 1.5f;
    uint64 NextObservation = 0;
    std::unordered_map<uint64, bool> Helpers;
};

struct PitRegistry
{
    std::mutex Mutex;
    std::unordered_map<uint32, PitRuntime> Instances;
};

PitRegistry& Registry()
{
    // Instance teardown can run during singleton destruction.
    static auto* registry = new PitRegistry;
    return *registry;
}

uint64 NowMs() { return uint64(GetTimeMS().count()); }

PitEnvironmentScope ScopeOf(Session const& session)
{
    return {session.RunId, session.MapId, session.InstanceId};
}

bool RegisteredHelper(PitEnvironmentScope const& scope, uint64 guid, bool requireStalker = false)
{
    auto& registry = Registry();
    std::lock_guard lock(registry.Mutex);
    auto runtime = registry.Instances.find(scope.Instance);
    if (runtime == registry.Instances.end() || runtime->second.Scope != scope)
        return false;

    auto helper = runtime->second.Helpers.find(guid);
    return helper != runtime->second.Helpers.end() && (!requireStalker || helper->second);
}

bool BindHelper(PitEnvironmentScope const& scope, uint64 guid, bool stalker)
{
    auto& registry = Registry();
    std::lock_guard lock(registry.Mutex);
    auto runtime = registry.Instances.find(scope.Instance);
    if (runtime == registry.Instances.end() || runtime->second.Scope != scope)
        return false;

    runtime->second.Helpers.insert_or_assign(guid, stalker);
    return true;
}

void ObserveTunnel(PitEnvironmentScope const& scope, bool force)
{
    uint64 now = NowMs();
    {
        auto& registry = Registry();
        std::lock_guard lock(registry.Mutex);
        auto runtime = registry.Instances.find(scope.Instance);
        if (runtime == registry.Instances.end() || runtime->second.Scope != scope
            || (!force && now < runtime->second.NextObservation))
            return;

        runtime->second.NextObservation = now + 250;
    }

    PitTunnelObservation observation;
    PitEnvironmentScope actual;
    float reach = 1.5f;
    Session* session = sDungeonMasterMgr->GetSessionByInstance(scope.Instance);
    if (session)
    {
        actual = ScopeOf(*session);
        observation.PrivateInstance = IsExpeditionInstance(scope.Instance);
        observation.RunActive = session->IsActive();
        if (SamePitEnvironment(scope, actual))
        {
            for (auto const& actor : session->SpawnedCreatures)
            {
                if (!actor.IsBoss || !actor.IsDead || !Owns(actor.Identity, scope.Run, scope.Map, scope.Instance))
                    continue;

                observation.GarfrostDone |= actor.EncounterId == 834;
                observation.IckDone |= actor.EncounterId == 836;
                observation.TyrannusDone |= actor.EncounterId == 838;
            }
            if (Map* map = sMapMgr->FindMap(scope.Map, scope.Instance))
                for (auto const& reference : map->GetPlayers())
                {
                    Player* player = reference.GetSource();
                    auto participant = player ? session->GetPlayerData(player->GetGUID()) : nullptr;
                    if (!player || !player->IsAlive() || !participant || !participant->ReturnAllowed
                        || !SameInstance(scope.Map, scope.Instance, player->GetMapId(), player->GetInstanceId()))
                        continue;

                    observation.ParticipantPresent = true;
                    observation.ParticipantAtEntrance |= player->IsInAreaTriggerRadius(
                        sObjectMgr->GetAreaTrigger(PitTunnelEntranceTrigger));
                    observation.ParticipantAtExit |= player->IsInAreaTriggerRadius(
                        sObjectMgr->GetAreaTrigger(PitTunnelExitTrigger));
                    if (std::isfinite(player->GetCombatReach()))
                        reach = std::max(reach, player->GetCombatReach());
                }
        }
    }

    auto& registry = Registry();
    std::lock_guard lock(registry.Mutex);
    auto runtime = registry.Instances.find(scope.Instance);
    if (runtime == registry.Instances.end() || runtime->second.Scope != scope)
        return;

    runtime->second.Stage = AdvancePitTunnel(runtime->second.Stage, scope, actual, observation);
    runtime->second.Observation = observation;
    runtime->second.LargestReach = reach;
}

bool HazardAllowed(PitEnvironmentScope const& scope, uint64 guid, bool force = false)
{
    ObserveTunnel(scope, force);
    auto& registry = Registry();
    std::lock_guard lock(registry.Mutex);
    auto runtime = registry.Instances.find(scope.Instance);
    return runtime != registry.Instances.end() && runtime->second.Scope == scope
        && CanRunPitHazard(runtime->second.Stage, scope, runtime->second.Scope,
            runtime->second.Observation, runtime->second.Helpers.contains(guid));
}

void RemoveHelper(PitEnvironmentScope const& scope, uint64 guid)
{
    PublicEncounter::RemoveCaster(scope.Map, scope.Instance, guid);
    auto& registry = Registry();
    std::lock_guard lock(registry.Mutex);
    auto runtime = registry.Instances.find(scope.Instance);
    if (runtime != registry.Instances.end() && runtime->second.Scope == scope)
        runtime->second.Helpers.erase(guid);
}

void PublishIcicleWarning(Creature* creature, PitEnvironmentScope const& scope)
{
    float reach = 1.5f;
    {
        auto& registry = Registry();
        std::lock_guard lock(registry.Mutex);
        auto runtime = registry.Instances.find(scope.Instance);
        if (runtime == registry.Instances.end() || runtime->second.Scope != scope)
            return;

        reach = runtime->second.LargestReach;
    }
    uint64 now = NowMs();
    PublicEncounter::Hazard warning;
    warning.Id = creature->GetGUID().GetRawValue();
    warning.CasterGuid = warning.Id;
    warning.RunId = scope.Run;
    warning.MapId = scope.Map;
    warning.InstanceId = scope.Instance;
    warning.SpellId = IceShardsSpell;
    warning.X = creature->GetPositionX();
    warning.Y = creature->GetPositionY();
    warning.Z = creature->GetPositionZ();
    warning.Radius = PitIcicleWarningRadius(reach);
    warning.HeightTolerance = warning.Radius;
    warning.ActivatesAtMs = now + PitIcicleWarningMs;
    warning.ExpiresAtMs = now + PitIcicleLifetimeMs;
    // The newly summoned, visible collapsing icicle is the native warning.
    // Activation is conservative: the periodic damage tick follows the 2.5s animation start.
    PublicEncounter::Publish(warning);
}

void CastCollapsingIcicle(PitEnvironmentScope scope, ObjectGuid guid)
{
    if (!HazardAllowed(scope, guid.GetRawValue(), true))
        return;

    Map* map = sMapMgr->FindMap(scope.Map, scope.Instance);
    Creature* creature = map ? map->GetCreature(guid) : nullptr;
    if (!creature)
        return;

    creature->CastSpell(creature, IcicleDummySpell, false);
    // CastSpell reaches hooks. Resolve the GUID again before the second native cast.
    map = sMapMgr->FindMap(scope.Map, scope.Instance);
    creature = map ? map->GetCreature(guid) : nullptr;
    if (creature && HazardAllowed(scope, guid.GetRawValue(), true))
        creature->CastSpell(creature, IcicleAuraSpell, true);
}

class PitEnvironmentAI final : public NullCreatureAI
{
public:
    PitEnvironmentAI(Creature* creature, PitEnvironmentScope scope, bool stalker)
        : NullCreatureAI(creature), _scope(scope), _guid(creature->GetGUID()), _stalker(stalker) { }

    ~PitEnvironmentAI() override { RemoveHelper(_scope, _guid.GetRawValue()); }

    void InitializeAI() override
    {
        Reset();
        // AIM_Initialize deletes the previous AI after selecting its replacement.
        // Bind here so the previous destructor cannot erase the new registration.
        if (BindHelper(_scope, _guid.GetRawValue(), _stalker))
            Arm();
    }

    void JustRespawned() override { InitializeAI(); }

    void Reset() override
    {
        scheduler.CancelAll();
        PublicEncounter::RemoveCaster(_scope.Map, _scope.Instance, _guid.GetRawValue());
    }

    void JustDied(Unit*) override
    {
        scheduler.CancelAll();
        PublicEncounter::RemoveCaster(_scope.Map, _scope.Instance, _guid.GetRawValue());
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_stalker && !HazardAllowed(_scope, _guid.GetRawValue()))
        {
            scheduler.CancelAll();
            PublicEncounter::RemoveCaster(_scope.Map, _scope.Instance, _guid.GetRawValue());
            me->DespawnOrUnsummon(1ms);
            return;
        }
        scheduler.Update(diff);
    }

private:
    void Arm()
    {
        if (_stalker)
        {
            scheduler.Schedule(0ms, 16s, [this](TaskContext context)
            {
                context.Repeat(16s, 24s);
                if (HazardAllowed(_scope, _guid.GetRawValue(), true))
                    me->CastSpell(me, TunnelIcicleSpell, false);
            });
            return;
        }
        PublishIcicleWarning(me, _scope);
        scheduler.Schedule(std::chrono::milliseconds(PitIcicleWarningMs), [scope = _scope, guid = _guid](TaskContext)
        {
            CastCollapsingIcicle(scope, guid);
        });
        scheduler.Schedule(7s, [this](TaskContext)
        {
            me->SetDisplayId(InvisibleModel);
        });
    }

    PitEnvironmentScope _scope;
    ObjectGuid _guid;
    bool _stalker;
};
}

CreatureAI* CreatePitEnvironmentAI(Creature* creature)
{
    if (!creature || creature->GetMapId() != PitMapId || !IsExpeditionInstance(creature->GetInstanceId()))
        return nullptr;

    Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId());
    if (!session)
        return nullptr;

    PitEnvironmentScope scope = ScopeOf(*session);
    PitEnvironmentScope actual{scope.Run, creature->GetMapId(), creature->GetInstanceId()};
    bool playerOwned = creature->IsPet() || creature->IsGuardian() || creature->IsTotem()
        || creature->GetCharmerOrOwnerPlayerOrPlayerItself();
    auto data = creature->GetSpawnId() ? sObjectMgr->GetCreatureData(creature->GetSpawnId()) : nullptr;
    bool databaseSpawn = data && data->id == PitStalkerEntry && data->mapid == PitMapId;
    bool ownedSummoner = creature->IsSummon() && RegisteredHelper(scope,
        creature->ToTempSummon()->GetSummonerGUID().GetRawValue(), true);
    // Both modern expeditions and legacy/roguelike runs reserve private instances.
    // The registry plus exact captured scope is authoritative, not the UI mode flag.
    if (!CanBindPitHelper(scope, actual, IsExpeditionInstance(actual.Instance), creature->GetEntry(), databaseSpawn,
        playerOwned, ownedSummoner))
        return nullptr;

    for (uint32 spell : {TunnelIcicleSpell, IcicleAuraSpell, IcicleDummySpell, IceShardsSpell, 70827u})
        if (!sSpellMgr->GetSpellInfo(spell))
            return nullptr;

    {
        auto& registry = Registry();
        std::lock_guard lock(registry.Mutex);
        auto found = registry.Instances.find(scope.Instance);
        if (found != registry.Instances.end() && (found->second.Scope != scope
            || (found->second.Helpers.size() >= 128
                && !found->second.Helpers.contains(creature->GetGUID().GetRawValue()))))
            return nullptr;

        if (found == registry.Instances.end() && registry.Instances.size() >= 256)
            return nullptr;
    }
    if (!sDungeonMasterMgr->RegisterEnvironmentCreature(creature, scope.Run))
        return nullptr;

    bool stalker = creature->GetEntry() == PitStalkerEntry;
    {
        auto& registry = Registry();
        std::lock_guard lock(registry.Mutex);
        auto& runtime = registry.Instances[scope.Instance];
        runtime.Scope = scope;
    }
    creature->SetReactState(REACT_PASSIVE);
    creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE
        | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    creature->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
    creature->SetLootRewardDisabled(true);
    creature->SetReputationRewardDisabled(true);
    creature->SetLootMode(0);
    return new PitEnvironmentAI(creature, scope, stalker);
}

void ResetPitEnvironment(uint32 mapId, uint32 instanceId)
{
    if (mapId != PitMapId || !instanceId)
        return;

    std::vector<uint64> helpers;
    {
        auto& registry = Registry();
        std::lock_guard lock(registry.Mutex);
        auto runtime = registry.Instances.find(instanceId);
        if (runtime == registry.Instances.end())
            return;

        for (auto const& [guid, stalker] : runtime->second.Helpers)
            helpers.push_back(guid);

        registry.Instances.erase(runtime);
    }
    for (uint64 guid : helpers)
    {
        PublicEncounter::RemoveCaster(mapId, instanceId, guid);
        if (Map* map = sMapMgr->FindMap(mapId, instanceId))
            if (Creature* creature = map->GetCreature(ObjectGuid(guid)))
                creature->DespawnOrUnsummon(1ms);
    }
}
}
