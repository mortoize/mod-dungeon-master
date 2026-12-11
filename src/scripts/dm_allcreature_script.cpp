/*
 * mod-dungeon-master - dm_allcreature_script.cpp
 *
 * Keeps owned creature levels stable and quarantines unclaimed native summons
 * inside private generated runs, after their creation factory returns.
 *
 * Two independent mechanisms revert an assigned level:
 *
 *   1. Creature::SelectLevel() re-rolls urand(minlevel, maxlevel) from
 *      creature_template. It runs on the respawn path and from
 *      UpdateEntry(updateAI = true). OnBeforeCreatureSelectLevel lets the module
 *      supply the owned level instead.
 *
 *   2. Another module calling SetLevel() from its own update hook. mod-autobalance
 *      is the common case: it hooks OnPlayerLevelChanged, marks every creature on
 *      the map stale, and ResetCreatureIfNeeded() then calls
 *      SetLevel(UnmodifiedLevel) — the template value. This is why Dungeon Master
 *      mobs sprout a skull the moment a party member levels up.
 *
 * Case 2 is a plain SetLevel() from outside this module, so no core hook can
 * intercept it. The level is therefore re-asserted on this module's own update
 * tick, which makes the fix self-healing and independent of script registration
 * order — it behaves the same whether or not AutoBalance is present. Correcting
 * on the following tick is imperceptible in play.
 */

#include "Creature.h"
#include "DMConfig.h"
#include "DMExpeditionRuntime.h"
#include "DMEncounterAI.h"
#include "DungeonMasterMgr.h"
#include "GameObject.h"
#include "Log.h"
#include "Map.h"
#include "MapMgr.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "Player.h"
#include "PublicEncounterHazards.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"

using namespace DungeonMaster;

namespace
{
bool PlayerControlled(Creature* creature)
{
    return creature->GetCharmerOrOwnerPlayerOrPlayerItself()
        || (creature->IsSummon() && creature->ToTempSummon()->GetSummonerGUID().IsPlayer());
}

bool ReviewedEnvironment(Creature* creature)
{
    if (creature->GetEntry() == sDMConfig->GetNpcEntry()
        && sObjectMgr->GetScriptName(creature->GetScriptId()) == "npc_dungeon_master")
        return true;

    // These native floor hazards create a short-lived trigger and immediately
    // cast the fire aura. Retain the exact source GO script, never every trigger.
    if (!creature->IsTrigger() || !creature->IsSummon())
        return false;

    ObjectGuid summoner = creature->ToTempSummon()->GetSummonerGUID();
    GameObject* source = summoner.IsGameObject() ? creature->GetMap()->GetGameObject(summoner) : nullptr;
    if (!source)
        return false;

    std::string const& script = sObjectMgr->GetScriptName(source->GetScriptId());
    return script == "go_flames" || script == "go_heat";
}

void CheckDeferredSummon(uint32 mapId, uint32 instanceId, ObjectGuid guid)
{
    Map* map = sMapMgr->FindMap(mapId, instanceId);
    Creature* creature = map ? map->GetCreature(guid) : nullptr;
    if (!creature || !IsExpeditionInstance(instanceId))
        return;

    Session* session = sDungeonMasterMgr->GetSessionByInstance(instanceId);
    Expedition::DeferredSummon facts;
    facts.Map = mapId;
    facts.Instance = instanceId;
    facts.Private = true;
    facts.PlayerControlled = PlayerControlled(creature);
    if (session && Expedition::SameInstance(session->MapId, session->InstanceId, mapId, instanceId))
    {
        facts.Run = session->RunId;
        sDungeonMasterMgr->GetOwnedIdentity(guid, instanceId, facts.Identity);
        facts.VisualHelper = IsEncounterVisualHelper(guid.GetRawValue(), mapId, instanceId);
        facts.ReviewedEnvironment = ReviewedEnvironment(creature);
    }

    switch (Expedition::ClassifyDeferredSummon(facts))
    {
        case Expedition::SummonDisposition::External:
        case Expedition::SummonDisposition::Owned:
        case Expedition::SummonDisposition::Visual:
            return;
        case Expedition::SummonDisposition::Environment:
            if (sDungeonMasterMgr->RegisterEnvironmentCreature(creature, facts.Run))
                return; // Retain original faction, aura, spell budget and lifetime.
            break;
        case Expedition::SummonDisposition::Quarantine:
            break;
    }

    LOG_DEBUG("module", "DungeonMaster: quarantining unclaimed temporary entry {} guid {} in {}/{}",
        creature->GetEntry(), guid.GetRawValue(), mapId, instanceId);
    creature->SetReactState(REACT_PASSIVE);
    creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    creature->SetVisible(false);
    creature->SetLootRewardDisabled(true);
    PublicEncounter::RemoveCaster(mapId, instanceId, guid.GetRawValue());
    creature->AIM_Initialize(new PassiveAI(creature));
    // AI replacement and aura cleanup can invoke scripts; retain only the GUID
    // across each boundary. No Session/Player/Creature pointer is captured above.
    creature = map->GetCreature(guid);
    if (!creature)
        return;
    creature->CombatStop(true);
    creature = map->GetCreature(guid);
    if (!creature)
        return;
    creature->RemoveAllDynObjects();
    creature = map->GetCreature(guid);
    if (creature)
        creature->DespawnOrUnsummon(1ms);
}
}

class dm_allcreature_script : public AllCreatureScript
{
public:
    dm_allcreature_script() : AllCreatureScript("dm_allcreature_script") {}

    // Runs inside Creature::SelectLevel(), before the rolled level is applied.
    void OnBeforeCreatureSelectLevel(CreatureTemplate const* /*cinfo*/, Creature* creature, uint8& level) override
    {
        if (!creature || !DungeonMasterMgr::HasOwnedCreatures())
            return;

        uint8  owned   = 0;
        uint32 ownedHp = 0;
        if (sDungeonMasterMgr->GetOwnedCreature(creature->GetGUID(), creature->GetInstanceId(), owned, ownedHp) && owned)
            level = owned;
    }

    void OnCreatureAddWorld(Creature* creature) override
    {
        if (!creature || creature->GetSpawnId() || !creature->IsSummon())
            return;

        Map* map = creature->GetMap();
        if (!map || !IsExpeditionInstance(map->GetInstanceId()) || PlayerControlled(creature))
            return;

        // OnAddWorld precedes Scale/RegisterOwned and JustSummoned. Rechecking on
        // the map event queue lets our planned/probe/environment factories finish,
        // without granting unclaimed native combat summons a default add identity.
        uint32 mapId = map->GetId();
        uint32 instanceId = map->GetInstanceId();
        ObjectGuid guid = creature->GetGUID();
        map->Events.AddEventAtOffset([mapId, instanceId, guid]
        {
            CheckDeferredSummon(mapId, instanceId, guid);
        }, 1ms);
    }

    // Re-assert against silent external SetLevel() calls.
    void OnAllCreatureUpdate(Creature* creature, uint32 /*diff*/) override
    {
        if (!creature || !DungeonMasterMgr::HasOwnedCreatures())
            return;

        // Cheap gate: creatures are only ever owned inside instanced dungeons.
        Map* map = creature->GetMap();
        if (!map || !map->IsDungeon() || !map->GetInstanceId())
            return;

        uint8  owned   = 0;
        uint32 ownedHp = 0;
        if (!sDungeonMasterMgr->GetOwnedCreature(creature->GetGUID(), creature->GetInstanceId(), owned, ownedHp) || !owned)
            return;

        if (creature->GetLevel() != owned)
        {
            creature->SetLevel(owned);
            // Restore the owned health budget after an external level recalculation.
            if (ownedHp && creature->GetMaxHealth() != ownedHp)
            {
                uint32 cur = creature->GetHealth();
                creature->SetMaxHealth(ownedHp);
                creature->SetHealth(std::min(cur ? cur : ownedHp, ownedHp));
            }
        }
        ReapplyOwnedVisual(creature);
    }

    void OnCreatureRemoveWorld(Creature* creature) override
    {
        if (!creature || !DungeonMasterMgr::HasOwnedCreatures())
            return;

        sDungeonMasterMgr->ForgetOwnedCreature(creature->GetGUID(), creature->GetInstanceId());
    }
};

void AddSC_dm_allcreature_script()
{
    new dm_allcreature_script();
}
