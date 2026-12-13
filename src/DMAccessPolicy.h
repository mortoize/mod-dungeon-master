/* mod-dungeon-master — account access policy, AGPL v3 */
#ifndef DM_ACCESS_POLICY_H
#define DM_ACCESS_POLICY_H

#include <vector>

namespace DungeonMaster::Access
{
struct Participant
{
    bool Human = false;
    bool Online = false;
    bool Member = false;
    bool ReturnAllowed = false;
    bool SameGroup = false;
    bool Allowed = false;
};

inline bool HasCoverage(std::vector<Participant> const& participants)
{
    for (auto const& participant : participants)
        if (participant.Human && participant.Online && participant.Member && participant.ReturnAllowed &&
            participant.SameGroup && participant.Allowed)
            return true;

    return false;
}
}  // namespace DungeonMaster::Access

#endif
