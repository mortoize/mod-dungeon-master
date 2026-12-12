/* mod-dungeon-master — Run-scoped pursuit rules, AGPL v3 */
#include "DMPursuitPolicy.h"

#include <algorithm>
#include <cmath>

namespace DungeonMaster::Expedition
{
bool ValidPursuitSettings(PursuitSettings const& s)
{
    return std::isfinite(s.AcquisitionRadius) && s.AcquisitionRadius > 0 && s.AcquisitionRadius <= 60
        && s.ScanIntervalMs >= 100 && s.ScanIntervalMs <= 10000
        && s.RepathIntervalMs >= 100 && s.RepathIntervalMs <= 1000
        && s.NoPathGraceMs >= 1000 && s.NoPathGraceMs <= 60000
        && std::isfinite(s.SegmentLength) && s.SegmentLength >= .5f && s.SegmentLength <= 10
        && std::isfinite(s.SampleSpacing) && s.SampleSpacing >= .1f && s.SampleSpacing <= .5f
        && std::isfinite(s.ClearanceMargin) && s.ClearanceMargin >= .05f && s.ClearanceMargin <= .5f
        && std::isfinite(s.MinimumTravelScale) && s.MinimumTravelScale >= .01f && s.MinimumTravelScale <= 2
        && std::isfinite(s.MinimumBodyHeight) && s.MinimumBodyHeight >= .5f && s.MinimumBodyHeight <= 5;
}

bool CanRetainPursuitTarget(PursuitTargetFacts const& f)
{
    return f.OwnedActiveRun && f.SameMapInstance && f.ParticipantOrControlled && f.Alive
        && f.Attackable && f.Detectable && f.SamePhase && !f.GameMaster;
}

bool CanAcquirePursuitTarget(PursuitTargetFacts const& f, PursuitSettings const& s)
{
    return ValidPursuitSettings(s) && CanRetainPursuitTarget(f) && f.LineOfSight
        && std::isfinite(f.Distance) && f.Distance >= 0 && f.Distance <= s.AcquisitionRadius;
}

bool PausePursuitForCast(bool fixedTelegraph, bool actualCastPreventsMovement)
{
    return fixedTelegraph || actualCastPreventsMovement;
}

float FitMechanicRadius(float requestedRadius, float availableRadius, float escapeMargin)
{
    if (!std::isfinite(requestedRadius) || !std::isfinite(availableRadius) || !std::isfinite(escapeMargin)
        || requestedRadius < 2 || escapeMargin < 2 || availableRadius < 2 + escapeMargin)
        return 0;

    return std::min(requestedRadius, availableRadius - escapeMargin);
}

TravelScaleDecision FitTravelBody(float height, float halfWidth, float currentScale,
    std::vector<PursuitClearance> const& samples, PursuitSettings const& s)
{
    if (!ValidPursuitSettings(s) || !std::isfinite(height) || height <= 0
        || !std::isfinite(halfWidth) || halfWidth <= 0 || !std::isfinite(currentScale)
        || currentScale <= 0 || samples.empty())
        return {0, "missing body or measured route"};

    float factor = 1;
    for (auto const& sample : samples)
    {
        if (!sample.ValidFloor || !std::isfinite(sample.FloorError) || std::abs(sample.FloorError) > 2
            || !std::isfinite(sample.Height) || !std::isfinite(sample.HalfWidth)
            || sample.Height <= s.ClearanceMargin || sample.HalfWidth <= s.ClearanceMargin)
            return {0, "invalid floor or blocked route clearance"};

        factor = std::min({factor, (sample.Height - s.ClearanceMargin) / height,
            (sample.HalfWidth - s.ClearanceMargin) / halfWidth});
    }
    float scale = currentScale * factor;
    // Naturally tiny source models remain usable. A configured shrink floor must
    // never turn an already smaller, unchanged actor into a permanent no-path reset.
    if (scale + .00001f < std::min(currentScale, s.MinimumTravelScale)
        || height * factor + .00001f < std::min(height, s.MinimumBodyHeight))
        return {0, "route would require an unusably small body"};

    return {std::min(scale, currentScale), factor < 1 ? "travel shrink" : "body fits route"};
}

void PursuitFailureWindow::Observe(bool reachable, uint64_t now)
{
    if (reachable)
        Reset();
    else if (!_blocked)
    {
        _blocked = true;
        _since = now;
    }
    else if (_paused)
    {
        if (now >= _pausedAt)
            _excluded += now - _pausedAt;

        _paused = false;
    }
}

void PursuitFailureWindow::Pause(uint64_t now)
{
    if (_blocked && !_paused)
    {
        _paused = true;
        _pausedAt = now;
    }
}

void PursuitFailureWindow::Reset()
{
    _blocked = false;
    _paused = false;
    _since = 0;
    _pausedAt = 0;
    _excluded = 0;
}

bool PursuitFailureWindow::Expired(uint64_t now, uint32_t graceMs) const
{
    return _blocked && !_paused && now >= _since && now - _since >= _excluded
        && now - _since - _excluded >= graceMs;
}
}
