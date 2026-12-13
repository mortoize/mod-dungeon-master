/* mod-dungeon-master — source-backed maps and geometry, AGPL v3 */
#include "DMMapProfile.h"
#include "DMExpeditionPolicy.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <utility>

namespace DungeonMaster::Expedition
{
std::vector<MapProfile> BuildMapProfiles();

std::vector<MapProfile> const& MapProfiles()
{
    static std::vector<MapProfile> const profiles = BuildMapProfiles();
    return profiles;
}

MapProfile const* FindMapProfile(uint32_t mapId)
{
    auto const& profiles = MapProfiles();
    auto found = std::find_if(profiles.begin(), profiles.end(), [mapId](MapProfile const& profile)
        { return profile.MapId == mapId; });
    return found == profiles.end() ? nullptr : &*found;
}

MapLayout const* FindMapLayout(MapProfile const& profile, uint32_t layoutId)
{
    auto found = std::find_if(profile.Layouts.begin(), profile.Layouts.end(), [layoutId](MapLayout const& layout)
        { return layout.Id == layoutId; });
    return found == profile.Layouts.end() ? nullptr : &*found;
}

MapLayout const* ChooseMapLayout(MapProfile const& profile, uint64_t seed)
{
    if (profile.Status != MapSupport::Adapted || profile.Layouts.empty())
        return nullptr;

    std::vector<MapLayout const*> supported;
    for (auto const& layout : profile.Layouts)
        if (layout.Status == MapSupport::Adapted && ValidateMapLayout(profile, layout).empty())
            supported.push_back(&layout);

    if (supported.empty())
        return nullptr;

    RandomStream random(seed, uint64_t(profile.MapId) << 32);
    return supported[random.Next(supported.size())];
}

bool IsEnvironmentHelper(uint32_t mapId, uint32_t entry)
{
    auto profile = FindMapProfile(mapId);
    return profile && std::find(profile->EnvironmentHelpers.begin(), profile->EnvironmentHelpers.end(), entry)
        != profile->EnvironmentHelpers.end();
}

std::string ValidateMapLayout(MapProfile const& profile, MapLayout const& layout)
{
    if (profile.Status == MapSupport::Excluded)
        return "This unused/development map has no supported generated layout.";

    if (layout.Encounters.empty())
        return "The map layout has no verified encounter arenas.";

    std::unordered_set<uint32_t> encounters;
    for (auto const& encounter : layout.Encounters)
    {
        if (!encounter.EncounterId || !encounters.insert(encounter.EncounterId).second)
            return "The map layout has a missing or duplicate encounter identifier.";

        if (!encounter.NativeEntry || encounter.Source.empty() || !std::isfinite(encounter.X)
            || !std::isfinite(encounter.Y) || !std::isfinite(encounter.Z) || !std::isfinite(encounter.O))
            return "An encounter arena lacks valid source-backed coordinates.";
    }
    for (auto const& encounter : layout.Encounters)
        for (uint32_t prerequisite : encounter.Prerequisites)
            if (!encounters.count(prerequisite) || prerequisite == encounter.EncounterId)
                return "The route graph references an unavailable prerequisite encounter.";

    // Validate the directed prerequisite graph without treating currently closed gates as walls.
    std::unordered_set<uint32_t> reached;
    for (size_t pass = 0; pass < layout.Encounters.size(); ++pass)
        for (auto const& encounter : layout.Encounters)
            if (std::all_of(encounter.Prerequisites.begin(), encounter.Prerequisites.end(),
                [&](uint32_t id) { return reached.count(id); }))
                reached.insert(encounter.EncounterId);

    return reached.size() == encounters.size() ? std::string{} : "The map route graph contains a progression cycle.";
}

std::vector<EncounterAnchor> SelectEncounterAnchors(MapLayout const& layout, uint64_t seed,
    uint32_t minimum, uint32_t maximum)
{
    if (!minimum && !maximum)
        return layout.Encounters;

    if (!minimum || minimum > maximum || maximum > layout.Encounters.size())
        return {};

    RandomStream random(seed, 0x4152454E41535632ULL ^ layout.Id);
    uint32_t desired = minimum + random.Next(maximum - minimum + 1);
    // Removing a prerequisite would make native passage gates impossible. Prefixes preserve
    // the source route order; full layouts remain the default.
    std::vector<EncounterAnchor> selected;
    std::unordered_set<uint32_t> ids;
    for (auto const& encounter : layout.Encounters)
    {
        if (!std::all_of(encounter.Prerequisites.begin(), encounter.Prerequisites.end(),
            [&](uint32_t id) { return ids.count(id); }))
            continue;

        selected.push_back(encounter);
        ids.insert(encounter.EncounterId);
        if (selected.size() == desired)
            break;
    }
    return selected.size() == desired ? selected : std::vector<EncounterAnchor>{};
}

EnvironmentDirector::EnvironmentDirector(MapProfile const& profile, MapLayout const& layout, StateReader stateReader)
    : _profile(profile), _layout(layout), _stateReader(std::move(stateReader)) { }

bool EnvironmentDirector::HasEncounter(uint32_t id) const
{
    return std::any_of(_layout.Encounters.begin(), _layout.Encounters.end(),
        [id](EncounterAnchor const& encounter) { return encounter.EncounterId == id; });
}

EnvironmentObject EnvironmentDirector::ObjectPolicy(uint32_t entry, uint32_t gameObjectType) const
{
    if (std::any_of(_profile.Interactions.begin(), _profile.Interactions.end(), [entry](InteractionRule const& rule)
        { return rule.ObjectEntry == entry; }))
        return EnvironmentObject::Interaction;

    if (std::any_of(_profile.Gates.begin(), _profile.Gates.end(), [entry](GateRule const& rule)
        { return rule.ObjectEntry == entry; }))
        return EnvironmentObject::Gate;

    if (std::find(_profile.UtilityChests.begin(), _profile.UtilityChests.end(), entry) != _profile.UtilityChests.end())
        return EnvironmentObject::UtilityChest;

    // GAMEOBJECT_TYPE_CHEST=3. Traps, moving transports, buttons and free doors retain
    // their native type behavior; an unreviewed chest never leaks raid loot.
    return gameObjectType == 3 ? EnvironmentObject::BlockReward : EnvironmentObject::Native;
}

std::optional<bool> EnvironmentDirector::GateOpen(uint32_t entry) const
{
    bool found = false;
    bool open = true;
    for (auto const& rule : _profile.Gates)
    {
        if (rule.ObjectEntry != entry)
            continue;

        found = true;
        for (uint32_t encounter : rule.Encounters)
        {
            // A gate belonging exclusively to another disconnected wing is irrelevant.
            if (!HasEncounter(encounter))
                continue;

            EncounterStatus state = _stateReader(encounter);
            open = open && (rule.Kind == GateKind::Room ? state != EncounterStatus::InProgress : state == EncounterStatus::Done);
        }
        for (uint32_t interaction : rule.Interactions)
            open = open && InteractionComplete(interaction);
    }
    return found ? std::optional<bool>(open) : std::nullopt;
}

InteractionResult EnvironmentDirector::CheckObject(uint32_t entry, bool hasRequiredItem, bool inCombat) const
{
    auto found = std::find_if(_profile.Interactions.begin(), _profile.Interactions.end(),
        [entry](InteractionRule const& rule) { return rule.ObjectEntry == entry; });
    if (found == _profile.Interactions.end())
        return {};

    InteractionResult result;
    result.Handled = true;
    result.Explanation = found->Explanation;
    if (inCombat)
    {
        result.Explanation = "Finish the current fight before using this device.";
        return result;
    }
    if (found->RequiredEncounter && HasEncounter(found->RequiredEncounter)
        && _stateReader(found->RequiredEncounter) != EncounterStatus::Done)
    {
        result.Explanation = "Defeat the guardian before using this device.";
        return result;
    }
    if (found->NativeUse)
    {
        result.Allowed = true;
        result.NativeUse = true;
        return result;
    }
    if (_interactions.count(entry))
    {
        result.Allowed = true;
        result.Explanation = "This device has already been activated.";
        return result;
    }
    if (found->RequiredItem && !hasRequiredItem)
    {
        result.Explanation = "This device requires its original utility item.";
        return result;
    }
    result.Allowed = true;
    result.Changed = true;
    result.ConsumeItem = found->RequiredItem;
    result.EventId = entry;
    result.WaveEntry = found->WaveEntry;
    result.WaveSize = found->WaveSize;
    return result;
}

InteractionResult EnvironmentDirector::UseObject(uint32_t entry, bool hasRequiredItem, bool inCombat)
{
    auto result = CheckObject(entry, hasRequiredItem, inCombat);
    if (!result.Changed)
        return result;

    _interactions.insert(entry);
    if (result.WaveSize)
        _waves[entry] = result.WaveSize;

    return result;
}

void EnvironmentDirector::EventActorDied(uint32_t eventId)
{
    auto found = _waves.find(eventId);
    if (found != _waves.end() && found->second && !--found->second)
        _waves.erase(found);
}

bool EnvironmentDirector::InteractionComplete(uint32_t entry) const
{
    return _interactions.count(entry) && !_waves.count(entry);
}

bool EnvironmentDirector::EncounterAvailable(uint32_t encounterId) const
{
    auto anchor = std::find_if(_layout.Encounters.begin(), _layout.Encounters.end(),
        [encounterId](EncounterAnchor const& value) { return value.EncounterId == encounterId; });
    if (anchor == _layout.Encounters.end())
        return false;

    return std::all_of(anchor->Prerequisites.begin(), anchor->Prerequisites.end(),
        [&](uint32_t id) { return _stateReader(id) == EncounterStatus::Done; })
        && std::all_of(anchor->RequiredInteractions.begin(), anchor->RequiredInteractions.end(),
            [&](uint32_t entry) { return InteractionComplete(entry); });
}

void EnvironmentDirector::ResetEvent(uint32_t eventId)
{
    _waves.erase(eventId);
    _interactions.erase(eventId);
}

void EnvironmentDirector::Reset()
{
    _waves.clear();
    _interactions.clear();
}

std::string CombatActorRejection(CombatActorFacts const& facts)
{
    // Quest utility robot ED-210 has ordinary ground/model flags and no VehicleId in the world data.
    if (facts.Entry == 25831)
        return "quest utility robot";

    if (!facts.Entry || !facts.HasUsableModel)
        return "missing usable combat model";

    if (facts.EnvironmentHelper || facts.ScriptOnlyHelper)
        return "environment/script helper";

    if (!facts.Attackable || facts.Invulnerable)
        return "nonattackable or invulnerable role";

    if (facts.VehicleId)
        return "vehicle or aircraft";

    if (!facts.GroundMovement)
        return "no verified ground movement";

    // Critters/totems/noncombat pets/gas clouds are roles, not viable encounter actors.
    // Mechanical(9), Dragonkin(2), Giants(5) and ground birds remain eligible.
    if (facts.CreatureType == 8 || facts.CreatureType == 11 || facts.CreatureType == 12 || facts.CreatureType == 13)
        return "noncombat creature type";

    std::string name = facts.Name;
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char ch) { return std::tolower(ch); });
    for (char& ch : name)
        if (!std::isalnum(static_cast<unsigned char>(ch)))
            ch = ' ';

    name = ' ' + name + ' ';
    for (char const* token : {" target ", " dummy ", " archery ", " practice ", " trigger ", " bunny ",
        " invisible ", " debug ", " test ", " helper ", " controller ", " stalker ", " zeppelin ",
        " airship ", " airplane ", " flying machine ", " helicopter ", " gyrocopter ", " quest credit ",
        " bot ", " robot ", " rocket ", " turret ", " cannon ", " motorcycle ", " motocycle ", " chopper ",
        " bomb ", " mine ", " bomber ", " racer ", " drag car ", " steam tank ", " mechano tank ",
        " fighter plane ", " alarm system ", " rig hauler "})
        if (name.find(token) != std::string::npos)
            return "target, vehicle, device or script-helper model";

    return {};
}

GeometryFit FitArenaModel(float nativeHeight, float nativeWidth, float nativeScale, float phaseScale,
    float arenaRadius, bool boss, std::vector<GeometrySample> const& movementEnvelope, GeometrySettings const& settings)
{
    GeometryFit result;
    for (float value : {nativeHeight, nativeWidth, nativeScale, phaseScale, arenaRadius, settings.NarrowBossHeight,
        settings.MediumBossHeight, settings.LargeBossHeight, settings.TrashHeight, settings.MaximumScale,
        settings.MinimumScale, settings.CeilingMargin, settings.WidthMargin, settings.MaximumCombatReach})
        if (!std::isfinite(value) || value <= 0)
        {
            result.Reason = "invalid model or geometry settings";
            return result;
        }
    if (phaseScale < 1 || settings.CeilingMargin > 1 || settings.WidthMargin > 1
        || settings.MinimumScale > settings.MaximumScale || movementEnvelope.empty())
    {
        result.Reason = "unverified movement envelope";
        return result;
    }
    result.MinimumHeight = std::numeric_limits<float>::max();
    result.MinimumWidth = std::numeric_limits<float>::max();
    for (auto const& sample : movementEnvelope)
    {
        if (!sample.ValidFloor || !std::isfinite(sample.Height) || !std::isfinite(sample.Width)
            || !std::isfinite(sample.GroundDelta) || sample.Height <= 0 || sample.Width <= 0
            || std::abs(sample.GroundDelta) > 2.0f)
        {
            result.Reason = "invalid floor, step or clearance in movement envelope";
            return result;
        }
        result.MinimumHeight = std::min(result.MinimumHeight, sample.Height);
        result.MinimumWidth = std::min(result.MinimumWidth, sample.Width);
    }
    result.DesiredHeight = boss ? (arenaRadius >= 16 ? settings.LargeBossHeight
        : arenaRadius >= 8 ? settings.MediumBossHeight : settings.NarrowBossHeight) : settings.TrashHeight;
    float heightScale = result.MinimumHeight * settings.CeilingMargin / (nativeHeight * phaseScale);
    float widthScale = result.MinimumWidth * settings.WidthMargin / (nativeWidth * phaseScale);
    float requested = result.DesiredHeight / (nativeHeight * phaseScale);
    result.Scale = std::min({requested, heightScale, widthScale, settings.MaximumScale});
    if (result.Scale < settings.MinimumScale)
    {
        result.Scale = 0;
        result.Reason = "model cannot fit at a usable scale; choose another model or arena";
        return result;
    }
    result.FinalHeight = nativeHeight * result.Scale * phaseScale;
    result.CombatReach = std::clamp(nativeWidth * result.Scale * .45f, 1.5f,
        std::max(1.5f, settings.MaximumCombatReach));
    return result;
}
GeometrySearchResult FindArenaEnvelope(float nativeHeight, float nativeWidth, float nativeScale, float phaseScale,
    float arenaRadius, bool boss, float maximumMovementRadius, float minimumMovementRadius,
    std::function<std::vector<GeometrySample>(float)> const& measure, GeometrySettings const& settings)
{
    GeometrySearchResult result;
    result.Fit.Reason = "no verified movement envelope";
    if (!measure || !std::isfinite(maximumMovementRadius) || !std::isfinite(minimumMovementRadius)
        || minimumMovementRadius < .5f || maximumMovementRadius < minimumMovementRadius
        || maximumMovementRadius > arenaRadius)
        return result;

    std::vector<float> radii;
    for (float factor : {1.0f, .75f, .5f, .25f, .125f, .0625f})
    {
        float radius = std::max(minimumMovementRadius, maximumMovementRadius * factor);
        if (radii.empty() || radius < radii.back() - .001f)
            radii.push_back(radius);
    }
    if (radii.back() > minimumMovementRadius + .001f)
        radii.push_back(minimumMovementRadius);

    for (float radius : radii)
    {
        ++result.Attempts;
        result.Fit = FitArenaModel(nativeHeight, nativeWidth, nativeScale, phaseScale,
            arenaRadius, boss, measure(radius), settings);
        if (!result.Fit.Fits())
            continue;

        if (boss && result.Fit.FinalHeight < result.Fit.DesiredHeight * .55f)
        {
            result.Fit.Reason = "the measured circle would require an unreadably small guardian";
            continue;
        }
        result.MovementRadius = radius;
        return result;
    }
    return result;
}

}
