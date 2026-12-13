/*
 * mod-dungeon-master — dm_command_script.cpp
 * GM commands: .dm reload, .dm status, .dm list, .dm end, .dm clearcooldown
 */

#include "Chat.h"
#include "ChatCommand.h"
#include "Creature.h"
#include "DMConfig.h"
#include "DMEncounterAI.h"
#include "DMExpeditionRuntime.h"
#include "DMGearAssessment.h"
#include "DMPursuitRuntime.h"
#include "DungeonMasterMgr.h"
#include "DMAccess.h"
#include "FeatureAccessMgr.h"
#include "Group.h"
#include "Map.h"
#include "MapMgr.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "RoguelikeMgr.h"
#include "ScriptMgr.h"

#include <cstdio>

using namespace Acore::ChatCommands;
using namespace DungeonMaster;

class dm_command_script : public CommandScript
{
public:
    dm_command_script() : CommandScript("dm_command_script") {}

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable dmTable =
        {
            { "access",        HandleAccess,        SEC_PLAYER,         Console::Yes },
            { "rogue",         HandleRogue,         SEC_ADMINISTRATOR,  Console::Yes },
            { "start",         HandleStart,         SEC_ADMINISTRATOR,  Console::Yes },
            { "travel",        HandleTravel,        SEC_ADMINISTRATOR,  Console::Yes },
            { "gear",          HandleGear,          SEC_GAMEMASTER,     Console::Yes },
            { "inspect",       HandleInspect,       SEC_GAMEMASTER,     Console::Yes },
            { "in",            HandleIn,            SEC_PLAYER,         Console::No  },
            { "out",           HandleOut,           SEC_PLAYER,         Console::No  },
            { "leave",         HandleLeave,         SEC_PLAYER,         Console::No  },
            { "reload",        HandleReload,        SEC_ADMINISTRATOR,  Console::Yes },
            { "status",        HandleStatus,        SEC_GAMEMASTER,     Console::Yes },
            { "list",          HandleList,           SEC_GAMEMASTER,     Console::Yes },
            { "end",           HandleEnd,            SEC_ADMINISTRATOR,  Console::Yes  },
            { "clearcooldown", HandleClearCD,        SEC_GAMEMASTER,     Console::No  },
        };
        static ChatCommandTable root = { { "dm", dmTable } };
        return root;
    }

    static bool HandleAccess(ChatHandler* handler, char const* args)
    {
        return FeatureAccessMgr::Instance().HandleCommand(handler, Access::Permission, args);
    }

    static bool HandleRogue(ChatHandler* handler, std::string const& name, uint32 difficulty, uint32 theme)
    {
        Player* player = ObjectAccessor::FindPlayerByName(name);
        if (!player || !sRoguelikeMgr->StartRun(player, difficulty, theme, true))
        {
            handler->SendErrorMessage("Could not start the roguelike run. Entry, roster and private-instance rules still apply.");
            return false;
        }
        handler->PSendSysMessage("Roguelike run started for {}.", name);
        return true;
    }

    static bool HandleStart(ChatHandler* handler, std::string const& name, uint32 mode, uint32 tier)
    {
        if (mode > 2 || tier > 2)
        {
            handler->SendErrorMessage("Usage: .dm start <player> <mode 0/1/2> <difficulty 0/1/2>");
            return false;
        }
        Player* player = ObjectAccessor::FindPlayerByName(name);
        std::string error;
        Session* session = sDungeonMasterMgr->CreateExpedition(player, Expedition::Mode(mode),
                                                               Expedition::Tier(tier), error);
        if (!session)
        {
            handler->SendErrorMessage("{}", error);
            return false;
        }
        handler->PSendSysMessage("Expedition {} started for {}.", session->SessionId, name);
        return true;
    }

    static bool HandleTravel(ChatHandler* handler, std::string const& name, std::string const& direction)
    {
        if (direction != "in" && direction != "out")
        {
            handler->SendErrorMessage("Usage: .dm travel <player> in|out");
            return false;
        }

        std::string error;
        bool result = sDungeonMasterMgr->TeleportExpeditionPlayer(ObjectAccessor::FindPlayerByName(name),
                                                                  direction == "out", error);
        if (!result)
            handler->SendErrorMessage("{}", error);

        return result;
    }

    static bool HandleGear(ChatHandler* handler, std::string const& name)
    {
        Player* player = ObjectAccessor::FindPlayerByName(name);
        if (!player)
        {
            handler->SendErrorMessage("The character must be online to assess equipped gear.");
            return false;
        }
        auto gear = Gear::AssessPlayerGear(player);
        if (!gear.Valid)
        {
            handler->SendErrorMessage("Equipment assessment failed: {}", gear.Failure);
            return false;
        }
        handler->PSendSysMessage("{}: level={} class={} tree={} role={} iLvl={:.2f} readiness={:.2f} "
            "offense={:.4f} durability={:.4f} expectedSlots={} equippedSlots={} fingerprint={}",
            player->GetName(), gear.Level, gear.Class, gear.PrimaryTree, uint8(gear.CombatRole),
            gear.RawAverageItemLevel, gear.Readiness, gear.OffensivePower, gear.DurabilityPower,
            gear.ExpectedSlots, gear.EquippedSlots, gear.Fingerprint);
        return true;
    }

    static bool HandleInspect(ChatHandler* handler, uint32 id)
    {
        Session* session = sDungeonMasterMgr->GetSession(id);
        if (!session)
            return false;

        handler->PSendSysMessage("Run {}: seed={} map={} instance={} mode={} tier={} "
            "level={} ilvl={:.1f} mobs={} bosses={} loot={}-{}",
            id, session->Seed, session->MapId, session->InstanceId, uint32(session->RunProfile.RunMode),
            uint32(session->RunProfile.Difficulty), session->EffectiveLevel, session->RunSnapshot.AverageItemLevel,
            session->TotalMobs, session->TotalBosses, session->LootLimits.Minimum, session->LootLimits.Maximum);
        auto const& scale = session->Scaling;
        handler->PSendSysMessage("Scaling v{} epoch={}: ready={} groupReadiness={:.1f} minimum={:.1f} "
            "offense={:.3f} durability={:.3f} HPgear={:.3f} damageGear={:.3f} HPbudget={:.3f} damageBudget={:.3f}",
            scale.Version, scale.Epoch, scale.Valid, scale.AverageReadiness, scale.MinimumReadiness,
            scale.OffensivePower, scale.DurabilityPower, scale.HealthGear, scale.DamageGear,
            scale.Health, scale.Damage);
        handler->PSendSysMessage("Acquisition={}yd; pursuit retains reachable targets; no-path grace={}ms; "
            "entry readiness average={:.1f}/member={:.1f}; adaptive loot={}",
            session->Rules.Pursuit.AcquisitionRadius, session->Rules.Pursuit.NoPathGraceMs,
            session->RunProfile.Entry.MinAverageReadiness, session->RunProfile.Entry.MinMemberReadiness,
            session->RunProfile.AdaptiveLoot);
        if (Map* map = sMapMgr->FindMap(session->MapId, session->InstanceId))
            for (auto const& actor : session->SpawnedCreatures)
                if (actor.IsBoss)
                {
                    handler->PSendSysMessage("Encounter {} actor {}: lifecycle={} entry={} reward={}+{} emblem {}",
                        actor.EncounterId, actor.Identity.Actor, uint32(actor.Life), actor.Entry,
                        session->Rules.Emblems.PerBoss, session->Rules.Emblems.Completion, session->Rules.Emblems.Item);
                    if (Creature* creature = map->GetCreature(actor.Guid))
                    {
                        handler->PSendSysMessage("Boss {}: level={} attackMs={} armor={} guid={} "
                            "faction={} react={} combat={} "
                            "health={}/{} scale={:.3f} collision={:.2f}x{:.2f} "
                            "damage={:.1f}-{:.1f} pos={:.2f},{:.2f},{:.2f},{:.2f}",
                            creature->GetEntry(), creature->GetLevel(), creature->GetAttackTime(BASE_ATTACK),
                            creature->GetArmor(), creature->GetGUID().GetRawValue(), creature->GetFaction(),
                            uint32(creature->GetReactState()), creature->IsInCombat() ? 1 : 0,
                            creature->GetHealth(), creature->GetMaxHealth(),
                            creature->GetObjectScale(),
                            creature->GetCollisionWidth(), creature->GetCollisionHeight(),
                            creature->GetFloatValue(UNIT_FIELD_MINDAMAGE),
                            creature->GetFloatValue(UNIT_FIELD_MAXDAMAGE), creature->GetPositionX(),
                            creature->GetPositionY(), creature->GetPositionZ(), creature->GetOrientation());
                        handler->SendSysMessage(DescribePhasedEncounter(creature));
                        handler->SendSysMessage(DescribeGeneratedPursuit(creature));
                    }
                }

        uint32 loadedAlive = 0, hostile = 0, aggressive = 0, gated = 0, anomalies = 0, samples = 0;
        if (Map* map = sMapMgr->FindMap(session->MapId, session->InstanceId))
            for (auto const& actor : session->SpawnedCreatures)
            {
                if (!actor.Guid || !Expedition::Owns(actor.Identity, session->RunId, session->MapId, session->InstanceId))
                    continue;

                Creature* creature = map->GetCreature(actor.Guid);
                if (!creature || !creature->IsAlive())
                    continue;

                ++loadedAlive;
                bool factionValid = creature->GetFaction() == 14;
                bool aggressiveValid = creature->GetReactState() == REACT_AGGRESSIVE;
                bool locked = actor.IsBoss && !CanActivateGeneratedEncounter(creature, actor.EncounterId);
                hostile += factionValid;
                aggressive += aggressiveValid;
                gated += locked;
                anomalies += !factionValid || (!aggressiveValid && !locked);
                if (!actor.IsBoss && samples < 3)
                {
                    ++samples;
                    handler->PSendSysMessage("Trash sample: guid={} entry={} faction={} react={} combat={}",
                        creature->GetGUID().GetRawValue(), creature->GetEntry(), creature->GetFaction(),
                        uint32(creature->GetReactState()), creature->IsInCombat() ? 1 : 0);
                    handler->SendSysMessage(DescribeGeneratedPursuit(creature));
                }
            }
        handler->PSendSysMessage("Loaded alive planned actors: {} hostile14={} aggressive={} gatedBosses={} anomalies={}; pendingRewardEvents={}",
            loadedAlive, hostile, aggressive, gated, anomalies, session->PendingRewardEvents);
        handler->SendSysMessage(sDungeonMasterMgr->GetSessionStatusString(session));
        return true;
    }

    static bool Teleport(ChatHandler* handler, bool out)
    {
        std::string error;
        bool result = sDungeonMasterMgr->TeleportExpeditionPlayer(handler->GetPlayer(), out, error);
        if (!result)
            handler->SendErrorMessage("{}", error);

        return result;
    }
    static bool HandleIn(ChatHandler* handler) { return Teleport(handler, false); }
    static bool HandleOut(ChatHandler* handler) { return Teleport(handler, true); }
    static bool HandleLeave(ChatHandler* handler)
    {
        std::string error;
        bool result = sDungeonMasterMgr->LeaveExpedition(handler->GetPlayer(), error);
        if (!result)
            handler->SendErrorMessage("{}", error);

        return result;
    }

    static bool HandleReload(ChatHandler* h)
    {
        sDMConfig->LoadConfig(true);
        LoadExpeditionSettings();
        h->SendSysMessage("DungeonMaster: Configuration reloaded.");
        return true;
    }

    static bool HandleStatus(ChatHandler* h)
    {
        char buf[256];
        h->SendSysMessage("=== Dungeon Master Status ===");
        snprintf(buf, sizeof(buf), "Enabled: %s", sDMConfig->IsEnabled() ? "Yes" : "No");
        h->SendSysMessage(buf);
        snprintf(buf, sizeof(buf), "Active: %u / %u",
            sDungeonMasterMgr->GetActiveSessionCount(), sDMConfig->GetMaxConcurrentRuns());
        h->SendSysMessage(buf);
        snprintf(buf, sizeof(buf), "Level Band: +/-%u", sDMConfig->GetLevelBand());
        h->SendSysMessage(buf);
        snprintf(buf, sizeof(buf), "Difficulties: %u  Themes: %u  Dungeons: %u",
            uint32(sDMConfig->GetDifficulties().size()),
            uint32(sDMConfig->GetThemes().size()),
            uint32(sDMConfig->GetDungeons().size()));
        h->SendSysMessage(buf);
        return true;
    }

    static bool HandleList(ChatHandler* h)
    {
        uint32 n = sDungeonMasterMgr->GetActiveSessionCount();
        char buf[128];
        snprintf(buf, sizeof(buf), "Active DM sessions: %u", n);
        h->SendSysMessage(buf);
        return true;
    }

    static bool HandleEnd(ChatHandler* h, Optional<uint32> sessionId)
    {
        char buf[128];
        if (sessionId)
        {
            Session* s = sDungeonMasterMgr->GetSession(*sessionId);
            if (!s) { snprintf(buf, sizeof(buf), "Session %u not found.", *sessionId); h->SendSysMessage(buf); return false; }
            sDungeonMasterMgr->EndSession(*sessionId, false);
            snprintf(buf, sizeof(buf), sDungeonMasterMgr->GetSession(*sessionId)
                ? "Session %u end requested; waiting for reward confirmation or loot rolls."
                : "Session %u ended.", *sessionId);
            h->SendSysMessage(buf);
        }
        else
        {
            // Try the invoker's own session first
            Player* invoker = h->GetSession() ? h->GetSession()->GetPlayer() : nullptr;
            Session* s = invoker ? sDungeonMasterMgr->GetSessionByPlayer(invoker->GetGUID()) : nullptr;

            // Fall back to selected player's session
            if (!s && h->GetSession())
            {
                Player* t = h->getSelectedPlayer();
                s = t ? sDungeonMasterMgr->GetSessionByPlayer(t->GetGUID()) : nullptr;
            }

            if (!s) { h->SendSysMessage("Not in a DM session. Select a player or provide session ID."); return false; }
            uint32 id = s->SessionId;
            sDungeonMasterMgr->EndSession(id, false);
            snprintf(buf, sizeof(buf), sDungeonMasterMgr->GetSession(id)
                ? "Session %u end requested; waiting for reward confirmation or loot rolls."
                : "Session %u ended; available participants returned.", id);
            h->SendSysMessage(buf);
        }
        return true;
    }

    static bool HandleClearCD(ChatHandler* h)
    {
        Player* invoker = h->GetSession() ? h->GetSession()->GetPlayer() : nullptr;
        if (!invoker) { h->SendSysMessage("In-game only."); return false; }

        // If invoker is in a group, clear cooldown for ALL group members
        Group* g = invoker->GetGroup();
        if (g)
        {
            uint32 cleared = 0;
            for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
            {
                Player* member = ref->GetSource();
                if (member)
                {
                    sDungeonMasterMgr->ClearCooldown(member->GetGUID());
                    ++cleared;
                }
            }
            char buf[128];
            snprintf(buf, sizeof(buf), "Cooldown cleared for %u group member(s).", cleared);
            h->SendSysMessage(buf);
        }
        else
        {
            // Solo — clear for self or selected player
            Player* t = h->getSelectedPlayer();
            if (!t) t = invoker;
            sDungeonMasterMgr->ClearCooldown(t->GetGUID());
            char buf[128];
            snprintf(buf, sizeof(buf), "Cooldown cleared for %s.", t->GetName().c_str());
            h->SendSysMessage(buf);
        }
        return true;
    }
};

void AddSC_dm_command_script()
{
    new dm_command_script();
}
