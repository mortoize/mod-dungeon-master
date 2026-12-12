/* mod-dungeon-master — Validated generated-actor movement, AGPL v3 */
#ifndef DM_PURSUIT_RUNTIME_H
#define DM_PURSUIT_RUNTIME_H

#include "DMPursuitPolicy.h"

#include <memory>
#include <string>

class Creature;
class Unit;
struct Position;
namespace DungeonMaster
{
struct PursuitBody
{
    float Height = 0;
    float HalfWidth = 0;
    float Scale = 0;
};
bool GetGeneratedPursuitBody(Creature* creature, PursuitBody& body);
bool LimitGeneratedTravelScale(Creature* creature, float scale);
float GeneratedMechanicClearance(Creature* creature, Position const& destination, float maximum);

enum class PursuitAction { Idle, Paused, Moving, Melee, Blocked, ResetNoPath, LostRun };
class GeneratedPursuit
{
public:
    explicit GeneratedPursuit(Creature* creature);
    ~GeneratedPursuit();
    GeneratedPursuit(GeneratedPursuit const&) = delete;
    GeneratedPursuit& operator=(GeneratedPursuit const&) = delete;
    Unit* Acquire(Creature* creature);
    bool AllowsTarget(Creature* creature, Unit* target, bool acquisition) const;
    PursuitAction Update(Creature* creature, Unit* target, bool fixedTelegraph);
    void Reset(Creature* creature);
    void Stop(Creature* creature);
    void ReturnHome(Creature* creature, uint32_t evadeReason);
    void ReachedHome(Creature* creature);
    std::string Describe(Creature* creature) const;
private:
    struct State;
    std::shared_ptr<State> _state;
};
std::string DescribeGeneratedPursuit(Creature* creature);
}
#endif
