/* mod-dungeon-master — map/environment/geometry regressions, AGPL v3 */
#include "DMEnvironmentDirector.h"
#include "DMMapProfile.h"

#include <algorithm>
#include <gtest/gtest.h>
#include <set>
#include <unordered_map>

using namespace DungeonMaster::Expedition;

namespace
{
EncounterAnchor const& Anchor(uint32_t mapId, uint32_t entry)
{
    auto profile = FindMapProfile(mapId);
    for (auto const& layout : profile->Layouts)
        for (auto const& anchor : layout.Encounters)
            if (anchor.NativeEntry == entry)
                return anchor;

    throw std::out_of_range("Missing test arena");
}

TEST(DMEnvironmentDirector, DeadminesBreachUsesAlternativeStateOnlyForTheIroncladDoor)
{
    auto complete = [](uint32_t) { return false; };
    EXPECT_EQ(SpecialDeviceState(36, 16397, false, complete, false), DeviceState::Ready);
    EXPECT_EQ(SpecialDeviceState(36, 16397, true, complete, false), DeviceState::Alternative);
    EXPECT_FALSE(SpecialDeviceState(36, 16398, true, complete, false));
    EXPECT_FALSE(SpecialDeviceState(33, 16397, true, complete, false));
}

TEST(DMEnvironmentDirector, CannonPreviewAndRejectedUsesNeverSpendOrCompleteTheEvent)
{
    auto profile = FindMapProfile(36);
    ASSERT_NE(profile, nullptr);
    bool guardianDone = false;
    EnvironmentDirector director(*profile, profile->Layouts.front(), [&](uint32_t)
        { return guardianDone ? EncounterStatus::Done : EncounterStatus::NotStarted; });
    EXPECT_FALSE(director.UseObject(16398, true).Allowed);
    EXPECT_FALSE(director.InteractionComplete(16398));
    guardianDone = true;
    EXPECT_FALSE(director.UseObject(16398, false).Allowed);
    EXPECT_FALSE(director.UseObject(16398, true, true).Allowed);
    auto preview = director.CheckObject(16398, true);
    EXPECT_TRUE(preview.Changed);
    EXPECT_EQ(preview.ConsumeItem, 5397u);
    EXPECT_FALSE(director.InteractionComplete(16398));
    EXPECT_FALSE(director.GateOpen(16397).value());
    auto first = director.UseObject(16398, true);
    EXPECT_TRUE(first.Changed);
    EXPECT_EQ(first.ConsumeItem, 5397u);
    EXPECT_TRUE(director.GateOpen(16397).value());
    auto repeated = director.UseObject(16398, true);
    EXPECT_TRUE(repeated.Allowed);
    EXPECT_FALSE(repeated.Changed);
    EXPECT_EQ(repeated.ConsumeItem, 0u);
    EXPECT_FALSE(director.CheckObject(16398, true).Changed);
    EnvironmentDirector nextRun(*profile, profile->Layouts.front(), [](uint32_t) { return EncounterStatus::Done; });
    EXPECT_FALSE(nextRun.InteractionComplete(16398));
    EXPECT_TRUE(nextRun.UseObject(16398, true).Changed);
}

TEST(DMEnvironmentDirector, GundrakUsesAlternativeStatueCollisionStatesAndRetainsOnlyCollisionAI)
{
    std::set<uint32_t> used;
    auto complete = [&](uint32_t altar) { return used.count(altar); };
    EXPECT_EQ(SpecialDeviceState(604, 192564, false, complete, false), DeviceState::Active);
    used.insert(192518);
    EXPECT_EQ(SpecialDeviceState(604, 192564, false, complete, false), DeviceState::Ready);
    EXPECT_EQ(SpecialDeviceState(604, 192565, false, complete, false), DeviceState::Active);
    used.insert(192519);
    used.insert(192520);
    for (uint32_t entry : {192564u,192565u,192566u,192567u,192633u})
        EXPECT_EQ(SpecialDeviceState(604, entry, true, complete, true), DeviceState::Alternative);

    EXPECT_EQ(SpecialDeviceState(604, 193188, true, complete, true), DeviceState::Ready);
    EXPECT_FALSE(SpecialDeviceState(36, 192633, true, complete, true));
    EXPECT_FALSE(SpecialDeviceState(604, 999, true, complete, true));
    EXPECT_TRUE(PreserveEnvironmentAI(604, 192633));
    EXPECT_FALSE(PreserveEnvironmentAI(604, 193188));
    EXPECT_FALSE(PreserveEnvironmentAI(36, 192633));
}

TEST(DMEnvironmentDirector, UnlockedNaxxPortalRetainsNativeUseButNeverDuringCombat)
{
    for (uint32_t entry = 181575; entry <= 181578; ++entry)
    {
        EXPECT_TRUE(IsNativeExpeditionPortal(533, entry));
        EXPECT_FALSE(AllowsNativePortalUse(533, entry, false, false));
        EXPECT_FALSE(AllowsNativePortalUse(533, entry, true, true));
        EXPECT_TRUE(AllowsNativePortalUse(533, entry, true, false));
    }
    EXPECT_FALSE(AllowsNativePortalUse(533, 181574, true, false));
    EXPECT_FALSE(AllowsNativePortalUse(533, 181579, true, false));
    EXPECT_FALSE(AllowsNativePortalUse(36, 181575, true, false));
    EXPECT_FALSE(AllowsNativePortalUse(576, 188526, true, false));
}

TEST(DMEnvironmentDirector, RazorfenGongRequiresBothOwnedWavesBeforeReleasingExactlyOneGuardian)
{
    RazorfenGongDirector gong;
    EXPECT_EQ(gong.Activate(true), GongAction::Denied);
    EXPECT_EQ(gong.Activate(false), GongAction::FirstWave);
    EXPECT_EQ(gong.Remaining(), 10u);
    EXPECT_EQ(gong.Activate(false), GongAction::Denied);
    for (uint32_t death = 0; death < 9; ++death)
        gong.ActorDied(1);

    EXPECT_EQ(gong.Activate(false), GongAction::Denied);
    gong.ActorDied(1);
    EXPECT_EQ(gong.Activate(false), GongAction::SecondWave);
    gong.ActorDied(1); // A late first-wave notification cannot decrement the second wave.
    EXPECT_EQ(gong.Remaining(), 4u);
    for (uint32_t death = 0; death < 4; ++death)
        gong.ActorDied(2);

    EXPECT_EQ(gong.Activate(false), GongAction::Guardian);
    EXPECT_TRUE(gong.GuardianReleased());
    EXPECT_EQ(gong.Activate(false), GongAction::Denied);
    gong.Reset();
    EXPECT_EQ(gong.Wave(), 0u);
    EXPECT_EQ(gong.Remaining(), 0u);
    EXPECT_FALSE(gong.GuardianReleased());
    EXPECT_EQ(gong.Activate(false), GongAction::FirstWave);
    ASSERT_EQ(RazorfenGongWave(1).size(), 10u);
    ASSERT_EQ(RazorfenGongWave(2).size(), 4u);
    EXPECT_TRUE(RazorfenGongWave(0).empty());
    EXPECT_TRUE(RazorfenGongWave(3).empty()); // The third gong uses the planned boss, not a second native boss.
    EXPECT_TRUE(std::all_of(RazorfenGongWave(1).begin(), RazorfenGongWave(1).end(),
        [](auto const& spawn) { return spawn.Entry == 7349; }));
    EXPECT_TRUE(std::all_of(RazorfenGongWave(2).begin(), RazorfenGongWave(2).end(),
        [](auto const& spawn) { return spawn.Entry == 7351; }));
}

TEST(DMEnvironmentDirector, DireMaulUtilityPassagesFollowGuardianStateAndWestRemainsClosed)
{
    auto profile = FindMapProfile(429);
    ASSERT_TRUE(profile);
    auto east = FindMapLayout(*profile, 1);
    auto west = FindMapLayout(*profile, 2);
    auto north = FindMapLayout(*profile, 3);
    ASSERT_TRUE(east && west && north);
    EXPECT_EQ(west->Status, MapSupport::SourceProfiled);
    for (uint64_t seed = 0; seed < 100; ++seed)
    {
        auto selected = ChooseMapLayout(*profile, seed);
        ASSERT_TRUE(selected);
        EXPECT_NE(selected->Id, west->Id);
    }

    std::unordered_map<uint32_t, EncounterStatus> states;
    EnvironmentDirector director(*profile, *east, [&](uint32_t encounter) { return states[encounter]; });
    EXPECT_FALSE(director.UseObject(176907).Allowed);
    states[343] = EncounterStatus::Done;
    EXPECT_FALSE(director.UseObject(176907, false, true).Allowed);
    EXPECT_TRUE(director.UseObject(176907).Changed);
    EXPECT_TRUE(*director.GateOpen(176907));
    EXPECT_TRUE(director.EncounterAvailable(346));
    EXPECT_EQ(SpecialDeviceState(429, 176907, true, {}, false), DeviceState::Alternative);
    EXPECT_FALSE(*director.GateOpen(177220));
    states[346] = EncounterStatus::Done;
    EXPECT_TRUE(*director.GateOpen(177220));

    EnvironmentDirector northern(*profile, *north, [&](uint32_t encounter) { return states[encounter]; });
    EXPECT_EQ(northern.ObjectPolicy(179516, 3), EnvironmentObject::UtilityChest);
    EXPECT_EQ(northern.ObjectPolicy(179564, 3), EnvironmentObject::BlockReward);
    EXPECT_FALSE(*northern.GateOpen(177217));
    states[362] = EncounterStatus::Done;
    EXPECT_TRUE(*northern.GateOpen(177217));
}
}

TEST(DMMapProfile, CompleteCatalogHasHonestStatusesAndSourceBackedEnabledLayouts)
{
    ASSERT_EQ(MapProfiles().size(), 77u);
    std::set<uint32_t> ids;
    uint32_t adapted = 0;
    uint32_t excluded = 0;
    for (auto const& profile : MapProfiles())
    {
        EXPECT_TRUE(ids.insert(profile.MapId).second);
        EXPECT_FALSE(profile.Reason.empty());
        if (profile.Status == MapSupport::Excluded)
        {
            ++excluded;
            EXPECT_TRUE(profile.Layouts.empty());
            EXPECT_FALSE(ChooseMapLayout(profile, 42));
            continue;
        }
        EXPECT_FALSE(profile.Source.empty());
        if (profile.Status != MapSupport::Adapted)
        {
            EXPECT_FALSE(ChooseMapLayout(profile, 42));
            continue;
        }
        ++adapted;
        ASSERT_FALSE(profile.Layouts.empty());
        for (auto const& layout : profile.Layouts)
        {
            EXPECT_TRUE(ValidateMapLayout(profile, layout).empty()) << profile.MapId << ':' << layout.Name;
            EXPECT_NE(layout.EntranceTriggerId, 0u);
            EXPECT_FALSE(layout.EntranceSource.empty());
        }
        for (auto const& gate : profile.Gates)
        {
            EXPECT_NE(gate.ObjectEntry, 0u);
            EXPECT_FALSE(gate.Source.empty());
            for (auto encounter : gate.Encounters)
            {
                EXPECT_NE(encounter, 0u) << profile.MapId << ':' << gate.ObjectEntry;
                EXPECT_TRUE(std::any_of(profile.Layouts.begin(), profile.Layouts.end(), [&](MapLayout const& layout)
                {
                    return std::any_of(layout.Encounters.begin(), layout.Encounters.end(),
                        [&](EncounterAnchor const& anchor) { return anchor.EncounterId == encounter; });
                }));
            }
        }
    }
    EXPECT_EQ(excluded, 3u);
    EXPECT_GT(adapted, 31u);
    EXPECT_EQ(FindMapProfile(578)->Status, MapSupport::SourceProfiled);
    EXPECT_EQ(FindMapProfile(616)->Status, MapSupport::SourceProfiled);
    EXPECT_EQ(FindMapProfile(631)->Status, MapSupport::SourceProfiled);
}

TEST(DMMapProfile, FullDungeonAndRaidRostersIncludeEventBossArenas)
{
    for (auto const& expected : {std::pair{36u, 7u}, std::pair{409u, 10u}, std::pair{533u, 15u}})
    {
        auto profile = FindMapProfile(expected.first);
        ASSERT_TRUE(profile);
        EXPECT_EQ(profile->Status, MapSupport::Adapted);
        ASSERT_EQ(profile->Layouts.size(), 1u);
        EXPECT_EQ(SelectEncounterAnchors(profile->Layouts[0], 123).size(), expected.second);
    }
    auto const& deadmines = FindMapProfile(36)->Layouts[0];
    EXPECT_EQ(SelectEncounterAnchors(deadmines, 123, 3, 3).size(), 3u);
    EXPECT_TRUE(SelectEncounterAnchors(deadmines, 123, 0, 3).empty());
    EXPECT_TRUE(SelectEncounterAnchors(deadmines, 123, 4, 3).empty());
    EXPECT_TRUE(SelectEncounterAnchors(deadmines, 123, 1, 8).empty());
    auto const& sneed = Anchor(36, 643);
    EXPECT_TRUE(sneed.EventSpawn);
    EXPECT_NE(sneed.Source.find("642"), std::string::npos);
    EXPECT_NE(sneed.X, 0);
    auto const& ragnaros = Anchor(409, 11502);
    EXPECT_TRUE(ragnaros.EventSpawn);
    EXPECT_EQ(ragnaros.Prerequisites, (std::vector<uint32_t>{Anchor(409, 12018).EncounterId}));
    auto const& naxx = FindMapProfile(533)->Layouts[0];
    EXPECT_EQ(naxx.Encounters[0].NativeEntry, 16028u);
    EXPECT_EQ(naxx.Encounters[8].NativeEntry, 15952u);
    EXPECT_EQ(naxx.Encounters[12].NativeEntry, 16065u);
    EXPECT_EQ(naxx.Encounters[13].NativeEntry, 15989u);
    EXPECT_EQ(naxx.Encounters[14].NativeEntry, 15990u);
}

TEST(DMMapProfile, DisconnectedWingsHaveSeparateRostersAndEntrances)
{
    for (uint32_t mapId : {189u, 429u})
    {
        auto profile = FindMapProfile(mapId);
        ASSERT_TRUE(profile);
        EXPECT_EQ(profile->Layouts.size(), mapId == 189 ? 4u : 3u);
        std::set<uint32_t> encounters;
        std::set<uint32_t> entrances;
        for (auto const& layout : profile->Layouts)
        {
            entrances.insert(layout.EntranceTriggerId);
            for (auto const& anchor : layout.Encounters)
            {
                EXPECT_TRUE(encounters.insert(anchor.EncounterId).second);
            }
        }
        EXPECT_EQ(entrances.size(), profile->Layouts.size());
    }
}

TEST(DMMapProfile, CannonRequiresGuardianAndPowderAndConsumesOnlyOnce)
{
    auto profile = FindMapProfile(36);
    std::unordered_map<uint32_t, EncounterStatus> states;
    EnvironmentDirector director(*profile, profile->Layouts[0], [&](uint32_t id) { return states[id]; });
    EXPECT_EQ(director.ObjectPolicy(16398, 1), EnvironmentObject::Interaction);
    EXPECT_EQ(director.ObjectPolicy(17155, 3), EnvironmentObject::UtilityChest);
    EXPECT_EQ(director.ObjectPolicy(75293, 3), EnvironmentObject::BlockReward);
    EXPECT_EQ(director.ObjectPolicy(999, 6), EnvironmentObject::Native);
    ASSERT_TRUE(director.GateOpen(16397));
    EXPECT_FALSE(*director.GateOpen(16397));
    EXPECT_FALSE(director.UseObject(16398, true).Allowed);
    states[Anchor(36, 1763).EncounterId] = EncounterStatus::Done;
    EXPECT_FALSE(director.UseObject(16398, false).Allowed);
    EXPECT_FALSE(director.UseObject(16398, true, true).Allowed);
    auto activation = director.UseObject(16398, true);
    EXPECT_TRUE(activation.Allowed);
    EXPECT_TRUE(activation.Changed);
    EXPECT_EQ(activation.ConsumeItem, 5397u);
    EXPECT_TRUE(*director.GateOpen(16397));
    auto repeated = director.UseObject(16398, false);
    EXPECT_TRUE(repeated.Allowed);
    EXPECT_FALSE(repeated.Changed);
    EXPECT_EQ(repeated.ConsumeItem, 0u);
    director.Reset();
    EXPECT_FALSE(*director.GateOpen(16397));
}

TEST(DMMapProfile, FourBraziersRequireAllOwnedWavesToDieAndResetCleanly)
{
    auto profile = FindMapProfile(48);
    EnvironmentDirector director(*profile, profile->Layouts[0], [](uint32_t) { return EncounterStatus::Done; });
    for (uint32_t entry = 21118; entry <= 21121; ++entry)
    {
        auto result = director.UseObject(entry);
        ASSERT_TRUE(result.Allowed);
        ASSERT_EQ(result.WaveSize, 3u);
        EXPECT_FALSE(director.InteractionComplete(entry));
        EXPECT_FALSE(director.UseObject(entry).Changed);
    }
    EXPECT_FALSE(*director.GateOpen(21117));
    for (uint32_t entry = 21118; entry <= 21121; ++entry)
        for (uint32_t death = 0; death < 3; ++death)
            director.EventActorDied(entry);

    EXPECT_TRUE(*director.GateOpen(21117));
    director.EventActorDied(21121);
    EXPECT_TRUE(*director.GateOpen(21117));
    director.ResetEvent(21121);
    EXPECT_FALSE(*director.GateOpen(21117));
}

TEST(DMMapProfile, PanelsAndContainmentSpheresUseTheSameAuthoritativeEncounterState)
{
    auto profile = FindMapProfile(545);
    std::unordered_map<uint32_t, EncounterStatus> states;
    EnvironmentDirector director(*profile, profile->Layouts[0], [&](uint32_t id) { return states[id]; });
    EXPECT_FALSE(director.UseObject(184125).Allowed);
    states[Anchor(545, 17797).EncounterId] = EncounterStatus::Done;
    EXPECT_TRUE(director.UseObject(184125).Allowed);
    EXPECT_FALSE(*director.GateOpen(183049));
    states[Anchor(545, 17796).EncounterId] = EncounterStatus::Done;
    EXPECT_TRUE(director.UseObject(184126).Allowed);
    EXPECT_TRUE(*director.GateOpen(183049));

    auto nexus = FindMapProfile(576);
    EnvironmentDirector spheres(*nexus, nexus->Layouts[0], [](uint32_t) { return EncounterStatus::Done; });
    auto finalBoss = Anchor(576, 26723).EncounterId;
    EXPECT_FALSE(spheres.EncounterAvailable(finalBoss));
    for (uint32_t entry : {188526u, 188527u, 188528u})
    {
        EXPECT_TRUE(spheres.UseObject(entry).Allowed);
    }
    EXPECT_TRUE(spheres.EncounterAvailable(finalBoss));
}

TEST(DMMapProfile, RoomGatesCloseOnlyDuringCombatAndFuturePassagesRemainInTheGraph)
{
    auto profile = FindMapProfile(533);
    std::unordered_map<uint32_t, EncounterStatus> states;
    EnvironmentDirector director(*profile, profile->Layouts[0], [&](uint32_t id) { return states[id]; });
    EXPECT_TRUE(*director.GateOpen(181126));
    states[Anchor(533, 15956).EncounterId] = EncounterStatus::InProgress;
    EXPECT_FALSE(*director.GateOpen(181126));
    states[Anchor(533, 15956).EncounterId] = EncounterStatus::NotStarted;
    EXPECT_TRUE(*director.GateOpen(181126));
    EXPECT_TRUE(ValidateMapLayout(*profile, profile->Layouts[0]).empty());
    EXPECT_FALSE(director.EncounterAvailable(Anchor(533, 15989).EncounterId));
    for (uint32_t entry : {15952u, 15928u, 16011u, 16065u})
        states[Anchor(533, entry).EncounterId] = EncounterStatus::Done;

    EXPECT_TRUE(director.EncounterAvailable(Anchor(533, 15989).EncounterId));
}

TEST(DMMapProfile, TargetsAircraftAndFlightOnlyActorsAreExcludedButGroundCombatTypesRemain)
{
    CombatActorFacts facts;
    facts.Entry = 1;
    facts.Name = "Clockwork Warrior";
    facts.CreatureType = 9;
    facts.GroundMovement = true;
    facts.HasUsableModel = true;
    EXPECT_TRUE(CombatActorRejection(facts).empty());
    facts.Name = "Ancient Ground Dragon";
    facts.CreatureType = 2;
    EXPECT_TRUE(CombatActorRejection(facts).empty());
    for (char const* name : {"Archery Target", "Practice Target", "Doctor Weavil's Flying Machine", "Test Dummy", "Invisible Stalker"})
    {
        facts.Name = name;
        EXPECT_FALSE(CombatActorRejection(facts).empty());
    }
    facts.Name = "Aerial Drake";
    facts.GroundMovement = false;
    facts.FlightMovement = true;
    EXPECT_FALSE(CombatActorRejection(facts).empty());
    facts.GroundMovement = true;
    facts.VehicleId = 1;
    EXPECT_FALSE(CombatActorRejection(facts).empty());
    facts.VehicleId = 0;
    facts.EnvironmentHelper = true;
    EXPECT_FALSE(CombatActorRejection(facts).empty());
}

TEST(DMMapProfile, StaticDevicesAreExcludedWithoutBanningCombatMachinesOrNameSubstrings)
{
    CombatActorFacts facts;
    facts.Entry = 23278;
    facts.CreatureType = 9;
    facts.GroundMovement = true;
    facts.HasUsableModel = true;
    for (char const* name : {"Portable Fel Cannon", "Legion Prototype Cannon 2", "Wintergrasp Fighter Plane",
        "Irradiated Mechano-Tank", "Goblin Drag Car", "Alarm-o-Bot", "Rocket Turret", "Proximity Mine",
        "Motorcycle", "Motocycle", "Walking Bomb", "Rig Hauler AC-9"})
    {
        facts.Name = name;
        EXPECT_FALSE(CombatActorRejection(facts).empty()) << name;
    }
    for (char const* name : {"Clockwork Warrior", "Harvest Golem", "Venture Co. Shredder", "Miner Johnson",
        "Ebon Watcher", "Robotron Defender"})
    {
        facts.Name = name;
        EXPECT_TRUE(CombatActorRejection(facts).empty()) << name;
    }
    facts.Entry = 25831;
    EXPECT_FALSE(CombatActorRejection(facts).empty());
    facts.Entry = 1;
    facts.Invulnerable = true;
    EXPECT_FALSE(CombatActorRejection(facts).empty());
    facts.Invulnerable = false;
    facts.Attackable = false;
    EXPECT_FALSE(CombatActorRejection(facts).empty());
}

TEST(DMMapProfile, LargeRoomsAllowLargeModelsWithoutLettingReachOrLaterPhasesClip)
{
    std::vector<GeometrySample> roomy = {{20, 25, 0, true}, {18, 22, .5f, true}, {19, 24, -.5f, true}};
    auto large = FitArenaModel(4, 3, 1, 1, 22, true, roomy);
    ASSERT_TRUE(large.Fits()) << large.Reason;
    EXPECT_FLOAT_EQ(large.FinalHeight, 12);
    EXPECT_LE(large.CombatReach, 5);
    std::vector<GeometrySample> narrow = {{6, 8, 0, true}, {5, 6, 1, true}};
    auto small = FitArenaModel(4, 3, 1, 1, 6, true, narrow);
    ASSERT_TRUE(small.Fits());
    EXPECT_FLOAT_EQ(small.FinalHeight, 4);
    EXPECT_GT(large.FinalHeight, small.FinalHeight);
    auto enlargedPhase = FitArenaModel(4, 3, 1, 2, 22, true, roomy);
    ASSERT_TRUE(enlargedPhase.Fits());
    EXPECT_LE(4 * enlargedPhase.Scale * 2, 18 * .9f);
    EXPECT_LE(3 * enlargedPhase.Scale * 2, 22 * .85f);
    roomy.push_back({2, 1, 3, true});
    EXPECT_FALSE(FitArenaModel(4, 3, 1, 1, 22, true, roomy).Fits());
    EXPECT_FALSE(FitArenaModel(4, 3, 1, 1, 22, true, {}).Fits());
}

TEST(DMMapProfile, BlockedOuterCircleSearchesIndependentInnerEnvelopesWithoutShrinkingTheGuardianAway)
{
    std::vector<float> measured;
    auto fit = FindArenaEnvelope(2.7115885f, 3.3082861f, 1, 1, 6.9048f, true, 3.79764f, .5f,
        [&](float radius)
    {
        measured.push_back(radius);
        // Sneed's outer circle encounters a crate, although the smaller circle is open.
        float width = radius > 2.9f ? 1.388265f : 4.0766745f;
        return std::vector<GeometrySample>(33, {25, width, 0, true});
    });
    ASSERT_TRUE(fit.Fits()) << fit.Fit.Reason;
    ASSERT_EQ(measured.size(), 2u);
    EXPECT_FLOAT_EQ(fit.MovementRadius, measured.back());
    EXPECT_NEAR(fit.MovementRadius, 2.84823f, .0001f);
    EXPECT_NEAR(fit.Fit.FinalHeight, 2.840179f, .0001f);
    EXPECT_GE(fit.Fit.FinalHeight, fit.Fit.DesiredHeight * .55f);
    EXPECT_LE(3.3082861f * fit.Fit.Scale, 4.0766745f * .85f);
    EXPECT_GT(measured.front(), fit.MovementRadius);
}

TEST(DMMapProfile, EnvelopeSearchKeepsOpenRoomsBroadAndNeverAcceptsUnverifiedInnerFloors)
{
    uint32_t calls = 0;
    auto open = FindArenaEnvelope(4, 3, 1, 1, 22, true, 12.1f, 2.5f, [&](float)
    {
        ++calls;
        return std::vector<GeometrySample>(33, {20, 25, 0, true});
    });
    ASSERT_TRUE(open.Fits());
    EXPECT_EQ(calls, 1u);
    EXPECT_FLOAT_EQ(open.MovementRadius, 12.1f);
    EXPECT_FLOAT_EQ(open.Fit.FinalHeight, 12);
    std::vector<float> rejected;
    auto closed = FindArenaEnvelope(4, 3, 1, 1, 8, true, 4.4f, .5f, [&](float radius)
    {
        rejected.push_back(radius);
        auto samples = std::vector<GeometrySample>(33, {20, 25, 0, true});
        samples[17].ValidFloor = false;
        return samples;
    });
    EXPECT_FALSE(closed.Fits());
    EXPECT_EQ(closed.MovementRadius, 0);
    ASSERT_FALSE(rejected.empty());
    EXPECT_LE(rejected.size(), 7u);
    EXPECT_FLOAT_EQ(rejected.back(), .5f);
    for (float radius : rejected)
    {
        EXPECT_GE(radius, .5f);
        EXPECT_LE(radius, 4.4f);
    }
    calls = 0;
    auto noMinimum = FindArenaEnvelope(4, 3, 1, 1, 8, true, .4f, .5f, [&](float)
    {
        ++calls;
        return std::vector<GeometrySample>(33, {20, 25, 0, true});
    });
    EXPECT_FALSE(noMinimum.Fits());
    EXPECT_EQ(calls, 0u);
}
