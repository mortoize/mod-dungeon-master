/* mod-dungeon-master — Source-backed environment devices, AGPL v3.
 * Native mechanism/data: AzerothCore AUTHORS, GPL-2.0-or-later, core03fe79587:
 * Northrend/Gundrak/instance_gundrak.cpp; base world creature_summon_groups148917;
 * smart_scripts14241/11492; gameobject_template181575–181578. */
#include "DMEnvironmentDirector.h"

namespace DungeonMaster::Expedition
{
bool IsGundrakBridgeDevice(uint32_t map, uint32_t entry)
{
    return map == 604 && (entry == 193188 || entry == 192633
        || entry == 192564 || entry == 192565 || entry == 192566 || entry == 192567);
}

std::optional<DeviceState> SpecialDeviceState(uint32_t map, uint32_t entry, bool open,
    std::function<bool(uint32_t)> const& interactionComplete, bool gundrakLowered)
{
    if (map == 36 && entry == 16397)
        return open ? DeviceState::Alternative : DeviceState::Ready;

    if (map == 429 && entry == 176907)
        return open ? DeviceState::Alternative : DeviceState::Ready;

    if (!IsGundrakBridgeDevice(map, entry))
        return std::nullopt;

    // The trapdoor's native default is READY. The four statues and separate
    // collision object change to ACTIVE_ALTERNATIVE after the bridge delay.
    if (entry == 193188)
        return DeviceState::Ready;

    if (gundrakLowered)
        return DeviceState::Alternative;

    uint32_t altar = entry == 192564 ? 192518 : entry == 192565 ? 192519 : entry == 192567 ? 192520 : 0;
    if (altar)
        return interactionComplete && interactionComplete(altar) ? DeviceState::Ready : DeviceState::Active;

    return DeviceState::Ready;
}

bool PreserveEnvironmentAI(uint32_t map, uint32_t entry)
{
    // Native collision SmartAI receives SetData(0,1); generic gate AI cannot consume it.
    return map == 604 && entry == 192633;
}

bool IsNativeExpeditionPortal(uint32_t map, uint32_t entry)
{
    return map == 533 && entry >= 181575 && entry <= 181578;
}

bool AllowsNativePortalUse(uint32_t map, uint32_t entry, bool unlocked, bool inCombat)
{
    return IsNativeExpeditionPortal(map, entry) && unlocked && !inCombat;
}

std::vector<EnvironmentSpawn> const& RazorfenGongWave(uint8_t wave)
{
    // Actual native group positions, not approximate offsets around the gong.
    static std::vector<EnvironmentSpawn> const first = {
        {7349,2527.02f,829.979f,48.065f,.698132f}, {7349,2524.04f,834.485f,48.3703f,.802851f},
        {7349,2544.69f,912.889f,46.3991f,2.1293f}, {7349,2541.49f,911.176f,46.2649f,4.81711f},
        {7349,2544.7f,907.633f,46.3801f,1.6057f}, {7349,2541.25f,907.094f,46.642f,2.02458f},
        {7349,2489.91f,804.795f,43.2518f,1.65806f}, {7349,2488.43f,801.281f,42.7037f,4.29351f},
        {7349,2485.41f,804.115f,43.6851f,3.05433f}, {7349,2487.34f,805.911f,43.0836f,2.84489f}};
    static std::vector<EnvironmentSpawn> const second = {
        {7351,2486.83f,802.874f,43.1988f,2.9147f}, {7351,2489.08f,806.591f,43.211f,3.68265f},
        {7351,2543.29f,911.245f,46.3279f,.680678f}, {7351,2542.82f,904.936f,46.8091f,4.64258f}};
    static std::vector<EnvironmentSpawn> const empty;
    return wave == 1 ? first : wave == 2 ? second : empty;
}

GongAction RazorfenGongDirector::Activate(bool inCombat)
{
    if (inCombat || _remaining || _guardian)
        return GongAction::Denied;

    if (_wave < 2)
    {
        ++_wave;
        _remaining = uint32_t(RazorfenGongWave(_wave).size());
        return _wave == 1 ? GongAction::FirstWave : GongAction::SecondWave;
    }
    _guardian = true;
    return GongAction::Guardian;
}

void RazorfenGongDirector::ActorDied(uint8_t wave)
{
    if (wave == _wave && _remaining)
        --_remaining;
}

void RazorfenGongDirector::Reset()
{
    _wave = 0;
    _remaining = 0;
    _guardian = false;
}
}
