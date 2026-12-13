/* mod-dungeon-master — Generated actors and isolated instances, AGPL v3 */
#include "Chat.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DMConfig.h"
#include "DMEncounterAI.h"
#include "DMEnvironmentDirector.h"
#include "DMExpeditionRuntime.h"
#include "DMPitEnvironment.h"
#include "DMPursuitRuntime.h"
#include "DungeonMasterMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameTime.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "MapCollisionData.h"
#include "MapMgr.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "Player.h"
#include "PublicEncounterHazards.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <fstream>
#include <memory>
#include <unordered_map>
#include <unordered_set>

namespace DungeonMaster
{
namespace
{
std::unordered_map<uint32, std::array<float, 2>> VisualBounds;

float Clearance(Creature* creature, float dx, float dy, float dz, float altitude = 0.3f)
{
    auto const& collision = creature->GetMap()->GetMapCollisionData();
    float x = creature->GetPositionX(), y = creature->GetPositionY(), z = creature->GetPositionZ() + altitude;
    float rx = x + dx, ry = y + dy, rz = z + dz;
    collision.GetStaticTree().GetObjectHitPos(x, y, z, rx, ry, rz, rx, ry, rz, -0.1f);
    collision.GetDynamicTree().GetObjectHitPos(creature->GetPhaseMask(), x, y, z, rx, ry, rz, rx, ry, rz, -0.1f);
    return std::sqrt((rx-x)*(rx-x) + (ry-y)*(ry-y) + (rz-z)*(rz-z));
}

float ClearanceFrom(Creature* creature, Position const& position, float dx, float dy, float dz, float altitude)
{
    auto const& collision = creature->GetMap()->GetMapCollisionData();
    float x = position.GetPositionX(), y = position.GetPositionY(), z = position.GetPositionZ() + altitude;
    float rx = x + dx, ry = y + dy, rz = z + dz;
    collision.GetStaticTree().GetObjectHitPos(x, y, z, rx, ry, rz, rx, ry, rz, -0.1f);
    collision.GetDynamicTree().GetObjectHitPos(creature->GetPhaseMask(), x, y, z, rx, ry, rz, rx, ry, rz, -0.1f);
    return std::sqrt((rx-x)*(rx-x) + (ry-y)*(ry-y) + (rz-z)*(rz-z));
}

float ArenaMovementRadius(Creature* creature)
{
    float distance = 30;
    for (float altitude : {1.0f, 2.0f})
        for (uint32 ray = 0; ray < 16; ++ray)
        {
            float angle = float(ray) * float(M_PI) / 8;
            distance = std::min(distance, Clearance(creature, std::cos(angle) * 30,
                std::sin(angle) * 30, 0, altitude));
        }
    return std::clamp(distance * .85f - .5f, .5f, 25.0f);
}

void KeepExpeditionMapLoaded(uint32 mapId, uint32 instanceId)
{
    if (!sDungeonMasterMgr->GetSessionByInstance(instanceId))
        return;

    if (Map* map = sMapMgr->FindMap(mapId, instanceId))
        map->Events.AddEventAtOffset([mapId, instanceId]
        {
            KeepExpeditionMapLoaded(mapId, instanceId);
        }, 30s);
}

class ExpeditionInstanceScript : public InstanceScript
{
public:
    explicit ExpeditionInstanceScript(InstanceMap* map) : InstanceScript(map) { }
    void Initialize() override
    {
        Session* session = sDungeonMasterMgr->GetSessionByInstance(instance->GetInstanceId());
        auto profile = Expedition::FindMapProfile(instance->GetId());
        auto layout = session && profile ? Expedition::FindMapLayout(*profile, session->LayoutId) : nullptr;
        if (session && layout)
        {
            SetBossNumber(session->Encounters.size());
            for (uint32 slot = 0; slot < session->Encounters.size(); ++slot)
                InstanceScript::SetBossState(slot, NOT_STARTED);

            _encounters = session->Encounters;
            _environment = std::make_unique<Expedition::EnvironmentDirector>(*profile, *layout, [this](uint32 id)
            {
                auto found = std::find_if(_encounters.begin(), _encounters.end(),
                    [id](auto const& encounter) { return encounter.EncounterId == id; });
                if (found == _encounters.end())
                    return Expedition::EncounterStatus::NotStarted;

                EncounterState state = GetBossState(uint32(found - _encounters.begin()));
                return state == DONE ? Expedition::EncounterStatus::Done
                    : state == IN_PROGRESS ? Expedition::EncounterStatus::InProgress
                    : Expedition::EncounterStatus::NotStarted;
            });
        }
        ArmLease();
    }
    std::string GetSaveData() override { return "DMX 2"; }
    void Load(char const*) override { }
    void OnCreatureCreate(Creature* creature) override
    {
        if (creature->GetSpawnId() && !Expedition::IsEnvironmentHelper(instance->GetId(), creature->GetEntry()))
        {
            creature->SetReactState(REACT_PASSIVE);
            creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE
                | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            creature->SetLootRewardDisabled(true);
            creature->SetVisible(false);
            creature->DespawnOrUnsummon(1ms);
        }
    }
    void OnGameObjectCreate(GameObject* object) override
    {
        if (!_environment)
            return;

        auto policy = _environment->ObjectPolicy(object->GetEntry(), object->GetGoType());
        if (instance->GetId() == 36 && (object->GetEntry() == 17155 || object->GetEntry() == 16398))
        {
            // These utility objects live for this generated run, independent of the native daily respawn.
            object->SetRespawnTime(0);
            object->SetLootState(GO_READY);
            object->RemoveGameObjectFlag(GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE);
        }
        if (policy == Expedition::EnvironmentObject::Interaction)
            object->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);

        if (policy == Expedition::EnvironmentObject::BlockReward)
        {
            object->SetGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
            return;
        }
        ApplyObjectState(object);
    }
    bool SetBossState(uint32 id, EncounterState state) override
    {
        if (!InstanceScript::SetBossState(id, state))
            return false;

        RefreshGates();
        return true;
    }
    void SetEncounterState(uint32 encounter, Expedition::EncounterStatus state)
    {
        auto found = std::find_if(_encounters.begin(), _encounters.end(),
            [encounter](auto const& arena) { return arena.EncounterId == encounter; });
        if (found != _encounters.end())
            SetBossState(uint32(found - _encounters.begin()), state == Expedition::EncounterStatus::Done ? DONE
                : state == Expedition::EncounterStatus::InProgress ? IN_PROGRESS : NOT_STARTED);
    }
    bool EncounterAvailable(uint32 encounter) const
    {
        return _environment && _environment->EncounterAvailable(encounter);
    }
    bool CanFireCannon(Player* player, GameObject* object) const
    {
        if (!_environment || !player || !object || instance->GetId() != 36 || object->GetEntry() != 16398
            || !player->IsAlive() || player->IsBeingTeleported() || _cannonFiring)
            return false;

        auto result = _environment->CheckObject(16398, player->HasItemCount(5397),
            player->IsInCombat() || IsEncounterInProgress());
        return result.Allowed && result.Changed;
    }
    bool UseObject(Player* player, GameObject* object, bool castConsumesItem = false)
    {
        if (!_environment || !player || !object)
            return true;

        auto policy = _environment->ObjectPolicy(object->GetEntry(), object->GetGoType());
        if (policy == Expedition::EnvironmentObject::BlockReward)
            return true;

        if (instance->GetId() == 36 && object->GetEntry() == 17155)
        {
            // Replacements prevent a lost item/carrier from blocking the run; the chest never despawns.
            if (player->IsAlive() && !_environment->InteractionComplete(16398) && !player->HasItemCount(5397))
                player->AddItem(5397, 1);

            return true;
        }
        if (policy == Expedition::EnvironmentObject::Gate)
            return !player->IsAlive() || player->IsBeingTeleported()
                || !Expedition::AllowsNativePortalUse(instance->GetId(), object->GetEntry(),
                    _environment->GateOpen(object->GetEntry()).value_or(false),
                    player->IsInCombat() || IsEncounterInProgress());

        if (policy != Expedition::EnvironmentObject::Interaction)
            return false;

        if (!player->IsAlive() || player->IsBeingTeleported())
            return true;

        if (instance->GetId() == 129 && object->GetEntry() == 148917)
        {
            auto action = _gong.Activate(player->IsInCombat() || IsEncounterInProgress());
            if (action == Expedition::GongAction::Denied)
            {
                ChatHandler(player->GetSession()).SendSysMessage("Defeat the gong's current challengers before sounding it again.");
                return true;
            }
            if (action != Expedition::GongAction::Guardian)
            {
                SpawnGongWave(player, object);
                return true;
            }
        }

        auto profile = Expedition::FindMapProfile(instance->GetId());
        uint32 required = 0;
        for (auto const& rule : profile->Interactions)
            if (rule.ObjectEntry == object->GetEntry())
                required = rule.RequiredItem;

        auto result = _environment->UseObject(object->GetEntry(), !required || player->HasItemCount(required),
            player->IsInCombat() || IsEncounterInProgress());
        if (!result.Explanation.empty())
            ChatHandler(player->GetSession()).SendSysMessage(result.Explanation);

        if (result.Allowed && result.NativeUse)
            return false;

        if (!result.Allowed || !result.Changed)
            return true;

        // An item spell owns its cast item until Spell::TakeCastItem. Deleting it here leaves a dangling pointer.
        if (result.ConsumeItem && !castConsumesItem)
            player->DestroyItemCount(result.ConsumeItem, 1, true);

        if (instance->GetId() == 36 && object->GetEntry() == 16398)
        {
            _cannonFiring = true;
            object->SendCustomAnim(0);
            Session* session = sDungeonMasterMgr->GetSessionByInstance(instance->GetInstanceId());
            uint64 runId = session ? session->RunId : 0;
            // Native world.smart_scripts(1639800): breach the door 500ms after the cannon animation.
            scheduler.Schedule(500ms, [this, runId](TaskContext)
            {
                Session* current = sDungeonMasterMgr->GetSessionByInstance(instance->GetInstanceId());
                if (!current || current->RunId != runId)
                    return;

                _cannonFiring = false;
                RefreshGates();
            });
            return true;
        }
        object->SetGoState(GO_STATE_ACTIVE);
        ArmGundrakBridge();
        Session* session = sDungeonMasterMgr->GetSessionByInstance(instance->GetInstanceId());
        if (result.WaveSize && (!session || !result.WaveEntry))
        {
            _environment->ResetEvent(result.EventId);
            if (session)
                session->State = SessionState::Failed;

            return true;
        }
        if (session && result.WaveEntry && result.WaveSize)
        {
            uint32 sessionId = session->SessionId;
            uint64 runId = session->RunId;
            if (!ResolveWaveSession(sessionId, runId))
                return true;
            ObjectGuid playerGuid = player->GetGUID();
            Position origin = object->GetPosition();
            for (uint32 i = 0; i < result.WaveSize; ++i)
            {
                Position position = origin;
                position.m_positionX += 3 + float(i % 3);
                position.m_positionY += float(i / 3);
                Creature* actor = instance->SummonCreature(result.WaveEntry, position);
                ObjectGuid guid = actor ? actor->GetGUID() : ObjectGuid::Empty;
                session = ResolveWaveSession(sessionId, runId);
                if (!session)
                {
                    DiscardWaveActor(guid, runId);
                    return true;
                }
                if (actor)
                {
                    bool scaled = sDungeonMasterMgr->ScaleSummonedCreature(actor, session, (uint64(result.EventId) << 32) | i);
                    session = ResolveWaveSession(sessionId, runId);
                    actor = instance->GetCreature(guid);
                    if (!session)
                    {
                        DiscardWaveActor(guid, runId);
                        return true;
                    }
                    if (!scaled || !actor || !actor->IsInWorld() || !actor->IsAlive())
                    {
                        _environment->ResetEvent(result.EventId);
                        session->State = SessionState::Failed;
                        session->EndTime = GameTime::GetGameTime().count();
                        break;
                    }
                    _eventActors[guid] = result.EventId;
                    actor->AIM_Initialize(CreateGeneratedTrashAI(actor));
                    session = ResolveWaveSession(sessionId, runId);
                    actor = instance->GetCreature(guid);
                    if (!session)
                    {
                        DiscardWaveActor(guid, runId);
                        return true;
                    }
                    if (!actor || !actor->IsInWorld() || !actor->IsAlive() || !actor->AI())
                    {
                        _environment->ResetEvent(result.EventId);
                        session->State = SessionState::Failed;
                        session->EndTime = GameTime::GetGameTime().count();
                        break;
                    }
                    player = ObjectAccessor::GetPlayer(instance, playerGuid);
                    if (player)
                        actor->AI()->AttackStart(player);
                    session = ResolveWaveSession(sessionId, runId);
                    if (!session)
                    {
                        DiscardWaveActor(guid, runId);
                        return true;
                    }
                }
                else
                {
                    _environment->ResetEvent(result.EventId);
                    session->State = SessionState::Failed;
                    session->EndTime = GameTime::GetGameTime().count();
                    break;
                }
            }
        }
        RefreshGates();
        return true;
    }
    void OnUnitDeath(Unit* unit) override
    {
        if (!_environment || !unit)
            return;

        auto found = _eventActors.find(unit->GetGUID());
        if (found != _eventActors.end())
        {
            _environment->EventActorDied(found->second);
            if (instance->GetId() == 129 && (found->second == 595669 || found->second == 595670))
                _gong.ActorDied(uint8(found->second - 595668));

            _eventActors.erase(found);
            RefreshGates();
        }
    }
    void Update(uint32 diff) override
    {
        scheduler.Update(diff);
        _updateTimer += diff;
        if (_updateTimer < 1000)
            return;

        _updateTimer = 0;
        Session* session = sDungeonMasterMgr->GetSessionByInstance(instance->GetInstanceId());
        if (!session || !_environment || _eventActors.empty() || !session->IsPartyWiped())
            return;

        for (auto const& [guid, event] : _eventActors)
        {
            _environment->ResetEvent(event);
            if (Creature* actor = instance->GetCreature(guid))
                actor->DespawnOrUnsummon();
        }
        _eventActors.clear();
        _gong.Reset();
        RefreshGates();
    }
    bool IsEncounterInProgress() const override
    {
        for (uint32 i = 0; i < _encounters.size(); ++i)
            if (GetBossState(i) == IN_PROGRESS)
                return true;

        return !_eventActors.empty();
    }
    void OnPlayerEnter(Player* player) override
    {
        Session* session = sDungeonMasterMgr->GetSessionByPlayer(player->GetGUID());
        auto participant = session ? session->GetPlayerData(player->GetGUID()) : nullptr;
        if (!session || !participant || !participant->ReturnAllowed
            || !Expedition::SameInstance(session->MapId, session->InstanceId, instance->GetId(), instance->GetInstanceId()))
        {
            auto bind = sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), instance->GetId(),
                instance->GetDifficulty());
            if (bind && bind->save->GetInstanceId() == instance->GetInstanceId())
                sInstanceSaveMgr->PlayerUnbindInstance(player->GetGUID(), instance->GetId(), instance->GetDifficulty(), true, player);

            if (!player->TeleportToEntryPoint())
                player->TeleportTo(player->m_homebindMapId, player->m_homebindX, player->m_homebindY, player->m_homebindZ, 0);

            return;
        }
        ArmLease();
        SaveToDB();
    }
private:
    void ApplyObjectState(GameObject* object)
    {
        if (auto open = _environment->GateOpen(object->GetEntry()))
        {
            if (instance->GetId() == 36 && object->GetEntry() == 16397 && _cannonFiring)
                open = false;

            auto special = Expedition::SpecialDeviceState(instance->GetId(), object->GetEntry(), *open,
                [this](uint32 entry) { return _environment->InteractionComplete(entry); }, _gundrakLowered);
            if (special)
                object->SetGoState(GOState(*special));
            else
                HandleGameObject(ObjectGuid::Empty, *open, object);

            if (*open)
                object->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
        }
        if (instance->GetId() == 129 && object->GetEntry() == 148917)
        {
            if (_gong.Remaining() || _gong.GuardianReleased())
                object->SetGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
            else
            {
                object->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
                object->SetGoState(GO_STATE_READY);
            }
        }
        if (_gundrakArmed && instance->GetId() == 604 && object->GetEntry() == 192633
            && object->AI() && _gundrakCollisionSignalled.insert(object->GetGUID()).second)
            object->AI()->SetData(0, 1);
    }
    void ArmGundrakBridge()
    {
        if (instance->GetId() != 604 || _gundrakArmed
            || !_environment->GateOpen(192633).value_or(false))
            return;

        _gundrakArmed = true;
        // Native instance_gundrak.cpp lowers the statues/collision after5s.
        // Keep its collision SmartAI signal; generated combat actors replace the old rhino patrols.
        scheduler.Schedule(5s, [this](TaskContext)
        {
            Session* session = sDungeonMasterMgr->GetSessionByInstance(instance->GetInstanceId());
            if (!session || !PublicEncounter::IsCustomEncounterMode(instance->GetId(), instance->GetInstanceId()))
                return;

            _gundrakLowered = true;
            RefreshGates();
        });
    }
    void SpawnGongWave(Player* player, GameObject* gong)
    {
        Session* session = sDungeonMasterMgr->GetSessionByInstance(instance->GetInstanceId());
        if (!session)
        {
            _gong.Reset();
            return;
        }
        uint32 sessionId = session->SessionId;
        uint64 runId = session->RunId;
        if (!ResolveWaveSession(sessionId, runId))
            return;
        ObjectGuid playerGuid = player->GetGUID();
        uint32 event = 595668 + _gong.Wave();
        gong->SetGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
        for (auto const& spawn : Expedition::RazorfenGongWave(_gong.Wave()))
        {
            Position point(spawn.X, spawn.Y, spawn.Z, spawn.O);
            Creature* creature = HasUsableGeneratedModel(spawn.Entry) ? instance->SummonCreature(spawn.Entry, point) : nullptr;
            ObjectGuid guid = creature ? creature->GetGUID() : ObjectGuid::Empty;
            session = ResolveWaveSession(sessionId, runId);
            if (!session)
            {
                DiscardWaveActor(guid, runId);
                return;
            }
            if (!creature)
            {
                session->State = SessionState::Failed;
                session->EndTime = GameTime::GetGameTime().count();
                return;
            }
            _eventActors[guid] = event;
            bool scaled = sDungeonMasterMgr->ScaleSummonedCreature(creature, session, (uint64(event) << 32) | _eventActors.size());
            session = ResolveWaveSession(sessionId, runId);
            if (!session)
            {
                DiscardWaveActor(guid, runId);
                return;
            }
            if (!scaled)
            {
                session->State = SessionState::Failed;
                session->EndTime = GameTime::GetGameTime().count();
                return;
            }
            creature = instance->GetCreature(guid);
            if (!creature || !creature->IsInWorld() || !creature->IsAlive())
            {
                session->State = SessionState::Failed;
                session->EndTime = GameTime::GetGameTime().count();
                return;
            }
            creature->AIM_Initialize(CreateGeneratedTrashAI(creature));
            session = ResolveWaveSession(sessionId, runId);
            creature = instance->GetCreature(guid);
            if (!session)
            {
                DiscardWaveActor(guid, runId);
                return;
            }
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || !creature->AI())
            {
                session->State = SessionState::Failed;
                session->EndTime = GameTime::GetGameTime().count();
                return;
            }
            player = ObjectAccessor::GetPlayer(instance, playerGuid);
            if (player)
                creature->AI()->AttackStart(player);
            session = ResolveWaveSession(sessionId, runId);
            if (!session)
            {
                DiscardWaveActor(guid, runId);
                return;
            }
        }
        player = ObjectAccessor::GetPlayer(instance, playerGuid);
        if (!player)
            return;
        ChatHandler(player->GetSession()).SendSysMessage("The gong's challengers emerge. Defeat the entire wave before sounding it again.");
    }
    Session* ResolveWaveSession(uint32 sessionId, uint64 runId) const
    {
        Session* session = sDungeonMasterMgr->GetSession(sessionId);
        return session && session->RunId == runId && session->IsActive() && !session->EndAfterRewards
            && !session->EndAfterLoot && Expedition::SameInstance(session->MapId, session->InstanceId,
            instance->GetId(), instance->GetInstanceId()) ? session : nullptr;
    }
    void DiscardWaveActor(ObjectGuid guid, uint64 runId)
    {
        if (!guid)
            return;

        Creature* actor = instance->GetCreature(guid);
        if (!actor || !actor->IsSummon())
            return;

        Expedition::ActorIdentity identity;
        if (sDungeonMasterMgr->GetOwnedIdentity(guid, instance->GetInstanceId(), identity)
            && !Expedition::Owns(identity, runId, instance->GetId(), instance->GetInstanceId()))
            return;

        // The GUID was captured from this wave's own summon. An actor already
        // claimed by a different run must never be removed during old-run cleanup.
        _eventActors.erase(guid);
        actor->SetLootRewardDisabled(true);
        actor->DespawnOrUnsummon(1ms);
    }
    void RefreshGates()
    {
        if (!_environment)
            return;

        for (auto const& pair : instance->GetGameObjectBySpawnIdStore())
            if (GameObject* object = pair.second)
                ApplyObjectState(object);
    }
    void ArmLease()
    {
        if (_leaseArmed)
            return;

        _leaseArmed = true;
        KeepExpeditionMapLoaded(instance->GetId(), instance->GetInstanceId());
    }
    std::unique_ptr<Expedition::EnvironmentDirector> _environment;
    std::vector<Expedition::EncounterAnchor> _encounters;
    std::unordered_map<ObjectGuid, uint32> _eventActors;
    Expedition::RazorfenGongDirector _gong;
    std::unordered_set<ObjectGuid> _gundrakCollisionSignalled;
    uint32 _updateTimer = 0;
    bool _leaseArmed = false;
    bool _gundrakArmed = false;
    bool _gundrakLowered = false;
    bool _cannonFiring = false;
};

class ExpeditionMapScript : public AllMapScript
{
public:
    ExpeditionMapScript() : AllMapScript("dm_expedition_map") { }
    void OnBeforeCreateInstanceScript(InstanceMap* map, InstanceScript** script, bool load,
                                      std::string data, uint32) override
    {
        if (IsExpeditionInstance(map->GetInstanceId()) || data.rfind("DMX ", 0) == 0)
        {
            ReserveExpeditionInstance(map->GetInstanceId());
            *script = new ExpeditionInstanceScript(map);
            // A reserved instance has a saved row before its first map is built.
            // Core skips Initialize for hook-provided scripts on this load path.
            if (load)
                (*script)->Initialize();
        }
    }
    void OnDestroyInstance(MapInstanced*, Map* map) override
    {
        ResetPitEnvironment(map->GetId(), map->GetInstanceId());
        PublicEncounter::SetCustomEncounterMode(map->GetId(), map->GetInstanceId(), false);
        ReleaseExpeditionInstance(map->GetInstanceId());
    }
};

class ExpeditionGameObjectScript : public AllGameObjectScript
{
public:
    ExpeditionGameObjectScript() : AllGameObjectScript("dm_expedition_gameobject") { }
    GameObjectAI* GetGameObjectAI(GameObject* object) const override
    {
        if (!object || !object->GetSpawnId() || !IsExpeditionInstance(object->GetInstanceId()))
            return nullptr;

        auto profile = Expedition::FindMapProfile(object->GetMapId());
        if (!profile)
            return new GameObjectAI(object);

        if (Expedition::PreserveEnvironmentAI(object->GetMapId(), object->GetEntry()))
            return nullptr;

        bool owned = std::any_of(profile->Gates.begin(), profile->Gates.end(), [object](auto const& gate)
            { return gate.ObjectEntry == object->GetEntry(); })
            || std::any_of(profile->Interactions.begin(), profile->Interactions.end(), [object](auto const& interaction)
                { return interaction.ObjectEntry == object->GetEntry(); });
        // Profile-owned gates/devices have one director. Native transports, traps and utility
        // objects retain their original type/AI behavior instead of receiving a blanket override.
        return owned || object->GetGoType() == GAMEOBJECT_TYPE_CHEST ? new GameObjectAI(object) : nullptr;
    }
    bool CanGameObjectGossipHello(Player* player, GameObject* object) override
    {
        if (!object || !IsExpeditionInstance(object->GetInstanceId()))
            return false;

        auto script = dynamic_cast<ExpeditionInstanceScript*>(object->GetInstanceScript());
        return script ? script->UseObject(player, object) : true;
    }
};

// The native item still casts 6250; only its generated-Deadmines effect is directed by this instance.
class spell_dm_fire_cannon : public SpellScript
{
    PrepareSpellScript(spell_dm_fire_cannon);

    ExpeditionInstanceScript* GeneratedInstance()
    {
        auto caster = GetCaster();
        return caster && caster->GetMapId() == 36 && IsExpeditionInstance(caster->GetInstanceId())
            ? dynamic_cast<ExpeditionInstanceScript*>(caster->GetInstanceScript()) : nullptr;
    }
    SpellCastResult CheckCast()
    {
        auto script = GeneratedInstance();
        if (!script)
        {
            auto caster = GetCaster();
            return caster && caster->GetMapId() == 36 && IsExpeditionInstance(caster->GetInstanceId())
                ? SPELL_FAILED_NOT_READY : SPELL_CAST_OK;
        }
        // CheckCast runs again immediately before effects: concurrent casts cannot spend a second powder.
        return script->CanFireCannon(GetCaster()->ToPlayer(), GetExplTargetGObj())
            ? SPELL_CAST_OK : SPELL_FAILED_NOT_READY;
    }
    void Fire(SpellEffIndex effect)
    {
        if (auto script = GeneratedInstance())
        {
            PreventHitDefaultEffect(effect);
            script->UseObject(GetCaster()->ToPlayer(), GetHitGObj(), true);
        }
    }
    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dm_fire_cannon::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_dm_fire_cannon::Fire, EFFECT_0, SPELL_EFFECT_OPEN_LOCK);
    }
};

class ExpeditionCreatureScript : public AllCreatureScript
{
public:
    ExpeditionCreatureScript() : AllCreatureScript("dm_expedition_creature") { }
    CreatureAI* GetCreatureAI(Creature* creature) const override
    {
        if (!IsExpeditionInstance(creature->GetInstanceId()))
            return nullptr;

        if (CreatureAI* helper = CreatePitEnvironmentAI(creature))
            return helper;

        if (creature->GetSpawnId())
            return Expedition::IsEnvironmentHelper(creature->GetMapId(), creature->GetEntry())
                ? nullptr : new PassiveAI(creature);

        uint8 level = 0;
        uint32 health = 0;
        if (sDungeonMasterMgr->GetOwnedCreature(creature->GetGUID(), creature->GetInstanceId(), level, health))
        {
            if (Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId()))
                for (auto const& actor : session->SpawnedCreatures)
                    if (actor.Guid == creature->GetGUID())
                    {
                        if (actor.Life != Expedition::ActorLife::Alive)
                        {
                            creature->SetReactState(REACT_PASSIVE);
                            creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                            creature->DespawnOrUnsummon(1ms);
                            return new PassiveAI(creature);
                        }
                        if (actor.IsBoss)
                            return CreateGeneratedBossAI(creature, *session);
                    }

            return CreateGeneratedTrashAI(creature);
        }
        if (creature->IsPet() || creature->IsGuardian() || creature->IsTotem()
            || creature->GetCharmerOrOwnerPlayerOrPlayerItself()
            || (creature->IsSummon() && creature->ToTempSummon()->GetSummonerGUID().IsPlayer()))
            return nullptr;

        return new PassiveAI(creature);
    }
};
}

std::vector<CreatureModel> UsableModels(uint32 entry)
{
    std::vector<CreatureModel> models;
    if (CreatureTemplate const* prototype = sObjectMgr->GetCreatureTemplate(entry))
        for (auto const& candidate : prototype->Models)
        {
            auto display = sCreatureDisplayInfoStore.LookupEntry(candidate.CreatureDisplayID);
            auto model = display ? sCreatureModelDataStore.LookupEntry(display->ModelId) : nullptr;
            auto info = sObjectMgr->GetCreatureModelInfo(candidate.CreatureDisplayID);
            if (model && info && info->bounding_radius > 0 && info->combat_reach > 0
                && std::isfinite(model->CollisionHeight) && model->CollisionHeight > 0
                && std::isfinite(model->CollisionWidth) && model->CollisionWidth > 0
                && std::isfinite(candidate.DisplayScale) && candidate.DisplayScale > 0
                && std::isfinite(display->scale) && display->scale > 0)
                models.push_back(candidate);
        }
    bool weighted = std::any_of(models.begin(), models.end(), [](CreatureModel const& model)
    {
        return model.Probability > 0;
    });
    if (weighted)
        std::erase_if(models, [](CreatureModel const& model) { return model.Probability <= 0; });

    std::sort(models.begin(), models.end(), [](CreatureModel const& a, CreatureModel const& b)
    {
        return a.CreatureDisplayID < b.CreatureDisplayID;
    });
    return models;
}

bool HasUsableGeneratedModel(uint32 entry)
{
    CreatureTemplate const* prototype = sObjectMgr->GetCreatureTemplate(entry);
    if (!prototype || prototype->MovementType == WAYPOINT_MOTION_TYPE)
        return false;

    Expedition::CombatActorFacts facts;
    facts.Entry = entry;
    facts.Name = prototype->Name;
    facts.CreatureType = prototype->type;
    facts.VehicleId = prototype->VehicleId;
    facts.GroundMovement = prototype->Movement.IsGroundAllowed() && !prototype->Movement.IsRooted()
        && !(prototype->unit_flags & UNIT_FLAG_DISABLE_MOVE);
    facts.FlightMovement = prototype->Movement.IsFlightAllowed();
    facts.Hover = prototype->Movement.Ground == CreatureGroundMovementType::Hover;
    facts.Invulnerable = (prototype->unit_flags & (UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC))
        == (UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    facts.HasUsableModel = !UsableModels(entry).empty();
    facts.Attackable = !(prototype->unit_flags & (UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE));
    facts.ScriptOnlyHelper = prototype->HasFlagsExtra(CREATURE_FLAG_EXTRA_TRIGGER);
    facts.EnvironmentHelper = std::any_of(Expedition::MapProfiles().begin(), Expedition::MapProfiles().end(),
        [entry](auto const& map) { return Expedition::IsEnvironmentHelper(map.MapId, entry); });
    return Expedition::CombatActorRejection(facts).empty();
}

Creature* NormalizeGeneratedCombatActor(Creature* creature)
{
    if (!creature)
        return nullptr;

    if (creature->IsMounted())
    {
        ObjectGuid guid = creature->GetGUID();
        uint32 mapId = creature->GetMapId();
        uint32 instanceId = creature->GetInstanceId();
        // Dismount removes auras and can run scripts that remove the actor.
        // No creature pointer from before that callback may escape to a caller.
        creature->Dismount();
        Map* map = sMapMgr->FindMap(mapId, instanceId);
        creature = map ? map->GetCreature(guid) : nullptr;
        if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsMounted())
            return nullptr;
    }
    creature->SetUseAssignedLevelForTarget(true);
    creature->SetCanFly(false);
    creature->SetDisableGravity(false);
    creature->SetCombatMovement(false);
    creature->SetFaction(14);
    creature->SetReactState(REACT_AGGRESSIVE);
    creature->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
    creature->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC
        | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_PACIFIED | UNIT_FLAG_STUNNED | UNIT_FLAG_FLEEING);
    creature->SetImmuneToPC(false);
    creature->SetImmuneToNPC(false);
    return creature;
}

bool CanActivateGeneratedEncounter(Map* map, uint32 encounterId)
{
    if (!map || !IsExpeditionInstance(map->GetInstanceId()))
        return false;

    auto script = dynamic_cast<ExpeditionInstanceScript*>(map->ToInstanceMap()->GetInstanceScript());
    return script && script->EncounterAvailable(encounterId);
}
bool CanActivateGeneratedEncounter(Creature* creature, uint32 encounterId)
{
    return creature && CanActivateGeneratedEncounter(creature->GetMap(), encounterId);
}

void SetGeneratedEncounterState(Creature* creature, uint32 encounter, Expedition::EncounterStatus state)
{
    if (!creature || !IsExpeditionInstance(creature->GetInstanceId()))
        return;

    if (auto script = dynamic_cast<ExpeditionInstanceScript*>(creature->GetInstanceScript()))
        script->SetEncounterState(encounter, state);
}

bool ChooseGeneratedDisplay(Creature* creature, Session const& session, uint64 actorSeed, uint32 variant)
{
    auto models = UsableModels(creature->GetEntry());
    if (models.empty())
        return false;

    Expedition::RandomStream visual(session.Seed, actorSeed ^ 0x56495355414cULL);
    uint32 count = uint32(models.size());
    uint32 choice = (visual.Next(count) + variant % count) % count;
    auto const& model = models[choice];
    creature->SetNativeDisplayId(model.CreatureDisplayID);
    creature->SetDisplayId(model.CreatureDisplayID, model.DisplayScale);
    return true;
}

void SetGeneratedVitalStats(Creature* creature, uint32 health, uint32 armor)
{
    // Aura recalculation must start from the generated budget, not the source boss template.
    for (auto mod : {UNIT_MOD_HEALTH, UNIT_MOD_ARMOR})
    {
        creature->SetStatFlatModifier(mod, BASE_VALUE, mod == UNIT_MOD_HEALTH ? float(health) : float(armor));
        creature->SetStatFlatModifier(mod, TOTAL_VALUE, 0);
        creature->SetStatPctModifier(mod, BASE_PCT, 1);
        creature->SetStatPctModifier(mod, TOTAL_PCT, 1);
    }
    creature->SetMaxHealth(health);
    creature->SetHealth(health);
    creature->SetArmor(armor);
}

void SetGeneratedWeaponDamage(Creature* creature, float minimum, float maximum)
{
    // Native boss templates may multiply damage dozens of times. The generated budget already includes scaling.
    creature->SetStatFlatModifier(UNIT_MOD_DAMAGE_MAINHAND, BASE_VALUE, 0);
    creature->SetStatFlatModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_VALUE, 0);
    creature->SetStatPctModifier(UNIT_MOD_DAMAGE_MAINHAND, BASE_PCT, 1);
    creature->SetStatPctModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, 1);
    // A later debuff recalculates AP from UnitMods; resetting only the visible
    // fields would bring back the source template's attack power during combat.
    creature->SetStatFlatModifier(UNIT_MOD_ATTACK_POWER, BASE_VALUE, 0);
    creature->SetStatFlatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 0);
    creature->SetStatPctModifier(UNIT_MOD_ATTACK_POWER, BASE_PCT, 1);
    creature->SetStatPctModifier(UNIT_MOD_ATTACK_POWER, TOTAL_PCT, 1);
    creature->SetInt32Value(UNIT_FIELD_ATTACK_POWER, 0);
    creature->SetUInt32Value(UNIT_FIELD_ATTACK_POWER_MODS, 0);
    creature->SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0);
    creature->SetAttackTime(BASE_ATTACK, 2000);
    float divisor = std::max(0.01f, creature->GetCreatureTemplate()->DamageModifier)
        * creature->GetAPMultiplier(BASE_ATTACK, false);
    creature->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, minimum / divisor);
    creature->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, maximum / divisor);
    creature->UpdateDamagePhysical(BASE_ATTACK);
}

bool FitGeneratedCreature(Creature* creature, bool boss, float minimumMovementRadius, std::string* failure)
{
    auto display = sCreatureDisplayInfoStore.LookupEntry(creature->GetDisplayId());
    auto model = display ? sCreatureModelDataStore.LookupEntry(display->ModelId) : nullptr;
    if (!model || model->CollisionHeight <= 0 || model->CollisionWidth <= 0
        || !creature->GetMap()->GetMapCollisionData().GetStaticTreeSharedPtr())
    {
        if (failure)
            *failure = "missing usable collision metadata or static map tree";

        return false;
    }

    Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId());
    Expedition::GeometrySettings settings = session ? session->GeometryRules : Expedition::GeometrySettings{};
    uint32 type = creature->GetCreatureTemplate()->type;
    float typeScale = session && type < session->Rules.ModelScales.size() ? session->Rules.ModelScales[type] : 1;
    settings.NarrowBossHeight *= typeScale;
    settings.MediumBossHeight *= typeScale;
    settings.LargeBossHeight *= typeScale;
    settings.TrashHeight *= typeScale;
    float arenaRadius = ArenaMovementRadius(creature);
    float desiredHeight = boss ? (arenaRadius >= 16 ? settings.LargeBossHeight
        : arenaRadius >= 8 ? settings.MediumBossHeight : settings.NarrowBossHeight) : settings.TrashHeight;
    float currentScale = creature->GetObjectScale();
    Expedition::ModelExtent visualExtent;
    if (auto bounds = VisualBounds.find(display->ModelId); bounds != VisualBounds.end())
        visualExtent = {bounds->second[0], bounds->second[1]};

    auto extent = Expedition::ModelExtentFromMetadata(model->CollisionHeight, model->CollisionWidth,
        model->Scale * display->scale, visualExtent);
    float nativeHeight = extent.Height;
    float nativeWidth = extent.Width;
    auto search = Expedition::FindArenaEnvelope(nativeHeight, nativeWidth, currentScale, 1,
        arenaRadius, boss, arenaRadius * .55f, minimumMovementRadius, [&](float movementRadius)
    {
        std::vector<Expedition::GeometrySample> envelope;
        for (uint32 sample = 0; sample < 33; ++sample)
        {
            Position point = creature->GetPosition();
            if (sample)
            {
                float angle = float((sample - 1) % 16) * float(M_PI) / 8;
                float radius = movementRadius * (sample > 16 ? 1.0f : .5f);
                point.m_positionX += std::cos(angle) * radius;
                point.m_positionY += std::sin(angle) * radius;
            }
            auto ground = Expedition::ProbeNearbyFloor(point.GetPositionZ(), 2, [&](float origin)
            {
                return creature->GetMap()->GetHeight(point.GetPositionX(), point.GetPositionY(), origin);
            });
            Expedition::GeometrySample measured;
            measured.ValidFloor = ground && *ground > INVALID_HEIGHT;
            if (!measured.ValidFloor)
            {
                envelope.push_back(measured);
                return envelope;
            }
            measured.GroundDelta = *ground - creature->GetPositionZ();
            point.m_positionZ = *ground;
            measured.Height = ClearanceFrom(creature, point, 0, 0, 30, .3f);
            float radius = 30;
            for (float altitude : {.5f, std::min(measured.Height * .8f, desiredHeight * .5f),
                std::min(measured.Height * .8f, desiredHeight)})
                for (uint32 ray = 0; ray < 8; ++ray)
                {
                    float angle = float(ray) * float(M_PI) / 4;
                    radius = std::min(radius, ClearanceFrom(creature, point, std::cos(angle) * 30,
                        std::sin(angle) * 30, 0, altitude));
                }
            measured.Width = radius * 2;
            envelope.push_back(measured);
            auto pointFit = Expedition::FitArenaModel(nativeHeight, nativeWidth, currentScale, 1,
                arenaRadius, boss, {measured}, settings);
            if (!pointFit.Fits() || (boss && pointFit.FinalHeight < pointFit.DesiredHeight * .55f))
                return envelope; // A rejecting witness is enough; every accepted circle still measures all33 points.
        }
        return envelope;
    }, settings);
    auto const& fit = search.Fit;
    if (!search.Fits())
    {
        if (failure)
            *failure = Acore::StringFormat("{}; native={}x{} room={} attempts={} finalHeight={} targetHeight={} clearance={}x{}",
                fit.Reason, nativeHeight, nativeWidth, arenaRadius, search.Attempts, fit.FinalHeight,
                fit.DesiredHeight, fit.MinimumHeight, fit.MinimumWidth);

        return false;
    }

    uint8 level = 0;
    uint32 health = 0;
    if (!sDungeonMasterMgr->GetOwnedCreature(creature->GetGUID(), creature->GetInstanceId(), level, health))
        sDungeonMasterMgr->RegisterOwnedCreature(creature->GetGUID(), creature->GetLevel(),
            creature->GetMaxHealth(), creature->GetInstanceId());

    sDungeonMasterMgr->SetOwnedVisual(creature->GetGUID(), creature->GetInstanceId(),
        {creature->GetDisplayId(), fit.Scale, fit.CombatReach, search.MovementRadius, nativeWidth * fit.Scale * .5f});
    creature->SetObjectScale(fit.Scale);
    creature->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, nativeWidth * fit.Scale * .5f);
    creature->SetFloatValue(UNIT_FIELD_COMBATREACH, fit.CombatReach);
    return true;
}

bool GetGeneratedPursuitBody(Creature* creature, PursuitBody& body)
{
    Expedition::VisualScaleLimit visual;
    if (!creature || !sDungeonMasterMgr->GetOwnedVisual(creature->GetGUID(), creature->GetInstanceId(), visual)
        || visual.DisplayId != creature->GetDisplayId())
        return false;

    auto display = sCreatureDisplayInfoStore.LookupEntry(creature->GetDisplayId());
    auto model = display ? sCreatureModelDataStore.LookupEntry(display->ModelId) : nullptr;
    if (!model)
        return false;

    Expedition::ModelExtent bounds;
    if (auto found = VisualBounds.find(display->ModelId); found != VisualBounds.end())
        bounds = {found->second[0], found->second[1]};

    auto extent = Expedition::ModelExtentFromMetadata(model->CollisionHeight, model->CollisionWidth,
        model->Scale * display->scale, bounds);
    body = {extent.Height * creature->GetObjectScale(), extent.Width * creature->GetObjectScale() * .5f,
        creature->GetObjectScale()};
    return std::isfinite(body.Height) && body.Height > 0 && std::isfinite(body.HalfWidth)
        && body.HalfWidth > 0 && std::isfinite(body.Scale) && body.Scale > 0;
}

bool LimitGeneratedTravelScale(Creature* creature, float scale)
{
    Expedition::VisualScaleLimit visual;
    if (!creature || !std::isfinite(scale) || scale < .01f || scale > creature->GetObjectScale() + .00001f
        || !sDungeonMasterMgr->GetOwnedVisual(creature->GetGUID(), creature->GetInstanceId(), visual)
        || visual.DisplayId != creature->GetDisplayId() || visual.MaximumScale <= 0)
        return false;

    scale = std::min(scale, visual.MaximumScale);
    float factor = scale / visual.MaximumScale;
    visual.MaximumBoundingRadius *= factor;
    visual.MaximumReach = std::max(1.0f, visual.MaximumReach * factor);
    visual.MaximumScale = scale;
    sDungeonMasterMgr->SetOwnedVisual(creature->GetGUID(), creature->GetInstanceId(), visual);
    creature->SetObjectScale(scale);
    if (visual.MaximumBoundingRadius > 0)
        creature->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, visual.MaximumBoundingRadius);

    creature->SetFloatValue(UNIT_FIELD_COMBATREACH, visual.MaximumReach);
    return true;
}

void ReapplyOwnedVisual(Creature* creature)
{
    Expedition::VisualScaleLimit limit;
    if (!sDungeonMasterMgr->GetOwnedVisual(creature->GetGUID(), creature->GetInstanceId(), limit))
        return;

    if (float scale = limit.Apply(creature->GetDisplayId(), creature->GetObjectScale()); scale > 0)
    {
        if (creature->GetObjectScale() != scale)
            creature->SetObjectScale(scale);

        if (float radius = limit.BoundingRadius(creature->GetDisplayId(), scale); radius > 0)
            creature->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, radius);

        creature->SetFloatValue(UNIT_FIELD_COMBATREACH,
            std::clamp(creature->GetCombatReach(), 1.0f, limit.MaximumReach));
        return;
    }
    bool boss = false;
    if (Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId()))
        for (auto const& actor : session->SpawnedCreatures)
            if (actor.Guid == creature->GetGUID())
                boss = actor.IsBoss;

    if (!FitGeneratedCreature(creature, boss))
    {
        if (creature->GetDisplayId() != creature->GetNativeDisplayId())
            creature->SetDisplayId(creature->GetNativeDisplayId());
        else
            creature->DespawnOrUnsummon();
    }
}

static Expedition::EncounterContext BuildEncounterContext(Creature* creature, Session const& session)
{
    Expedition::EncounterContext context;
    context.RunSeed = session.Seed;
    context.RunId = session.RunId;
    context.RunMode = session.RunProfile.RunMode;
    context.Difficulty = session.RunProfile.Difficulty;
    context.Level = session.EffectiveLevel;
    context.Participants = session.RunSnapshot.Participants;
    Expedition::VisualScaleLimit visual;
    sDungeonMasterMgr->GetOwnedVisual(creature->GetGUID(), creature->GetInstanceId(), visual);
    context.RoomRadius = visual.MovementRadius;
    context.AvailableMechanics = session.MechanicCatalog;
    for (auto const& actor : session.SpawnedCreatures)
        if (actor.Guid == creature->GetGUID())
            context.EncounterId = actor.EncounterId;

    return context;
}

bool ValidateGeneratedEncounterPlan(Creature* creature, Session const& session)
{
    auto current = AvailableEncounterMechanics();
    for (auto mechanic : session.MechanicCatalog)
        if (std::find(current.begin(), current.end(), mechanic) == current.end())
            return false;

    return Expedition::GenerateEncounterPlan(BuildEncounterContext(creature, session), session.EncounterRules).IsValid();
}

CreatureAI* CreateGeneratedBossAI(Creature* creature, Session const& session)
{
    return CreatePhasedEncounterAI(creature, BuildEncounterContext(creature, session), session.EncounterRules);
}

CreatureAI* CreateExpeditionOverrideAI(Creature* creature)
{
    return IsExpeditionInstance(creature->GetInstanceId()) ? new PassiveAI(creature) : nullptr;
}

void LoadGeneratedModelBounds()
{
    VisualBounds.clear();
    std::ifstream file(sWorld->GetDataPath() + "dbc/CreatureModelData.dbc", std::ios::binary);
    std::array<uint32, 5> header{};
    if (!file.read(reinterpret_cast<char*>(header.data()), sizeof(header))
        || header[0] != 0x43424457 || header[2] != 28 || header[3] != 112 || header[1] > 100000)
    {
        LOG_ERROR("module", "DungeonMaster: Visual model bounds unavailable; collision bounds remain conservative");
        return;
    }
    for (uint32 i = 0; i < header[1]; ++i)
    {
        std::array<uint32, 28> record{};
        if (!file.read(reinterpret_cast<char*>(record.data()), sizeof(record)))
        {
            VisualBounds.clear();
            return;
        }
        auto extent = Expedition::OriginCenteredExtent({std::bit_cast<float>(record[17]),
            std::bit_cast<float>(record[18]), std::bit_cast<float>(record[19]),
            std::bit_cast<float>(record[20]), std::bit_cast<float>(record[21]), std::bit_cast<float>(record[22])});
        if (extent.Height > 0 && extent.Width > 0)
            VisualBounds.emplace(record[0], std::array<float, 2>{extent.Height, extent.Width});
    }
    LOG_INFO("module", "DungeonMaster: Loaded {} visual model bounds", VisualBounds.size());
}

void RegisterExpeditionRuntimeScripts()
{
    RegisterEncounterMechanicScripts();
    new ExpeditionMapScript();
    new ExpeditionCreatureScript();
    new ExpeditionGameObjectScript();
    RegisterSpellScript(spell_dm_fire_cannon);
}
}
