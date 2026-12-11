/* mod-dungeon-master — Source-backed environment devices, AGPL v3.
 * Native mechanism/data: AzerothCore AUTHORS, GPL-2.0-or-later; see implementation sources. */
#ifndef DM_ENVIRONMENT_DIRECTOR_H
#define DM_ENVIRONMENT_DIRECTOR_H

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace DungeonMaster::Expedition
{
enum class DeviceState : uint8_t { Active = 0, Ready = 1, Alternative = 2 };
std::optional<DeviceState> SpecialDeviceState(uint32_t map, uint32_t entry, bool open,
    std::function<bool(uint32_t)> const& interactionComplete, bool gundrakLowered);
bool IsGundrakBridgeDevice(uint32_t map, uint32_t entry);
bool PreserveEnvironmentAI(uint32_t map, uint32_t entry);
bool IsNativeExpeditionPortal(uint32_t map, uint32_t entry);
bool AllowsNativePortalUse(uint32_t map, uint32_t entry, bool unlocked, bool inCombat);

struct EnvironmentSpawn
{
    uint32_t Entry;
    float X;
    float Y;
    float Z;
    float O;
};
std::vector<EnvironmentSpawn> const& RazorfenGongWave(uint8_t wave);
enum class GongAction : uint8_t { Denied, FirstWave, SecondWave, Guardian };
class RazorfenGongDirector
{
public:
    GongAction Activate(bool inCombat);
    void ActorDied(uint8_t wave);
    void Reset();
    uint8_t Wave() const { return _wave; }
    uint32_t Remaining() const { return _remaining; }
    bool GuardianReleased() const { return _guardian; }
private:
    uint8_t _wave = 0;
    uint32_t _remaining = 0;
    bool _guardian = false;
};
}
#endif
