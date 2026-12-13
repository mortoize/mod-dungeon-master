/* mod-dungeon-master — source-backed maps and geometry, AGPL v3 */
#ifndef DM_MAP_PROFILE_H
#define DM_MAP_PROFILE_H

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace DungeonMaster::Expedition
{
enum class MapSupport : uint8_t { Adapted, SourceProfiled, Excluded };
struct EncounterAnchor
{
    uint32_t EncounterId = 0;
    uint32_t NativeEntry = 0;
    std::string Name;
    float X = 0;
    float Y = 0;
    float Z = 0;
    float O = 0;
    std::string Source;
    bool EventSpawn = false;
    std::vector<uint32_t> Prerequisites;
    std::vector<uint32_t> RequiredInteractions;
};
struct MapLayout
{
    uint32_t Id = 0;
    std::string Name;
    std::vector<EncounterAnchor> Encounters;
    uint32_t EntranceTriggerId = 0;
    float EntranceX = 0;
    float EntranceY = 0;
    float EntranceZ = 0;
    float EntranceO = 0;
    std::string EntranceSource;
    MapSupport Status = MapSupport::Adapted;
    std::string Reason;
};
enum class GateKind : uint8_t { Passage, Room, Interaction };
struct GateRule
{
    uint32_t ObjectEntry = 0;
    GateKind Kind = GateKind::Passage;
    std::vector<uint32_t> Encounters;
    std::vector<uint32_t> Interactions;
    std::string Source;
};
struct InteractionRule
{
    uint32_t ObjectEntry = 0;
    uint32_t RequiredItem = 0;
    uint32_t RequiredEncounter = 0;
    uint8_t WaveSize = 0;
    uint32_t WaveEntry = 0;
    std::string Explanation;
    std::string Source;
    bool NativeUse = false;
};
struct MapProfile
{
    uint32_t MapId = 0;
    std::string Name;
    MapSupport Status = MapSupport::Excluded;
    std::string Reason;
    std::string Source;
    std::vector<MapLayout> Layouts;
    std::vector<GateRule> Gates;
    std::vector<InteractionRule> Interactions;
    std::vector<uint32_t> EnvironmentHelpers;
    std::vector<uint32_t> UtilityChests;
};

std::vector<MapProfile> const& MapProfiles();
MapProfile const* FindMapProfile(uint32_t mapId);
MapLayout const* FindMapLayout(MapProfile const& profile, uint32_t layoutId);
MapLayout const* ChooseMapLayout(MapProfile const& profile, uint64_t seed);
bool IsEnvironmentHelper(uint32_t mapId, uint32_t entry);
std::string ValidateMapLayout(MapProfile const& profile, MapLayout const& layout);
std::vector<EncounterAnchor> SelectEncounterAnchors(MapLayout const& layout, uint64_t seed,
    uint32_t minimum = 0, uint32_t maximum = 0);

enum class EnvironmentObject : uint8_t { Native, Gate, Interaction, UtilityChest, BlockReward };
enum class EncounterStatus : uint8_t { NotStarted, InProgress, Done };
struct InteractionResult
{
    bool Handled = false;
    bool Allowed = false;
    bool Changed = false;
    uint32_t ConsumeItem = 0;
    uint32_t EventId = 0;
    uint32_t WaveEntry = 0;
    uint8_t WaveSize = 0;
    std::string Explanation;
    bool NativeUse = false;
};

// Encounter state is read from the one authoritative InstanceScript registry.
// This controller stores only environment interactions/wave counters.
class EnvironmentDirector
{
public:
    using StateReader = std::function<EncounterStatus(uint32_t)>;
    EnvironmentDirector(MapProfile const& profile, MapLayout const& layout, StateReader stateReader);
    EnvironmentObject ObjectPolicy(uint32_t entry, uint32_t gameObjectType) const;
    std::optional<bool> GateOpen(uint32_t entry) const;
    InteractionResult CheckObject(uint32_t entry, bool hasRequiredItem = false, bool inCombat = false) const;
    InteractionResult UseObject(uint32_t entry, bool hasRequiredItem = false, bool inCombat = false);
    void EventActorDied(uint32_t eventId);
    void ResetEvent(uint32_t eventId);
    void Reset();
    bool InteractionComplete(uint32_t entry) const;
    bool EncounterAvailable(uint32_t encounterId) const;
private:
    bool HasEncounter(uint32_t id) const;
    MapProfile const& _profile;
    MapLayout const& _layout;
    StateReader _stateReader;
    std::unordered_set<uint32_t> _interactions;
    std::unordered_map<uint32_t, uint32_t> _waves;
};

struct CombatActorFacts
{
    uint32_t Entry = 0;
    std::string Name;
    uint32_t CreatureType = 0;
    uint32_t VehicleId = 0;
    bool GroundMovement = false;
    bool FlightMovement = false;
    bool Hover = false;
    bool HasUsableModel = false;
    bool Attackable = true;
    bool Invulnerable = false;
    bool EnvironmentHelper = false;
    bool ScriptOnlyHelper = false;
};
std::string CombatActorRejection(CombatActorFacts const& facts);

struct GeometrySettings
{
    float NarrowBossHeight = 4.0f;
    float MediumBossHeight = 7.0f;
    float LargeBossHeight = 12.0f;
    float TrashHeight = 3.2f;
    float CeilingMargin = .90f;
    float WidthMargin = .85f;
    float MaximumScale = 4.0f;
    float MinimumScale = .15f;
    float MaximumCombatReach = 5.0f;
};
struct GeometrySample
{
    float Height = 0;
    float Width = 0;
    float GroundDelta = 0;
    bool ValidFloor = false;
};
struct GeometryFit
{
    float Scale = 0;
    float DesiredHeight = 0;
    float FinalHeight = 0;
    float CombatReach = 0;
    float MinimumHeight = 0;
    float MinimumWidth = 0;
    std::string Reason;
    bool Fits() const { return Scale > 0 && Reason.empty(); }
};
GeometryFit FitArenaModel(float nativeHeight, float nativeWidth, float nativeScale, float phaseScale,
    float arenaRadius, bool boss, std::vector<GeometrySample> const& movementEnvelope,
    GeometrySettings const& settings = {});
struct GeometrySearchResult
{
    GeometryFit Fit;
    float MovementRadius = 0;
    uint32_t Attempts = 0;
    bool Fits() const { return Fit.Fits() && MovementRadius >= .5f; }
};
// Each returned circle must be measured independently; a rejected outer circle
// never supplies clearance to an accepted smaller circle.
GeometrySearchResult FindArenaEnvelope(float nativeHeight, float nativeWidth, float nativeScale, float phaseScale,
    float arenaRadius, bool boss, float maximumMovementRadius, float minimumMovementRadius,
    std::function<std::vector<GeometrySample>(float)> const& measure,
    GeometrySettings const& settings = {});

}
#endif
