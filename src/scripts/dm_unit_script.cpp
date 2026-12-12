/*
 * mod-dungeon-master — dm_unit_script.cpp
 * Applies the shared generated-actor budget and bounded environment damage.
 * Participant pets use their enrolled owner's run and retain native pet scaling.
 */

#include "Creature.h"
#include "DMConfig.h"
#include "DMEncounterAI.h"
#include "DMExpeditionRuntime.h"
#include "DungeonMasterMgr.h"
#include "KillRewardPolicy.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"

using namespace DungeonMaster;

class dm_unit_script : public UnitScript
{
public:
    dm_unit_script() : UnitScript("dm_unit_script") {}

    void OnBeforeKillReward(Unit* victim, Unit*, KillRewardPolicy& policy) override
    {
        Creature* creature = victim ? victim->ToCreature() : nullptr;
        if (!creature)
            return;

        if (!IsExpeditionInstance(creature->GetInstanceId()))
            return;

        // The entire private generated scope is closed to native reward sources.
        // A temporary summon must not gain loot/credit while its deferred ownership
        // check is pending, or merely because no planned actor is currently loaded.
        policy.Experience = policy.Honor = policy.Reputation = policy.Credit = policy.Loot = policy.Bind = false;
        Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId());
        if (!session || !Expedition::SameInstance(session->MapId, session->InstanceId,
            creature->GetMapId(), creature->GetInstanceId()))
            return;

        Expedition::ActorIdentity identity;
        if (!sDungeonMasterMgr->GetOwnedIdentity(creature->GetGUID(), creature->GetInstanceId(), identity)
            || !Expedition::Owns(identity, session->RunId, creature->GetMapId(), creature->GetInstanceId()))
            return;

        for (auto const& actor : session->SpawnedCreatures)
            if (actor.Guid == creature->GetGUID()
                && Expedition::Owns(actor.Identity, session->RunId, creature->GetMapId(), creature->GetInstanceId()))
            {
                policy.Experience = !session->EndAfterLoot && !session->EndAfterRewards && Expedition::Rewardable(actor.Identity.Role);
                break;
            }
    }

    void OnDisplayIdChange(Unit* unit, uint32) override
    {
        if (unit && DungeonMasterMgr::HasOwnedCreatures())
            if (Creature* creature = unit->ToCreature())
                ReapplyOwnedVisual(creature);
    }

    void ModifyPeriodicDamageAurasTick(Unit* target, Unit* attacker, uint32& damage,
        SpellInfo const* spellInfo) override
    {
        // This core callback is shared with periodic heals. Healing must retain
        // its native owner/pet/proc budget and must not consume hazard allowance.
        if (!spellInfo || !spellInfo->IsPositive())
            ScaleDamage(target, attacker, damage, spellInfo);
    }

    void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spellInfo) override
    {
        if (damage <= 0) return;
        uint32 udmg = static_cast<uint32>(damage);
        ScaleDamage(target, attacker, udmg, spellInfo);
        damage = static_cast<int32>(udmg);
    }

    void ModifyMeleeDamage(Unit* target, Unit* attacker, uint32& damage) override
    {
        ScaleDamage(target, attacker, damage);
    }

    void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
    {
        damage = sDungeonMasterMgr->LimitSessionDamage(victim, attacker, damage, false, true);
    }

    void OnUnitDeath(Unit* unit, Unit* killer) override
    {
        if (!unit || (!sDMConfig->IsEnabled() && !DungeonMasterMgr::HasOwnedCreatures()))
            return;

        Creature* creature = unit->ToCreature();
        if (!creature)
            return;

        (void)killer;
        Session* session = sDungeonMasterMgr->GetSessionByInstance(creature->GetInstanceId());
        if (!session || !session->IsActive())
            return;

        if (!Expedition::SameInstance(session->MapId, session->InstanceId,
            creature->GetMapId(), creature->GetInstanceId()))
            return;

        sDungeonMasterMgr->HandleCreatureDeath(creature, session);
    }

private:
    void ScaleDamage(Unit* target, Unit* attacker, uint32& damage, SpellInfo const* spellInfo = nullptr)
    {
        if (!damage || !target)
            return;

        bool percentHealth = false;
        if (spellInfo)
            for (auto const& effect : spellInfo->GetEffects())
                if (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT)
                    percentHealth = true;

        damage = sDungeonMasterMgr->LimitSessionDamage(target, attacker, damage, percentHealth);
    }

};

void AddSC_dm_unit_script()
{
    new dm_unit_script();
}
