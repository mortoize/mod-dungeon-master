/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef DM_PIT_ENVIRONMENT_POLICY_H
#define DM_PIT_ENVIRONMENT_POLICY_H

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace DungeonMaster::Expedition
{
// Native mechanism/data: AzerothCore pit_of_saron.cpp, npc_pos_icicle_trigger and
// npc_pos_collapsing_icicle; world.areatrigger 5580/5633 and Spell.dbc 69424/69426.
inline constexpr uint32_t PitMapId = 658;
inline constexpr uint32_t PitStalkerEntry = 36848;
inline constexpr uint32_t PitIcicleEntry = 36847;
inline constexpr uint32_t PitTunnelEntranceTrigger = 5580;
inline constexpr uint32_t PitTunnelExitTrigger = 5633;
inline constexpr uint32_t PitIcicleWarningMs = 2500;
inline constexpr uint32_t PitIcicleLifetimeMs = 8000;
inline constexpr float PitIcicleNativeRadius = 7.0f;

struct PitEnvironmentScope
{
    uint64_t Run = 0;
    uint32_t Map = 0;
    uint32_t Instance = 0;

    bool operator==(PitEnvironmentScope const&) const = default;
};

inline bool SamePitEnvironment(PitEnvironmentScope const& expected, PitEnvironmentScope const& actual)
{
    return expected.Run && expected.Map == PitMapId && expected.Instance && expected == actual;
}

inline bool CanBindPitHelper(PitEnvironmentScope const& expected, PitEnvironmentScope const& actual,
    bool generatedInstance, uint32_t entry, bool databaseSpawn, bool playerOwned, bool ownedStalkerSummoner)
{
    if (!generatedInstance || !SamePitEnvironment(expected, actual) || playerOwned)
        return false;

    return (entry == PitStalkerEntry && databaseSpawn)
        || (entry == PitIcicleEntry && !databaseSpawn && ownedStalkerSummoner);
}

enum class PitTunnelStage : uint8_t { Dormant, Active, Finished };

struct PitTunnelObservation
{
    bool GeneratedInstance = false;
    bool RunActive = false;
    bool GarfrostDone = false;
    bool IckDone = false;
    bool TyrannusDone = false;
    bool ParticipantAtEntrance = false;
    bool ParticipantAtExit = false;
    bool ParticipantPresent = false;
};

inline PitTunnelStage AdvancePitTunnel(PitTunnelStage stage, PitEnvironmentScope const& expected,
    PitEnvironmentScope const& actual, PitTunnelObservation const& observed)
{
    if (!observed.GeneratedInstance || !observed.RunActive || !SamePitEnvironment(expected, actual)
        || observed.TyrannusDone || stage == PitTunnelStage::Finished)
        return PitTunnelStage::Finished;

    if (stage == PitTunnelStage::Active && observed.ParticipantAtExit)
        return PitTunnelStage::Finished;

    if (stage == PitTunnelStage::Dormant && observed.GarfrostDone && observed.IckDone
        && observed.ParticipantPresent && observed.ParticipantAtEntrance)
        return PitTunnelStage::Active;

    return stage;
}

inline bool CanRunPitHazard(PitTunnelStage stage, PitEnvironmentScope const& expected,
    PitEnvironmentScope const& actual, PitTunnelObservation const& observed, bool registeredHelper)
{
    return registeredHelper && stage == PitTunnelStage::Active && SamePitEnvironment(expected, actual)
        && observed.GeneratedInstance && observed.RunActive && observed.ParticipantPresent && !observed.TyrannusDone;
}

inline float PitIcicleWarningRadius(float largestParticipantReach)
{
    // Include the actual participating players' hitboxes. Playerbots adds its own
    // movement margin when consuming this already visible circular warning.
    float reach = std::isfinite(largestParticipantReach) ? std::max(1.5f, largestParticipantReach) : 1.5f;
    return PitIcicleNativeRadius + reach;
}
}

#endif
