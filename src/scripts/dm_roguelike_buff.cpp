/* mod-dungeon-master — Private capped progression aura, AGPL v3 */
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

class spell_dm_roguelike_resolve : public AuraScript
{
    PrepareAuraScript(spell_dm_roguelike_resolve);
    void CalculateAmount(AuraEffect const*, int32& amount, bool&)
    {
        // Only the module casts this private self-aura. Run ownership and map scope are
        // enforced by RoguelikeMgr, including the brief interval between private floors.
        Unit* owner = GetUnitOwner();
        if (!owner->IsPlayer() || GetCasterGUID() != owner->GetGUID())
            amount = 0;
    }
    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dm_roguelike_resolve::CalculateAmount,
            EFFECT_0, SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE);
    }
};
void AddSC_dm_roguelike_buff()
{
    RegisterSpellScript(spell_dm_roguelike_resolve);
}
