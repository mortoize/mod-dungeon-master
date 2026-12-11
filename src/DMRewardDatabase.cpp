/* mod-dungeon-master — Module-owned prepared reward database, AGPL v3 */
#include "DMRewardDatabase.h"
#include "MySQLPreparedStatement.h"

namespace DungeonMaster
{
namespace
{
uint32 Index(RewardStatement id) { return MAX_CHARACTERDATABASE_STATEMENTS + uint32(id); }
class RewardConnection final : public CharacterDatabaseConnection
{
public:
    explicit RewardConnection(MySQLConnectionInfo& info) : CharacterDatabaseConnection(info) { }
    RewardConnection(ProducerConsumerQueue<SQLOperation*>* queue, MySQLConnectionInfo& info)
        : CharacterDatabaseConnection(queue, info) { }
    void DoPrepareStatements() override
    {
        // Item::SaveToDB and MailDraft append native character statements to the
        // same transaction. Keep their statement indexes on this connection.
        CharacterDatabaseConnection::DoPrepareStatements();
        m_stmts.resize(Index(RewardStatement::Count));
        auto prepare = [this](RewardStatement id, char const* sql)
        {
            PrepareStatement(Index(id), sql, CONNECTION_BOTH);
        };
        prepare(RewardStatement::Run, "INSERT IGNORE INTO dm_runs (run_id,parent_run_id,floor_epoch,map_id,instance_id,layout_id,mode,tier,effective_level,seed,started_at,blueprint) VALUES (?,?,?,?,?,?,?,?,?,?,?,?)");
        prepare(RewardStatement::Participant, "INSERT IGNORE INTO dm_run_participants (run_id,guid,start_level,start_ilvl,is_bot) VALUES (?,?,?,?,?)");
        prepare(RewardStatement::Actor, "INSERT IGNORE INTO dm_run_actor_plans (run_id,actor_id,encounter_id,entry,level,max_health,plan) VALUES (?,?,?,?,?,?,?)");
        prepare(RewardStatement::Result, "INSERT IGNORE INTO dm_run_results (run_id,profile_key,layout_id,clear_seconds,mob_kills,boss_kills,deaths) VALUES (?,?,?,?,?,?,?)");
        prepare(RewardStatement::EndRun, "UPDATE dm_runs SET state=?,ended_at=? WHERE run_id=?");
        prepare(RewardStatement::Encounter, "INSERT IGNORE INTO dm_run_encounters (run_id,encounter_id,actor_id,entry,defeated_at) VALUES (?,?,?,?,?)");
        prepare(RewardStatement::ResetRuns, "UPDATE dm_runs SET state='aborted-restart',ended_at=UNIX_TIMESTAMP() WHERE state='active'");
        prepare(RewardStatement::EnsureBudget, "INSERT INTO dm_reward_budgets (guid,item,earned_day_utc,amount) VALUES (?,?,?,0) ON DUPLICATE KEY UPDATE amount=amount");
        prepare(RewardStatement::Claim, "INSERT IGNORE INTO dm_reward_claims (run_id,event_id,guid,kind,item,amount,gold,earned_at,earned_day_utc,state) VALUES (?,?,?,?,?,?,?,?,?,?)");
        prepare(RewardStatement::CappedClaim, "INSERT IGNORE INTO dm_reward_claims (run_id,event_id,guid,kind,item,amount,gold,earned_at,earned_day_utc,state) SELECT ?,?,?,?,?,LEAST(?,GREATEST(0,CAST(? AS SIGNED)-CAST(amount AS SIGNED))),?,?,?,IF(amount>=?,1,0) FROM dm_reward_budgets WHERE guid=? AND item=? AND earned_day_utc=?");
        prepare(RewardStatement::SpendBudget, "UPDATE dm_reward_budgets SET amount=amount+(SELECT amount FROM dm_reward_claims WHERE run_id=? AND event_id=? AND guid=? AND kind=?) WHERE guid=? AND item=? AND earned_day_utc=? AND ROW_COUNT()=1");
        prepare(RewardStatement::Pending, "SELECT run_id,event_id,guid,kind,item,amount,gold FROM dm_reward_claims WHERE state=0 AND retry_after<=UNIX_TIMESTAMP() ORDER BY earned_at,run_id,event_id,guid LIMIT 64");
        prepare(RewardStatement::Delivered, "UPDATE dm_reward_claims SET state=1,delivered_at=UNIX_TIMESTAMP() WHERE run_id=? AND event_id=? AND guid=? AND kind=? AND state=0");
        prepare(RewardStatement::Retry, "UPDATE dm_reward_claims SET retry_after=UNIX_TIMESTAMP()+60,attempts=attempts+1,last_error=? WHERE run_id=? AND event_id=? AND guid=? AND kind=? AND state=0");
        prepare(RewardStatement::SeedBudgets, "INSERT INTO dm_reward_budgets (guid,item,earned_day_utc,amount) SELECT guid,item,earned_day_utc,SUM(amount) FROM dm_reward_claims WHERE kind=1 GROUP BY guid,item,earned_day_utc ON DUPLICATE KEY UPDATE amount=VALUES(amount)");
    }
};
}
CharacterDatabasePreparedStatement* RewardDatabasePool::Statement(RewardStatement id)
{
    uint32 index = Index(id);
    return new CharacterDatabasePreparedStatement(index, GetPreparedStatementParamCount(index));
}
MySQLConnection* RewardDatabasePool::CreateConnection(MySQLConnectionInfo& info)
{
    return new RewardConnection(info);
}
MySQLConnection* RewardDatabasePool::CreateAsyncConnection(ProducerConsumerQueue<SQLOperation*>* queue,
    MySQLConnectionInfo& info)
{
    return new RewardConnection(queue, info);
}
}
