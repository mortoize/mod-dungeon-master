/* mod-dungeon-master — Run-scoped pursuit rules, AGPL v3 */
#ifndef DM_PURSUIT_POLICY_H
#define DM_PURSUIT_POLICY_H

#include <cstdint>
#include <string>
#include <vector>

namespace DungeonMaster::Expedition
{
struct PursuitSettings
{
    float AcquisitionRadius = 30.0f;
    uint32_t ScanIntervalMs = 1000;
    uint32_t RepathIntervalMs = 400;
    uint32_t NoPathGraceMs = 10000;
    float SegmentLength = 4.0f;
    float SampleSpacing = .4f;
    float ClearanceMargin = .15f;
    float MinimumTravelScale = .05f;
    float MinimumBodyHeight = .75f;
};

struct PursuitTargetFacts
{
    bool OwnedActiveRun = false;
    bool SameMapInstance = false;
    bool ParticipantOrControlled = false;
    bool Alive = false;
    bool Attackable = false;
    bool Detectable = false;
    bool SamePhase = false;
    bool GameMaster = false;
    bool LineOfSight = false;
    float Distance = 0;
};

bool ValidPursuitSettings(PursuitSettings const& settings);
bool CanAcquirePursuitTarget(PursuitTargetFacts const& facts, PursuitSettings const& settings);
bool CanRetainPursuitTarget(PursuitTargetFacts const& facts);
bool PausePursuitForCast(bool fixedTelegraph, bool actualCastPreventsMovement);
float FitMechanicRadius(float requestedRadius, float availableRadius, float escapeMargin = 2.5f);

struct PursuitClearance
{
    float Height = 0;
    float HalfWidth = 0;
    float FloorError = 0;
    bool ValidFloor = false;
};

struct TravelScaleDecision
{
    float Scale = 0;
    std::string Reason;
    bool Fits() const { return Scale > 0; }
};

TravelScaleDecision FitTravelBody(float height, float halfWidth, float currentScale,
    std::vector<PursuitClearance> const& samples, PursuitSettings const& settings);

class PursuitFailureWindow
{
public:
    void Observe(bool reachable, uint64_t now);
    void Pause(uint64_t now);
    void Reset();
    bool Expired(uint64_t now, uint32_t graceMs) const;
    bool Blocked() const { return _blocked; }
    bool Paused() const { return _paused; }
private:
    uint64_t _since = 0;
    uint64_t _pausedAt = 0;
    uint64_t _excluded = 0;
    bool _blocked = false;
    bool _paused = false;
};
}
#endif
