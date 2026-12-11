/* mod-dungeon-master — Module-owned prepared reward database, AGPL v3 */
#ifndef DM_REWARD_DATABASE_H
#define DM_REWARD_DATABASE_H

#include "DatabaseEnv.h"
#include "ModuleDatabasePool.h"

namespace DungeonMaster
{
enum class RewardStatement : uint32
{
    Run, Participant, Actor, Result, EndRun, Encounter, ResetRuns,
    EnsureBudget, Claim, CappedClaim, SpendBudget, Pending, Delivered, Retry, SeedBudgets, Count
};
class RewardDatabasePool final : public ModuleDatabasePool
{
public:
    CharacterDatabasePreparedStatement* Statement(RewardStatement id);
protected:
    MySQLConnection* CreateConnection(MySQLConnectionInfo& info) override;
    MySQLConnection* CreateAsyncConnection(ProducerConsumerQueue<SQLOperation*>* queue,
        MySQLConnectionInfo& info) override;
};
}
#endif
