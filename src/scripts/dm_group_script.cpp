/* mod-dungeon-master — Permanent original-roster membership events, AGPL v3 */
#include "DungeonMasterMgr.h"
#include "Group.h"
#include "ScriptMgr.h"

class dm_group_script : public GroupScript
{
public:
    dm_group_script() : GroupScript("dm_group_script", {GROUPHOOK_ON_REMOVE_MEMBER, GROUPHOOK_ON_DISBAND,
        GROUPHOOK_ON_CHANGE_LEADER}) { }
    void OnRemoveMember(Group* group, ObjectGuid member, RemoveMethod, ObjectGuid, char const*) override
    {
        sDungeonMasterMgr->OnOriginalGroupMemberRemoved(group->GetGUID(), member);
    }
    void OnDisband(Group* group) override
    {
        for (auto const& member : group->GetMemberSlots())
            sDungeonMasterMgr->OnOriginalGroupMemberRemoved(group->GetGUID(), member.guid);
    }
    void OnChangeLeader(Group* group, ObjectGuid leader, ObjectGuid) override
    {
        sDungeonMasterMgr->OnOriginalGroupLeaderChanged(group->GetGUID(), leader);
    }
};
void AddSC_dm_group_script()
{
    new dm_group_script();
}
