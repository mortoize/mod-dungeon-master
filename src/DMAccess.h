/* mod-dungeon-master — account access, AGPL v3 */
#ifndef DM_ACCESS_H
#define DM_ACCESS_H

#include "Define.h"
class Player;
namespace DungeonMaster
{
struct Session;
namespace Access
{
constexpr uint32 Permission = 100001;
void Initialize();
bool HasCoverage(Player* player);
bool HasCoverage(Session const& session, Player* entering = nullptr);
bool CanEnter(Session const& session, Player* entering);
void CheckEntry(Player* player, uint32 instanceId);
void Update();
}  // namespace Access
}  // namespace DungeonMaster
#endif
