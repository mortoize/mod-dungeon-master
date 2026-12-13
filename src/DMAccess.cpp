/* mod-dungeon-master — account access, AGPL v3 */
#include "DMAccess.h"

#include <mutex>
#include <unordered_map>

#include "DMAccessPolicy.h"
#include "DMConfig.h"
#include "DMTypes.h"
#include "DungeonMasterMgr.h"
#include "FeatureAccessMgr.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "WorldSession.h"
#include "WorldSessionMgr.h"

namespace DungeonMaster::Access
{
static std::mutex EntryMutex;
static std::unordered_map<ObjectGuid, uint32> RejectedEntries;

static Participant Describe(Player* player, bool member, bool returnAllowed, bool sameGroup, bool entering)
{
    Participant result;
    if (!player || !player->GetSession())
        return result;

    WorldSession* session = player->GetSession();
    result.Human = session->GetSessionOrigin() == SessionOrigin::HumanClient;
    result.Online = !session->IsSocketClosed() && !session->IsLoggingOut() && (player->IsInWorld() || entering);
    result.Member = member;
    result.ReturnAllowed = returnAllowed;
    result.SameGroup = sameGroup;
    auto access = FeatureAccessMgr::Instance().Get(session->GetAccountId());
    result.Allowed = FeatureAccessMgr::Instance().IsReady(Permission) && access && access->HasAccess(Permission);
    return result;
}

bool HasCoverage(Player* player)
{
    if (!player)
        return false;

    std::vector<Participant> participants;
    if (Group* group = player->GetGroup())
    {
        for (auto* reference = group->GetFirstMember(); reference; reference = reference->next())
            participants.push_back(Describe(reference->GetSource(), true, true, true, false));
    }
    else
        participants.push_back(Describe(player, true, true, true, false));

    return HasCoverage(participants);
}

bool HasCoverage(Session const& session, Player* entering)
{
    std::vector<Participant> participants;
    for (auto const& member : session.Players)
    {
        Player* player = entering && entering->GetGUID() == member.PlayerGuid
                             ? entering
                             : ObjectAccessor::FindPlayer(member.PlayerGuid);
        Group* group = player ? player->GetGroup() : nullptr;
        bool sameGroup = session.OriginalGroupGuid ? group && group->GetGUID() == session.OriginalGroupGuid : !group;
        participants.push_back(Describe(player, true, member.ReturnAllowed, sameGroup, player == entering));
    }
    return HasCoverage(participants);
}

bool CanEnter(Session const& session, Player* player)
{
    if (!player || !player->GetSession())
        return false;

    auto* data = session.GetPlayerData(player->GetGUID());
    if (!data)
    {
        auto access = FeatureAccessMgr::Instance().Get(player->GetSession()->GetAccountId());
        return player->GetSession()->GetSessionOrigin() == SessionOrigin::HumanClient && access && access->Ready &&
               access->Security >= SEC_GAMEMASTER;
    }
    return data->ReturnAllowed && HasCoverage(session, player);
}

void CheckEntry(Player* player, uint32 instanceId)
{
    Session* run = sDungeonMasterMgr->GetSessionByInstance(instanceId);
    if (!run || CanEnter(*run, player))
        return;

    std::lock_guard<std::mutex> lock(EntryMutex);
    RejectedEntries[player->GetGUID()] = run->SessionId;
}

void Update()
{
    std::unordered_map<ObjectGuid, uint32> rejected;
    {
        std::lock_guard<std::mutex> lock(EntryMutex);
        rejected.swap(RejectedEntries);
    }
    for (auto const& [guid, sessionId] : rejected)
    {
        Player* player = ObjectAccessor::FindConnectedPlayer(guid);
        Session* session = sDungeonMasterMgr->GetSession(sessionId);
        if (!player || !session || player->GetInstanceId() != session->InstanceId || CanEnter(*session, player))
            continue;

        std::string error;
        bool fallback = !session->HasPlayer(guid);
        if (!fallback)
            fallback = !sDungeonMasterMgr->TeleportExpeditionPlayer(player, true, error);

        if (fallback)
            if (Player* current = ObjectAccessor::FindConnectedPlayer(guid))
                current->TeleportToEntryPoint();
    }
}

void Initialize()
{
    FeatureAccessMgr::Instance().RegisterCompanionExit(
        [](Player* player)
        {
            if (!player)
                return true;
            Session* run = sDungeonMasterMgr->GetSessionByPlayer(player->GetGUID());
            if (!run)
                return !player->IsBeingTeleported();
            if (player->IsBeingTeleported())
                return false;
            if (player->GetInstanceId() != run->InstanceId)
            {
                if (auto* data = run->GetPlayerData(player->GetGUID()))
                    data->ReturnAllowed = false;
                return true;
            }
            std::string error;
            sDungeonMasterMgr->LeaveExpedition(player, error);
            return false;
        });
    FeatureAccessMgr::Instance().Register(
        Permission, "DM.Use", sDMConfig->IsEnabled(),
        [](CommandExecutionContext const& actor)
        {
            WorldSession* session = sWorldSessionMgr->FindSession(actor.AccountId);
            Player* player = session ? session->GetPlayer() : nullptr;
            Session* run = player ? sDungeonMasterMgr->GetSessionByPlayer(player->GetGUID()) : nullptr;
            bool coverage = run ? HasCoverage(*run) : HasCoverage(player);
            return std::make_pair(std::string("\"groupCoverage\":") + (coverage ? "true" : "false"),
                                  std::string("DM group coverage: ") + (coverage ? "available" : "not available"));
        });
}
}  // namespace DungeonMaster::Access
