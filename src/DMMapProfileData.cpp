/* Generated source-backed DM map evidence, AGPL v3. Core references: AzerothCore AUTHORS, GPL-2.0-or-later, commit03fe795879c9b076116d7fcbc19499dfc871a48c. */
#include "DMMapProfile.h"

namespace DungeonMaster::Expedition
{
std::vector<MapProfile> BuildMapProfiles()
{
    std::vector<MapProfile> profiles;
    {
        MapProfile profile;
        profile.MapId = 33;
        profile.Name = "Shadowfang Keep";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Source-profiled; native environment contract requires further adapter validation.";
        profile.Source = "src/server/scripts/EasternKingdoms/ShadowfangKeep/instance_shadowfang_keep.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 145;
            layout.EntranceX = -229.135f;
            layout.EntranceY = 2109.18f;
            layout.EntranceZ = 76.8898f;
            layout.EntranceO = 1.267f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=145)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({464, 3914, "Rethilgore", -252.091f, 2123.11f, 81.1795f, 0.919918f, "world.creature(map=33,id=3914)", false, {}, {}});
            layout.Encounters.push_back({465, 3886, "Razorclaw the Butcher", -202.596f, 2257.96f, 76.2846f, 3.97935f, "world.creature(map=33,id=3886)", false, {}, {}});
            layout.Encounters.push_back({466, 3887, "Baron Silverlaine", -275.342f, 2297.35f, 76.2365f, 5.89921f, "world.creature(map=33,id=3887)", false, {}, {}});
            layout.Encounters.push_back({467, 4278, "Commander Springvale", -222.592f, 2259.44f, 102.839f, 3.47321f, "world.creature(map=33,id=4278)", false, {}, {}});
            layout.Encounters.push_back({468, 4279, "Odo the Blindwatcher", -236.708f, 2146.08f, 100.112f, 4.46804f, "world.creature(map=33,id=4279)", false, {}, {}});
            layout.Encounters.push_back({469, 4274, "Fenrus the Devourer", -135.609f, 2168.66f, 128.779f, 2.86234f, "world.creature(map=33,id=4274)", false, {}, {}});
            layout.Encounters.push_back({470, 3927, "Wolf Master Nandos", -120.725f, 2162.03f, 155.762f, 2.67035f, "world.creature(map=33,id=3927)", false, {}, {}});
            layout.Encounters.push_back({471, 4275, "Archmage Arugal", -76.7541f, 2152.41f, 155.792f, 2.49582f, "world.creature(map=33,id=4275)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 34;
        profile.Name = "Stormwind Stockade";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/EasternKingdoms/TheStockade/instance_the_stockade.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 101;
            layout.EntranceX = 54.23f;
            layout.EntranceY = 0.28f;
            layout.EntranceZ = -18.34f;
            layout.EntranceO = 6.26f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=101)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({536, 1696, "Targorr the Dread", 159.582f, 1.25311f, -25.6062f, 6.25925f, "world.creature(map=34,id=1696)", false, {}, {}});
            layout.Encounters.push_back({537, 1666, "Kam Deepfury", 142.644f, -71.8536f, -34.8562f, 4.49228f, "world.creature(map=34,id=1666)", false, {}, {}});
            layout.Encounters.push_back({538, 1717, "Hamhock", 105.523f, -105.795f, -35.1062f, 1.09956f, "world.creature(map=34,id=1717)", false, {}, {}});
            layout.Encounters.push_back({539, 1716, "Bazil Thredd", 89.5518f, -136.922f, -33.9396f, 5.00727f, "world.creature(map=34,id=1716)", false, {}, {}});
            layout.Encounters.push_back({540, 1663, "Dextren Ward", 166.789f, 134.787f, -33.9396f, 1.78929f, "world.creature(map=34,id=1663)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 36;
        profile.Name = "Deadmines";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 78;
            layout.EntranceX = -16.4f;
            layout.EntranceY = -383.07f;
            layout.EntranceZ = 61.78f;
            layout.EntranceO = 1.86f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=78)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({161, 644, "Rhahk'zor", -192.915f, -448.211f, 54.4339f, 1.66886f, "world.creature(map=36,id=644)", false, {}, {}});
            layout.Encounters.push_back({162, 643, "Sneed", -289.453f, -513.009f, 49.6785f, 3.78367f, "world.creature(map=36,id=642)", true, {}, {}});
            layout.Encounters.push_back({163, 1763, "Gilnid", -177.362f, -574.458f, 19.3113f, 0.092073f, "world.creature(map=36,id=1763)", false, {}, {}});
            layout.Encounters.push_back({164, 646, "Mr. Smite", -22.8471f, -797.283f, 20.3745f, 1.0472f, "world.creature(map=36,id=646)", false, {}, {}});
            layout.Encounters.push_back({165, 645, "Cookie", -67.5844f, -853.749f, 17.075f, 4.92527f, "world.creature(map=36,id=645)", false, {}, {}});
            layout.Encounters.push_back({166, 647, "Captain Greenskin", -59.62f, -820.132f, 41.6134f, 1.23189f, "world.creature(map=36,id=647)", false, {}, {}});
            layout.Encounters.push_back({167, 639, "Edwin VanCleef", -87.369f, -819.895f, 39.3004f, 0.0f, "world.creature(map=36,id=639)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({13965, GateKind::Passage, {161}, {}, "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp"});
        profile.Gates.push_back({16400, GateKind::Passage, {162}, {}, "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp"});
        profile.Gates.push_back({16399, GateKind::Passage, {163}, {}, "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp"});
        profile.Gates.push_back({16397, GateKind::Interaction, {}, {16398}, "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp"});
        profile.Interactions.push_back({16398, 5397, 163, 0, 0, "Load the Defias Gunpowder and fire the cannon to breach the Ironclad Door.", "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp", false});
        profile.Interactions.push_back({101831, 0, 161, 0, 0, "The guardian has fallen. Operate the original door lever.", "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp", false});
        profile.Interactions.push_back({101832, 0, 162, 0, 0, "The guardian has fallen. Operate the original door lever.", "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp", false});
        profile.Interactions.push_back({101833, 0, 163, 0, 0, "The guardian has fallen. Operate the original door lever.", "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp", false});
        profile.Interactions.push_back({101834, 0, 163, 0, 0, "The guardian has fallen. Operate the original door lever.", "src/server/scripts/EasternKingdoms/Deadmines/instance_deadmines.cpp", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {17155};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 43;
        profile.Name = "Wailing Caverns";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Offline v20 navigation cannot prove the required cavern jump/drop transitions for generated groups; a verified mobility adapter is required.";
        profile.Source = "src/server/scripts/Kalimdor/WailingCaverns/instance_wailing_caverns.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 228;
            layout.EntranceX = -163.49f;
            layout.EntranceY = 132.9f;
            layout.EntranceZ = -73.66f;
            layout.EntranceO = 5.83f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=228)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "Offline v20 navigation cannot prove the required cavern jump/drop transitions for generated groups; a verified mobility adapter is required.";
            layout.Encounters.push_back({585, 3671, "Lady Anacondra", 15.3449f, 297.176f, -87.7016f, 2.80998f, "world.creature(map=43,id=3671)", false, {}, {}});
            layout.Encounters.push_back({586, 3669, "Lord Cobrahn", -151.139f, 414.367f, -72.6294f, 0.279253f, "world.creature(map=43,id=3669)", false, {}, {}});
            layout.Encounters.push_back({587, 3653, "Kresh", -64.4082f, 319.084f, -106.699f, 5.7292f, "world.creature(map=43,id=3653)", false, {}, {}});
            layout.Encounters.push_back({588, 3670, "Lord Pythas", 36.8074f, -241.064f, -79.4989f, 3.26377f, "world.creature(map=43,id=3670)", false, {}, {}});
            layout.Encounters.push_back({589, 3674, "Skum", -285.579f, -312.968f, -69.1933f, 3.38678f, "world.creature(map=43,id=3674)", false, {}, {}});
            layout.Encounters.push_back({590, 3673, "Lord Serpentis", -120.163f, -24.624f, -28.5832f, 2.83035f, "world.creature(map=43,id=3673)", false, {}, {}});
            layout.Encounters.push_back({591, 5775, "Verdan the Everliving", -81.8554f, 32.2565f, -30.9939f, 3.71755f, "world.creature(map=43,id=5775)", false, {}, {}});
            layout.Encounters.push_back({592, 3654, "Mutanus the Devourer", 151.27f, 252.26f, -102.82f, 3.38f, "world.smart_scripts(entryorguid=3678,summon=3654)", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 44;
        profile.Name = "<unused> Monastery";
        profile.Status = MapSupport::Excluded;
        profile.Reason = "Unused/development DBC map without instance source.";
        profile.Source = "";
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 47;
        profile.Name = "Razorfen Kraul";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Kalimdor/RazorfenKraul/instance_razorfen_kraul.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 244;
            layout.EntranceX = 1943.0f;
            layout.EntranceY = 1544.63f;
            layout.EntranceZ = 82.0f;
            layout.EntranceO = 1.38f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=244)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({438, 6168, "Roogug", 2142.99f, 1581.57f, 80.3842f, 3.08923f, "world.creature(map=47,id=6168)", false, {}, {}});
            layout.Encounters.push_back({439, 4424, "Aggem Thorncurse", 2082.31f, 1463.54f, 73.1789f, 5.46288f, "world.creature(map=47,id=4424)", false, {}, {}});
            layout.Encounters.push_back({440, 4428, "Death Speaker Jargba", 2146.43f, 1411.24f, 73.9538f, 1.5708f, "world.creature(map=47,id=4428)", false, {}, {}});
            layout.Encounters.push_back({441, 4420, "Overlord Ramtusk", 2203.13f, 1640.05f, 85.9022f, 4.7822f, "world.creature(map=47,id=4420)", false, {}, {}});
            layout.Encounters.push_back({443, 4421, "Charlga Razorflank", 2190.4f, 1864.29f, 79.1389f, 1.37881f, "world.creature(map=47,id=4421)", false, {}, {}});
            layout.Encounters.push_back({883, 4422, "Agathelos the Raging", 1994.4f, 1976.44f, 63.292f, 0.750492f, "world.creature(map=47,id=4422)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 48;
        profile.Name = "Blackfathom Deeps";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Ground and water navigation leave required aquatic stage transitions disconnected; the brazier adapter exists, but full generated-route traversal still needs proof.";
        profile.Source = "src/server/scripts/Kalimdor/BlackfathomDeeps/instance_blackfathom_deeps.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 257;
            layout.EntranceX = -151.89f;
            layout.EntranceY = 106.96f;
            layout.EntranceZ = -39.87f;
            layout.EntranceO = 4.53f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=257)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "Ground and water navigation leave required aquatic stage transitions disconnected; the brazier adapter exists, but full generated-route traversal still needs proof.";
            layout.Encounters.push_back({219, 4887, "Ghamoo-ra", -442.424f, 211.822f, -52.6367f, 2.23402f, "world.creature(map=48,id=4887)", false, {}, {}});
            layout.Encounters.push_back({220, 4831, "Lady Sarevess", -299.917f, 413.755f, -57.1229f, 3.60618f, "world.creature(map=48,id=4831)", false, {}, {}});
            layout.Encounters.push_back({221, 6243, "Gelihast", -412.653f, 40.919f, -48.1363f, 4.31096f, "world.creature(map=48,id=6243)", false, {}, {}});
            layout.Encounters.push_back({222, 12902, "Lorgus Jett", -622.355f, -10.3501f, -22.777f, 4.90438f, "world.creature(map=48,id=12902)", false, {}, {}});
            layout.Encounters.push_back({224, 4830, "Old Serra'kis", -746.744f, -169.427f, -50.6239f, 5.49537f, "world.creature(map=48,id=4830)", false, {}, {}});
            layout.Encounters.push_back({225, 4832, "Twilight Lord Kelris", -818.832f, -155.576f, -25.7923f, 4.74729f, "world.creature(map=48,id=4832)", false, {}, {}});
            layout.Encounters.push_back({226, 4829, "Aku'mai", -848.446f, -453.865f, -33.8922f, 1.5708f, "world.creature(map=48,id=4829)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({21117, GateKind::Interaction, {}, {21118, 21119, 21120, 21121}, "src/server/scripts/Kalimdor/BlackfathomDeeps/instance_blackfathom_deeps.cpp"});
        profile.Interactions.push_back({21118, 0, 225, 3, 4823, "Light the brazier and defeat its guardians. All four flames unlock the final chamber.", "src/server/scripts/Kalimdor/BlackfathomDeeps/instance_blackfathom_deeps.cpp", false});
        profile.Interactions.push_back({21119, 0, 225, 3, 4825, "Light the brazier and defeat its guardians. All four flames unlock the final chamber.", "src/server/scripts/Kalimdor/BlackfathomDeeps/instance_blackfathom_deeps.cpp", false});
        profile.Interactions.push_back({21120, 0, 225, 3, 4977, "Light the brazier and defeat its guardians. All four flames unlock the final chamber.", "src/server/scripts/Kalimdor/BlackfathomDeeps/instance_blackfathom_deeps.cpp", false});
        profile.Interactions.push_back({21121, 0, 225, 3, 4978, "Light the brazier and defeat its guardians. All four flames unlock the final chamber.", "src/server/scripts/Kalimdor/BlackfathomDeeps/instance_blackfathom_deeps.cpp", false});
        profile.Interactions.push_back({103015, 0, 221, 0, 0, "The shrine is safe to use after its guardian is defeated.", "src/server/scripts/Kalimdor/BlackfathomDeeps/instance_blackfathom_deeps.cpp", true});
        profile.Interactions.push_back({103016, 0, 226, 0, 0, "The altar is safe to use after Aku'mai is defeated.", "src/server/scripts/Kalimdor/BlackfathomDeeps/instance_blackfathom_deeps.cpp", true});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 70;
        profile.Name = "Uldaman";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/EasternKingdoms/Uldaman/instance_uldaman.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 286;
            layout.EntranceX = -226.8f;
            layout.EntranceY = 49.09f;
            layout.EntranceZ = -46.03f;
            layout.EntranceO = 1.39f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=286)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({547, 6910, "Revelosh", -225.598f, 161.224f, -44.5463f, 0.034907f, "world.creature(map=70,id=6910)", false, {}, {}});
            layout.Encounters.push_back({548, 6906, "The Lost Dwarves", -353.007f, 117.186f, -44.3684f, 0.523599f, "world.creature(map=70,id=6906)", false, {}, {}});
            layout.Encounters.push_back({549, 7228, "Ironaya", -235.673f, 309.639f, -47.5976f, 4.74317f, "world.creature(map=70,id=7228)", false, {}, {}});
            layout.Encounters.push_back({551, 7206, "Ancient Stone Keeper", -38.429f, 221.253f, -48.3663f, 3.15905f, "world.creature(map=70,id=7206)", false, {}, {}});
            layout.Encounters.push_back({552, 7291, "Galgann Firehammer", -10.3813f, 414.708f, -46.8571f, 6.16101f, "world.creature(map=70,id=7291)", false, {}, {}});
            layout.Encounters.push_back({553, 4854, "Grimlok", 56.7096f, 455.299f, -40.9623f, 4.2586f, "world.creature(map=70,id=4854)", false, {}, {}});
            layout.Encounters.push_back({554, 2748, "Archaedas", 104.338f, 272.31f, -51.6959f, 3.64774f, "world.creature(map=70,id=2748)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({124372, GateKind::Interaction, {}, {124371}, "src/server/scripts/EasternKingdoms/Uldaman/instance_uldaman.cpp"});
        profile.Gates.push_back({141869, GateKind::Room, {554}, {}, "src/server/scripts/EasternKingdoms/Uldaman/instance_uldaman.cpp"});
        profile.Gates.push_back({124367, GateKind::Passage, {554}, {}, "src/server/scripts/EasternKingdoms/Uldaman/instance_uldaman.cpp"});
        profile.Gates.push_back({124369, GateKind::Passage, {554}, {}, "src/server/scripts/EasternKingdoms/Uldaman/instance_uldaman.cpp"});
        profile.Interactions.push_back({124371, 0, 0, 0, 0, "Place the keystone to unlock Ironaya's chamber.", "src/server/scripts/EasternKingdoms/Uldaman/instance_uldaman.cpp", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 90;
        profile.Name = "Gnomeregan";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Explosive charges, cave-in event and gnomish control panels require a dedicated event adapter.";
        profile.Source = "src/server/scripts/EasternKingdoms/Gnomeregan/instance_gnomeregan.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 324;
            layout.EntranceX = -329.098f;
            layout.EntranceY = -3.20722f;
            layout.EntranceZ = -152.851f;
            layout.EntranceO = 2.96706f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=324)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({378, 7079, "Viscous Fallout", -471.39f, 48.4756f, -207.954f, 6.03304f, "world.creature(map=90,id=7079)", false, {}, {}});
            layout.Encounters.push_back({379, 7361, "Grubbis", -495.24f, -90.808f, -149.493f, 3.238f, "world.creature_summon_groups(summoner=7998,group=4,entry=7361)", true, {}, {}});
            layout.Encounters.push_back({380, 6235, "Electrocutioner 6000", -552.048f, 502.902f, -216.727f, 5.75959f, "world.creature(map=90,id=6235)", false, {}, {}});
            layout.Encounters.push_back({381, 6229, "Crowd Pummeler 9-60", -889.137f, 360.668f, -272.513f, 6.24828f, "world.creature(map=90,id=6229)", false, {}, {}});
            layout.Encounters.push_back({382, 7800, "Mekgineer Thermaplugg", -531.324f, 670.159f, -325.185f, 2.9147f, "world.creature(map=90,id=7800)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 109;
        profile.Name = "Sunken Temple";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Hakkar summoning/force-field event requires an explicit event adapter. Missing verified event anchors: Avatar of Hakkar.";
        profile.Source = "src/server/scripts/EasternKingdoms/SunkenTemple/instance_sunken_temple.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 446;
            layout.EntranceX = -319.24f;
            layout.EntranceY = 99.9f;
            layout.EntranceZ = -131.85f;
            layout.EntranceO = 3.19f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=446)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({485, 8580, "Atal'alarion", -480.4f, 96.5663f, -189.73f, 6.19797f, "world.creature(map=109,id=8580)", false, {}, {}});
            layout.Encounters.push_back({486, 5721, "Dreamscythe", -453.45f, 137.17f, -90.75f, 5.72f, "world.creature(map=109,id=5721)", false, {}, {}});
            layout.Encounters.push_back({487, 5720, "Weaver", -458.84f, 127.7f, -91.57f, 5.77f, "world.creature(map=109,id=5720)", false, {}, {}});
            layout.Encounters.push_back({488, 5710, "Jammal'an the Prophet", -425.894f, -86.0747f, -88.224f, 3.11157f, "world.creature(map=109,id=5710)", false, {}, {}});
            layout.Encounters.push_back({490, 5719, "Morphaz", -667.59f, 103.111f, -90.8313f, 6.18358f, "world.creature(map=109,id=5719)", false, {}, {}});
            layout.Encounters.push_back({491, 5722, "Hazzas", -667.359f, 80.803f, -90.8326f, 0.112455f, "world.creature(map=109,id=5722)", false, {}, {}});
            layout.Encounters.push_back({492, 8443, "Avatar of Hakkar", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({493, 5709, "Shade of Eranikus", -658.379f, -35.7623f, -90.8352f, 1.57592f, "world.creature(map=109,id=5709)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 129;
        profile.Name = "Razorfen Downs";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Kalimdor/RazorfenDowns/instance_razorfen_downs.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 442;
            layout.EntranceX = 2592.55f;
            layout.EntranceY = 1107.5f;
            layout.EntranceZ = 51.29f;
            layout.EntranceO = 4.74f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=442)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({434, 7355, "Tuten'kash", 2487.94f, 804.222f, 43.1073f, 1.69297f, "world.creature_summon_groups(summoner=148917,group=3,entry=7355)", true, {}, {148917}});
            layout.Encounters.push_back({435, 7357, "Mordresh Fire Eye", 2466.62f, 671.443f, 63.4694f, 5.55015f, "world.creature(map=129,id=7357)", false, {}, {}});
            layout.Encounters.push_back({436, 8567, "Glutton", 2468.71f, 1006.83f, 23.7573f, 6.11095f, "world.creature(map=129,id=8567)", false, {}, {}});
            layout.Encounters.push_back({437, 7358, "Amnennar the Coldbringer", 2403.37f, 960.93f, 55.1437f, 2.33874f, "world.creature(map=129,id=7358)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Interactions.push_back({148917, 0, 0, 0, 0, "The final gong awakens this expedition's guardian.", "world.smart_scripts148917 + creature_summon_groups148917 groups1/2/3", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 169;
        profile.Name = "Emerald Dream";
        profile.Status = MapSupport::Excluded;
        profile.Reason = "Unused/development DBC map without instance source.";
        profile.Source = "";
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 189;
        profile.Name = "Scarlet Monastery";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/EasternKingdoms/ScarletMonastery/instance_scarlet_monastery.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Graveyard";
            layout.EntranceTriggerId = 45;
            layout.EntranceX = 1688.99f;
            layout.EntranceY = 1053.48f;
            layout.EntranceZ = 18.6775f;
            layout.EntranceO = 0.00117f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=45)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({444, 3983, "Interrogator Vishas", 1786.55f, 1124.44f, 7.57362f, 4.81711f, "world.creature(map=189,id=3983)", false, {}, {}});
            layout.Encounters.push_back({445, 4543, "Bloodmage Thalnos", 1820.34f, 1416.71f, -7.91731f, 3.15905f, "world.creature(map=189,id=4543)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        {
            MapLayout layout;
            layout.Id = 2;
            layout.Name = "Library";
            layout.EntranceTriggerId = 614;
            layout.EntranceX = 255.346f;
            layout.EntranceY = -209.09f;
            layout.EntranceZ = 18.6773f;
            layout.EntranceO = 6.26656f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=614)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({446, 3974, "Houndmaster Loksey", 119.938f, -260.869f, 18.6299f, 0.10472f, "world.creature(map=189,id=3974)", false, {}, {}});
            layout.Encounters.push_back({447, 6487, "Arcanist Doan", 148.32f, -428.692f, 18.4864f, 6.24828f, "world.creature(map=189,id=6487)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        {
            MapLayout layout;
            layout.Id = 3;
            layout.Name = "Armory";
            layout.EntranceTriggerId = 612;
            layout.EntranceX = 1610.83f;
            layout.EntranceY = -323.433f;
            layout.EntranceZ = 18.6738f;
            layout.EntranceO = 6.28022f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=612)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({448, 3975, "Herod", 1965.09f, -431.607f, 6.26076f, 2.98451f, "world.creature(map=189,id=3975)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        {
            MapLayout layout;
            layout.Id = 4;
            layout.Name = "Cathedral";
            layout.EntranceTriggerId = 610;
            layout.EntranceX = 855.683f;
            layout.EntranceY = 1321.5f;
            layout.EntranceZ = 18.6709f;
            layout.EntranceO = 0.001747f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=610)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({449, 4542, "High Inquisitor Fairbanks", 1158.86f, 1354.27f, 30.389f, 4.69494f, "world.creature(map=189,id=4542)", false, {}, {}});
            layout.Encounters.push_back({450, 3977, "High Inquisitor Whitemane", 1202.13f, 1399.07f, 29.0931f, 3.12414f, "world.creature(map=189,id=3977)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({104600, GateKind::Room, {450}, {}, "src/server/scripts/EasternKingdoms/ScarletMonastery/instance_scarlet_monastery.cpp"});
        profile.Gates.push_back({104591, GateKind::Room, {450}, {}, "src/server/scripts/EasternKingdoms/ScarletMonastery/instance_scarlet_monastery.cpp"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 209;
        profile.Name = "Zul'Farrak";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Source-profiled; native environment contract requires further adapter validation. Missing verified event anchors: Nekrum Gutchewer, Shadowpriest Sezz'ziz.";
        profile.Source = "src/server/scripts/Kalimdor/ZulFarrak/instance_zulfarrak.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 924;
            layout.EntranceX = 1213.52f;
            layout.EntranceY = 841.59f;
            layout.EntranceZ = 8.93f;
            layout.EntranceO = 6.09f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=924)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({593, 7795, "Hydromancer Velratha", 1698.24f, 1210.74f, 9.41781f, 5.45566f, "world.creature(map=209,id=7795)", false, {}, {}});
            layout.Encounters.push_back({594, 7273, "Ghaz'rilla", 1659.43f, 1180.5f, 1.05f, 0.78f, "world.smart_scripts(entryorguid=141832,summon=7273)", true, {}, {}});
            layout.Encounters.push_back({595, 8127, "Antu'sul", 1815.85f, 670.392f, 15.023f, 2.02458f, "world.creature(map=209,id=8127)", false, {}, {}});
            layout.Encounters.push_back({596, 7272, "Theka the Martyr", 1778.01f, 859.671f, 8.87682f, 4.39971f, "world.creature(map=209,id=7272)", false, {}, {}});
            layout.Encounters.push_back({597, 7271, "Witch Doctor Zum'rah", 1912.17f, 1016.11f, 11.5988f, 3.10669f, "world.creature(map=209,id=7271)", false, {}, {}});
            layout.Encounters.push_back({598, 7796, "Nekrum Gutchewer", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({599, 7275, "Shadowpriest Sezz'ziz", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({600, 7267, "Chief Ukorz Sandscalp", 1727.48f, 1017.35f, 54.9102f, 1.00614f, "world.creature(map=209,id=7267)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 229;
        profile.Name = "Blackrock Spire";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Upper/lower spire routes, stadium waves and event arenas require separate layouts. Missing verified event anchors: Gizrul the Slavener, Solakar Flamewreath.";
        profile.Source = "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackrockSpire/instance_blackrock_spire.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 1468;
            layout.EntranceX = 78.5083f;
            layout.EntranceY = -225.044f;
            layout.EntranceZ = 49.839f;
            layout.EntranceO = 5.1f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=1468)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({267, 9196, "Highlord Omokk", -22.79f, -300.68f, 31.8f, 4.65f, "world.creature(map=229,id=9196)", false, {}, {}});
            layout.Encounters.push_back({268, 9236, "Shadow Hunter Vosh'gajin", -121.19f, -482.18f, 24.71f, 6.28f, "world.creature(map=229,id=9236)", false, {}, {}});
            layout.Encounters.push_back({269, 9237, "War Master Voone", -16.9764f, -459.149f, -18.6442f, 3.19856f, "world.creature(map=229,id=9237)", false, {}, {}});
            layout.Encounters.push_back({270, 10596, "Mother Smolderweb", -135.51f, -565.85f, 10.17f, 0.67f, "world.creature(map=229,id=10596)", false, {}, {}});
            layout.Encounters.push_back({271, 10584, "Urok Doomhowl", -28.57f, -395.78f, 48.78f, 1.41f, "world.smart_scripts(entryorguid=17558400,summon=10584)", true, {}, {}});
            layout.Encounters.push_back({272, 9736, "Quartermaster Zigris", -190.459f, -475.583f, 87.3902f, 0.03f, "world.creature(map=229,id=9736)", false, {}, {}});
            layout.Encounters.push_back({273, 10268, "Gizrul the Slavener", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({274, 10220, "Halycon", -193.914f, -338.148f, 64.4879f, 0.657799f, "world.creature(map=229,id=10220)", false, {}, {}});
            layout.Encounters.push_back({275, 9568, "Overlord Wyrmthalak", -22.6325f, -486.186f, 90.7531f, 3.14159f, "world.creature(map=229,id=9568)", false, {}, {}});
            layout.Encounters.push_back({276, 9816, "Pyroguard Emberseer", 144.438f, -258.034f, 96.4066f, 4.67748f, "world.creature(map=229,id=9816)", false, {}, {}});
            layout.Encounters.push_back({277, 10264, "Solakar Flamewreath", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({278, 10429, "Warchief Rend Blackhand", 159.276f, -443.619f, 122.059f, 6.26573f, "world.creature(map=229,id=10429)", false, {}, {}});
            layout.Encounters.push_back({279, 10430, "The Beast", 124.21f, -563.799f, 107.425f, 2.75762f, "world.creature(map=229,id=10430)", false, {}, {}});
            layout.Encounters.push_back({280, 10363, "General Drakkisath", 36.4509f, -285.994f, 111.036f, 3.14159f, "world.creature(map=229,id=10363)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({175186, GateKind::Passage, {278}, {}, "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackrockSpire/instance_blackrock_spire.cpp:69"});
        profile.Gates.push_back({175946, GateKind::Passage, {280}, {}, "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackrockSpire/instance_blackrock_spire.cpp:70"});
        profile.Gates.push_back({175947, GateKind::Passage, {280}, {}, "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackrockSpire/instance_blackrock_spire.cpp:71"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 230;
        profile.Name = "Blackrock Depths";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Ring of Law/lyceum/forge events require a source-backed event adapter. Missing verified event anchors: Ring of Law.";
        profile.Source = "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackrockDepths/instance_blackrock_depths.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 1466;
            layout.EntranceX = 456.929f;
            layout.EntranceY = 34.0923f;
            layout.EntranceZ = -68.0896f;
            layout.EntranceO = 4.71239f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=1466)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({227, 9018, "High Interrogator Gerstahn", 310.558f, -146.251f, -70.3029f, 5.51524f, "world.creature(map=230,id=9018)", false, {}, {}});
            layout.Encounters.push_back({228, 9025, "Lord Roccor", 615.522f, -267.397f, -83.5907f, 3.86809f, "world.creature(map=230,id=9025)", false, {}, {}});
            layout.Encounters.push_back({229, 9319, "Houndmaster Grebmar", 607.671f, -174.768f, -84.4864f, 2.30979f, "world.creature(map=230,id=9319)", false, {}, {}});
            layout.Encounters.push_back({230, 10096, "Ring of Law", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({231, 9024, "Pyromancer Loregrain", 530.168f, -243.93f, -43.018f, 2.23402f, "world.creature(map=230,id=9024)", false, {}, {}});
            layout.Encounters.push_back({232, 9017, "Lord Incendius", 893.546f, -267.056f, -71.9002f, 3.10204f, "world.creature(map=230,id=9017)", false, {}, {}});
            layout.Encounters.push_back({233, 9041, "Warder Stilgiss", 823.387f, -342.278f, -50.1077f, 0.785398f, "world.creature(map=230,id=9041)", false, {}, {}});
            layout.Encounters.push_back({234, 9056, "Fineous Darkvire", 963.267f, -343.735f, -71.7394f, 2.21696f, "world.creature(map=230,id=9056)", false, {}, {}});
            layout.Encounters.push_back({235, 9016, "Bael'Gar", 702.416f, 184.462f, -71.988f, 4.20624f, "world.creature(map=230,id=9016)", false, {}, {}});
            layout.Encounters.push_back({236, 9033, "General Angerforge", 652.39f, 21.3737f, -59.976f, 0.087266f, "world.creature(map=230,id=9033)", false, {}, {}});
            layout.Encounters.push_back({237, 8983, "Golem Lord Argelmach", 846.801f, 16.2806f, -53.6395f, 3.14159f, "world.creature(map=230,id=8983)", false, {}, {}});
            layout.Encounters.push_back({238, 9537, "Hurley Blackbreath", 878.121f, -153.074f, -49.76f, 0.527783f, "world.creature(map=230,id=9537)", false, {}, {}});
            layout.Encounters.push_back({239, 9502, "Phalanx", 847.848f, -230.067f, -43.614f, 1.64061f, "world.creature(map=230,id=9502)", false, {}, {}});
            layout.Encounters.push_back({240, 9543, "Ribbly Screwspigot", 878.471f, -167.726f, -49.6751f, 2.51327f, "world.creature(map=230,id=9543)", false, {}, {}});
            layout.Encounters.push_back({241, 9499, "Plugger Spazzring", 888.472f, -177.929f, -42.9623f, 2.40195f, "world.creature(map=230,id=9499)", false, {}, {}});
            layout.Encounters.push_back({242, 9156, "Ambassador Flamelash", 1009.75f, -239.017f, -61.3038f, 2.30383f, "world.creature(map=230,id=9156)", false, {}, {}});
            layout.Encounters.push_back({243, 9035, "The Seven", 1215.05f, -220.656f, -85.5903f, 0.034907f, "world.creature(map=230,id=9035)", false, {}, {}});
            layout.Encounters.push_back({244, 9938, "Magmus", 1380.72f, -659.314f, -91.9711f, 1.58825f, "world.creature(map=230,id=9938)", false, {}, {}});
            layout.Encounters.push_back({245, 9019, "Emperor Dagran Thaurissan", 1380.18f, -831.645f, -87.59f, 1.32645f, "world.creature(map=230,id=9019)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 249;
        profile.Name = "Onyxia's Lair";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Kalimdor/OnyxiasLair/instance_onyxias_lair.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 2848;
            layout.EntranceX = 29.1607f;
            layout.EntranceY = -71.3372f;
            layout.EntranceZ = -8.18032f;
            layout.EntranceO = 4.58f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=2848)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({708, 10184, "Onyxia", -10.6155f, -219.357f, -87.7344f, 3.03578f, "world.creature(map=249,id=10184)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 269;
        profile.Name = "Opening of the Dark Portal";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Native timed rift waves require a wave director, not simultaneous ground actors. Missing verified event anchors: Chrono Lord Deja, Temporus, Aeonus.";
        profile.Source = "src/server/scripts/Kalimdor/CavernsOfTime/TheBlackMorass/instance_the_black_morass.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 0;
            layout.EntranceX = 0.0f;
            layout.EntranceY = 0.0f;
            layout.EntranceZ = 0.0f;
            layout.EntranceO = 0.0f;
            layout.EntranceSource = "";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({288, 17879, "Chrono Lord Deja", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({290, 17880, "Temporus", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({292, 17881, "Aeonus", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 289;
        profile.Name = "Scholomance";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Kirtonos event/perch route is disconnected in offline navigation; a verified grounded event-arena route is required.";
        profile.Source = "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 2567;
            layout.EntranceX = 196.37f;
            layout.EntranceY = 127.05f;
            layout.EntranceZ = 134.91f;
            layout.EntranceO = 6.09f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=2567)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "Kirtonos event/perch route is disconnected in offline navigation; a verified grounded event-arena route is required.";
            layout.Encounters.push_back({451, 10506, "Kirtonos the Herald", 315.028f, 70.5385f, 102.15f, 0.385971f, "instance_scholomance.cpp:KirtonosSpawn", true, {}, {175564}});
            layout.Encounters.push_back({452, 10503, "Jandice Barov", 268.223f, 73.633f, 95.9245f, 1.64061f, "world.creature(map=289,id=10503)", false, {}, {}});
            layout.Encounters.push_back({453, 11622, "Rattlegore", 137.145f, 171.676f, 95.9664f, 3.28122f, "world.creature(map=289,id=11622)", false, {}, {}});
            layout.Encounters.push_back({454, 10433, "Marduk Blackpool", 150.368f, 116.22f, 104.661f, 3.83972f, "world.creature(map=289,id=10433)", false, {}, {}});
            layout.Encounters.push_back({455, 10432, "Vectus", 143.481f, 99.0964f, 104.659f, 3.26377f, "world.creature(map=289,id=10432)", false, {}, {}});
            layout.Encounters.push_back({456, 10508, "Ras Frostwhisper", -25.1079f, 141.284f, 83.9083f, 0.034907f, "world.creature(map=289,id=10508)", false, {}, {}});
            layout.Encounters.push_back({457, 10505, "Instructor Malicia", 86.6634f, -1.96039f, 85.3117f, 0.017453f, "world.creature(map=289,id=10505)", false, {}, {}});
            layout.Encounters.push_back({458, 11261, "Doctor Theolen Krastinov", 182.246f, -95.4371f, 85.3117f, 4.72984f, "world.creature(map=289,id=11261)", false, {}, {}});
            layout.Encounters.push_back({459, 10901, "Lorekeeper Polkelt", 274.877f, 1.33366f, 85.3117f, 3.22886f, "world.creature(map=289,id=10901)", false, {}, {}});
            layout.Encounters.push_back({460, 10507, "The Ravenian", 103.305f, -1.67752f, 75.2183f, 6.17846f, "world.creature(map=289,id=10507)", false, {}, {}});
            layout.Encounters.push_back({461, 10504, "Lord Alexei Barov", 178.724f, -91.0232f, 70.8568f, 1.64061f, "world.creature(map=289,id=10504)", false, {}, {}});
            layout.Encounters.push_back({462, 10502, "Lady Illucia Barov", 265.956f, 0.903429f, 75.3334f, 3.07178f, "world.creature(map=289,id=10502)", false, {}, {}});
            layout.Encounters.push_back({463, 1853, "Darkmaster Gandling", 180.771f, -5.4286f, 75.5702f, 1.29154f, "world.creature(map=289,id=1853)", false, {458, 462, 457, 461, 459, 460}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({175570, GateKind::Room, {451}, {}, "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp"});
        profile.Gates.push_back({177374, GateKind::Room, {463}, {}, "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp"});
        profile.Gates.push_back({175167, GateKind::Passage, {453}, {}, "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp"});
        profile.Gates.push_back({177371, GateKind::Room, {463}, {}, "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp"});
        profile.Gates.push_back({177373, GateKind::Room, {463}, {}, "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp"});
        profile.Gates.push_back({177372, GateKind::Room, {463}, {}, "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp"});
        profile.Gates.push_back({177376, GateKind::Room, {463}, {}, "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp"});
        profile.Gates.push_back({177377, GateKind::Room, {463}, {}, "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp"});
        profile.Gates.push_back({177375, GateKind::Room, {463}, {}, "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp"});
        profile.Interactions.push_back({175564, 0, 0, 0, 0, "Light the brazier to challenge the generated guardian on Kirtonos' balcony.", "src/server/scripts/EasternKingdoms/Scholomance/instance_scholomance.cpp", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 309;
        profile.Name = "Zul'Gurub";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Summoning tools and special optional event arenas require dedicated interaction adapters. Missing verified event anchors: High Priestess Arlokk.";
        profile.Source = "src/server/scripts/EasternKingdoms/ZulGurub/instance_zulgurub.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 3928;
            layout.EntranceX = -11916.1f;
            layout.EntranceY = -1230.53f;
            layout.EntranceZ = 92.5334f;
            layout.EntranceO = 4.71867f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=3928)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({784, 14507, "High Priest Venoxis", -12029.8f, -1707.93f, 39.413f, 3.71755f, "world.creature(map=309,id=14507)", false, {}, {}});
            layout.Encounters.push_back({785, 14517, "High Priestess Jeklik", -12291.9f, -1380.08f, 144.902f, 2.28638f, "world.creature(map=309,id=14517)", false, {}, {}});
            layout.Encounters.push_back({786, 14510, "High Priestess Mar'li", -12326.5f, -1577.11f, 133.588f, 4.81711f, "world.creature(map=309,id=14510)", false, {}, {}});
            layout.Encounters.push_back({787, 11382, "Bloodlord Mandokir", -12167.8f, -1927.25f, 153.73f, 3.76991f, "world.creature(map=309,id=11382)", false, {}, {}});
            layout.Encounters.push_back({788, 15083, "Edge of Madness", -11901.229f, -1906.366f, 65.358f, 0.942f, "instance_zulgurub.cpp:edgeOfMagnessSummonPos", true, {}, {}});
            layout.Encounters.push_back({789, 14509, "High Priest Thekal", -11700.8f, -1998.94f, 62.4163f, 1.6057f, "world.creature(map=309,id=14509)", false, {}, {}});
            layout.Encounters.push_back({790, 15114, "Gahz'ranka", -11688.5f, -1723.74f, -5.78f, 0.0f, "boss_gahzranka.cpp:119", true, {}, {}});
            layout.Encounters.push_back({791, 14515, "High Priestess Arlokk", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({792, 11380, "Jin'do the Hexxer", -11515.8f, -1275.48f, 79.6621f, 3.15905f, "world.creature(map=309,id=11380)", false, {}, {}});
            layout.Encounters.push_back({793, 14834, "Hakkar", -11787.4f, -1649.34f, 54.1017f, 4.76475f, "world.creature(map=309,id=14834)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({180497, GateKind::Room, {791}, {}, "src/server/scripts/EasternKingdoms/ZulGurub/instance_zulgurub.cpp:27"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 329;
        profile.Name = "Stratholme";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Live/undead entrance layouts and gauntlet gates require separate source-backed layouts. Missing verified event anchors: Balnazzar, Ramnstein the Gorger.";
        profile.Source = "src/server/scripts/EasternKingdoms/Stratholme/instance_stratholme.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 2214;
            layout.EntranceX = 3593.15f;
            layout.EntranceY = -3646.56f;
            layout.EntranceZ = 138.5f;
            layout.EntranceO = 5.33f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=2214)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({472, 10516, "The Unforgiven", 3706.78f, -3412.97f, 132.05f, 2.08f, "world.creature(map=329,id=10516)", false, {}, {}});
            layout.Encounters.push_back({473, 10558, "Hearthsinger Forresten", 3595.75f, -3509.93f, 137.501f, 5.74213f, "world.creature(map=329,id=10558)", false, {}, {}});
            layout.Encounters.push_back({474, 10808, "Timmy the Cruel", 3624.6f, -3188.0f, 130.579f, 2.99341f, "world.creature(map=329,id=10808)", false, {}, {}});
            layout.Encounters.push_back({475, 10997, "Cannon Master Willey", 3573.57f, -2937.31f, 125.085f, 3.78736f, "world.creature(map=329,id=10997)", false, {}, {}});
            layout.Encounters.push_back({476, 11032, "Malor the Zealous", 3621.07f, -3126.82f, 135.748f, 2.18166f, "world.creature(map=329,id=11032)", false, {}, {}});
            layout.Encounters.push_back({477, 10811, "Archivist Galford", 3455.96f, -3103.41f, 136.545f, 3.29655f, "world.creature(map=329,id=10811)", false, {}, {}});
            layout.Encounters.push_back({478, 10813, "Balnazzar", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({479, 10436, "Baroness Anastari", 3855.34f, -3715.75f, 148.175f, 1.27409f, "world.creature(map=329,id=10436)", false, {}, {}});
            layout.Encounters.push_back({480, 10437, "Nerub'enkan", 3854.98f, -3528.84f, 144.293f, 5.23599f, "world.creature(map=329,id=10437)", false, {}, {}});
            layout.Encounters.push_back({481, 10438, "Maleki the Pallid", 4035.81f, -3647.78f, 135.738f, 2.42601f, "world.creature(map=329,id=10438)", false, {}, {}});
            layout.Encounters.push_back({482, 10435, "Magistrate Barthilas", 3663.23f, -3619.14f, 137.984f, 5.34071f, "world.creature(map=329,id=10435)", false, {}, {}});
            layout.Encounters.push_back({483, 10439, "Ramnstein the Gorger", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({484, 10440, "Baron Rivendare", 4035.83f, -3336.31f, 115.144f, 4.67748f, "world.creature(map=329,id=10440)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 349;
        profile.Name = "Maraudon";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Rotgrip is a submerged swimming encounter: source Z is 6.73m above the verified floor and access requires water navigation. A verified generated swimming/shore arena adapter is required.";
        profile.Source = "src/server/scripts/Kalimdor/Maraudon/instance_maraudon.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 3133;
            layout.EntranceX = 1019.69f;
            layout.EntranceY = -458.31f;
            layout.EntranceZ = -43.43f;
            layout.EntranceO = 0.31f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=3133)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "Rotgrip is a submerged swimming encounter: source Z is 6.73m above the verified floor and access requires water navigation. A verified generated swimming/shore arena adapter is required.";
            layout.Encounters.push_back({422, 13282, "Noxxion", 1130.4f, -191.342f, -80.0014f, 4.64258f, "world.creature(map=349,id=13282)", false, {}, {}});
            layout.Encounters.push_back({423, 12258, "Razorlash", 978.887f, -10.152f, -62.5035f, 4.60767f, "world.creature(map=349,id=12258)", false, {}, {}});
            layout.Encounters.push_back({424, 12236, "Lord Vyletongue", 748.874f, -219.647f, -47.6926f, 3.1765f, "world.creature(map=349,id=12236)", false, {}, {}});
            layout.Encounters.push_back({425, 12225, "Celebras the Cursed", 726.106f, 77.9764f, -86.5913f, 6.00393f, "world.creature(map=349,id=12225)", false, {}, {}});
            layout.Encounters.push_back({426, 12203, "Landslide", 356.681f, -185.455f, -59.8156f, 3.45575f, "world.creature(map=349,id=12203)", false, {}, {}});
            layout.Encounters.push_back({427, 13601, "Tinkerer Gizlock", 134.902f, -313.731f, -173.555f, 6.07375f, "world.creature(map=349,id=13601)", false, {}, {}});
            layout.Encounters.push_back({428, 13596, "Rotgrip", 42.0826f, -65.9511f, -199.554f, 1.30956f, "world.creature(map=349,id=13596)", false, {}, {}});
            layout.Encounters.push_back({429, 12201, "Princess Theradras", 27.8981f, 83.1932f, -124.483f, 0.240237f, "world.creature(map=349,id=12201)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 389;
        profile.Name = "Ragefire Chasm";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Kalimdor/RagefireChasm/instance_ragefire_chasm.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 2230;
            layout.EntranceX = 3.81f;
            layout.EntranceY = -14.82f;
            layout.EntranceZ = -17.84f;
            layout.EntranceO = 4.39f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=2230)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({430, 11517, "Oggleflint", -147.548f, 38.7127f, -38.8039f, 4.39823f, "world.creature(map=389,id=11517)", false, {}, {}});
            layout.Encounters.push_back({431, 11520, "Taragaman the Hungerer", -244.743f, 150.085f, -18.7494f, 4.28461f, "world.creature(map=389,id=11520)", false, {}, {}});
            layout.Encounters.push_back({432, 11518, "Jergosh the Invoker", -376.811f, 209.224f, -21.801f, 5.91667f, "world.creature(map=389,id=11518)", false, {}, {}});
            layout.Encounters.push_back({433, 11519, "Bazzalan", -384.867f, 146.045f, 7.82184f, 2.51327f, "world.creature(map=389,id=11519)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 409;
        profile.Name = "Molten Core";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/EasternKingdoms/BlackrockMountain/MoltenCore/instance_molten_core.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 2886;
            layout.EntranceX = 1091.89f;
            layout.EntranceY = -466.985f;
            layout.EntranceZ = -105.084f;
            layout.EntranceO = 3.14159f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=2886)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({663, 12118, "Lucifron", 1037.02f, -986.342f, -181.516f, 5.93384f, "world.creature(map=409,id=12118)", false, {}, {}});
            layout.Encounters.push_back({664, 11982, "Magmadar", 1144.63f, -1020.48f, -185.663f, 2.93215f, "world.creature(map=409,id=11982)", false, {}, {}});
            layout.Encounters.push_back({665, 12259, "Gehennas", 898.074f, -545.87f, -203.405f, 4.81711f, "world.creature(map=409,id=12259)", false, {}, {}});
            layout.Encounters.push_back({666, 12057, "Garr", 691.018f, -498.387f, -214.266f, 6.02004f, "world.creature(map=409,id=12057)", false, {}, {}});
            layout.Encounters.push_back({667, 12264, "Shazzrah", 587.303f, -801.975f, -205.158f, 0.23952f, "world.creature(map=409,id=12264)", false, {}, {}});
            layout.Encounters.push_back({668, 12056, "Baron Geddon", 747.547f, -981.676f, -178.401f, 5.05888f, "world.creature(map=409,id=12056)", false, {}, {}});
            layout.Encounters.push_back({669, 12098, "Sulfuron Harbinger", 601.087f, -1179.11f, -195.882f, 1.5708f, "world.creature(map=409,id=12098)", false, {}, {}});
            layout.Encounters.push_back({670, 11988, "Golemagg the Incinerator", 793.248f, -998.265f, -206.762f, 6.12611f, "world.creature(map=409,id=11988)", false, {}, {}});
            layout.Encounters.push_back({671, 12018, "Majordomo Executus", 759.542f, -1173.43f, -118.974f, 3.3048f, "boss_majordomo_executus.cpp:MajordomoSummonPos", true, {663, 664, 665, 666, 667, 668, 669, 670}, {}});
            layout.Encounters.push_back({672, 11502, "Ragnaros", 848.933f, -812.875f, -229.601f, 4.046f, "boss_majordomo_executus.cpp:MajordomoRagnaros ground staging platform", true, {671}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 429;
        profile.Name = "Dire Maul";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Kalimdor/DireMaul/instance_dire_maul.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "East";
            layout.EntranceTriggerId = 3184;
            layout.EntranceX = -201.11f;
            layout.EntranceY = -328.66f;
            layout.EntranceZ = -2.72f;
            layout.EntranceO = 5.22f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=3184)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({343, 11490, "Zevrim Thornhoof", -34.983f, -448.0f, -37.8785f, 0.191986f, "world.creature(map=429,id=11490)", false, {}, {}});
            layout.Encounters.push_back({344, 13280, "Hydrospawn", 4.57887f, -438.407f, -59.954f, 0.0f, "world.creature(map=429,id=13280)", false, {}, {}});
            layout.Encounters.push_back({345, 14327, "Lethtendris", -5.45062f, -441.126f, 16.4179f, 0.531164f, "world.creature(map=429,id=14327)", false, {}, {}});
            layout.Encounters.push_back({346, 11492, "Alzzin the Wildshaper", 274.844f, -427.251f, -119.962f, 0.970313f, "world.creature(map=429,id=11492)", false, {343}, {176907}});
            profile.Layouts.push_back(std::move(layout));
        }
        {
            MapLayout layout;
            layout.Id = 2;
            layout.Name = "West";
            layout.EntranceTriggerId = 3186;
            layout.EntranceX = -62.9658f;
            layout.EntranceY = 159.867f;
            layout.EntranceZ = -3.46206f;
            layout.EntranceO = 3.14788f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=3186)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "West force field requires the five source pylon/guard events; adapter not yet approved.";
            layout.Encounters.push_back({347, 11488, "Illyanna Ravenoak", -84.3469f, 543.958f, 28.6151f, 0.838618f, "world.creature(map=429,id=11488)", false, {}, {}});
            layout.Encounters.push_back({348, 11487, "Magister Kalendris", 33.14f, 575.552f, -4.31052f, 4.53786f, "world.creature(map=429,id=11487)", false, {}, {}});
            layout.Encounters.push_back({349, 11496, "Immol'thar", -38.0807f, 812.44f, -29.4525f, 4.69494f, "world.creature(map=429,id=11496)", false, {}, {}});
            layout.Encounters.push_back({350, 11489, "Tendris Warpwood", 14.3925f, 475.848f, -23.3028f, 4.71239f, "world.creature(map=429,id=11489)", false, {}, {}});
            layout.Encounters.push_back({361, 11486, "Prince Tortheldrin", 132.626f, 625.913f, -48.3836f, 4.62512f, "world.creature(map=429,id=11486)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        {
            MapLayout layout;
            layout.Id = 3;
            layout.Name = "North";
            layout.EntranceTriggerId = 3189;
            layout.EntranceX = 255.249f;
            layout.EntranceY = -16.0561f;
            layout.EntranceZ = -2.58737f;
            layout.EntranceO = 4.7f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=3189)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({362, 14326, "Guard Mol'dar", 410.711f, -3.15041f, -24.558f, 5.28835f, "world.creature(map=429,id=14326)", false, {}, {}});
            layout.Encounters.push_back({363, 14322, "Stomper Kreeg", 491.231f, 97.3879f, -2.5004f, 4.03171f, "world.creature(map=429,id=14322)", false, {}, {}});
            layout.Encounters.push_back({364, 14321, "Guard Fengus", 356.795f, 258.306f, 11.6538f, 3.14258f, "world.creature(map=429,id=14321)", false, {}, {}});
            layout.Encounters.push_back({365, 14323, "Guard Slip'kik", 550.38f, 533.725f, -25.3185f, 3.92699f, "world.creature(map=429,id=14323)", false, {}, {}});
            layout.Encounters.push_back({366, 14325, "Captain Kromcrush", 627.59f, 481.721f, 29.4627f, 3.13558f, "world.creature(map=429,id=14325)", false, {}, {}});
            layout.Encounters.push_back({367, 14324, "Cho'Rush the Observer", 833.995f, 489.543f, 37.4015f, 3.21141f, "world.creature(map=429,id=14324)", false, {}, {}});
            layout.Encounters.push_back({368, 11501, "King Gordok", 828.074f, 480.751f, 37.318f, 3.184f, "world.creature(map=429,id=11501)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({176907, GateKind::Interaction, {}, {176907}, "world.smart_scripts14241 timed event, condition22/176907; native Ironbark passage adapted to the door ward"});
        profile.Gates.push_back({177220, GateKind::Passage, {346}, {}, "world.smart_scripts177220; Alzzin-completion exit"});
        profile.Gates.push_back({177217, GateKind::Passage, {362}, {}, "world.creature_loot_template14326 guarantees18268; generated Mol'dar completion unlocks the same inner door"});
        profile.Interactions.push_back({176907, 0, 343, 0, 0, "Ironbark's ward has faded. The conservatory passage opens.", "world.smart_scripts14241 + instance_dire_maul.cpp TYPE_EAST_WING_PROGRESS", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {179516}; // Fengus's Chest: native loot16523 contains only courtyard key18266.
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 469;
        profile.Name = "Blackwing Lair";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Suppression devices and Nefarian landing arena require a dedicated environment adapter. Missing verified event anchors: Nefarian.";
        profile.Source = "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/instance_blackwing_lair.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 3726;
            layout.EntranceX = -7673.03f;
            layout.EntranceY = -1106.08f;
            layout.EntranceZ = 396.651f;
            layout.EntranceO = 0.703353f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=3726)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({610, 12435, "Razorgore the Untamed", -7570.64f, -1090.02f, 413.56f, 2.18f, "world.creature(map=469,id=12435)", false, {}, {}});
            layout.Encounters.push_back({611, 13020, "Vaelastrasz the Corrupt", -7483.79f, -1015.99f, 408.652f, 4.69494f, "world.creature(map=469,id=13020)", false, {}, {}});
            layout.Encounters.push_back({612, 12017, "Broodlord Lashlayer", -7573.97f, -1034.39f, 449.34f, 3.83f, "world.creature(map=469,id=12017)", false, {}, {}});
            layout.Encounters.push_back({613, 11983, "Firemaw", -7520.24f, -1025.77f, 449.09f, 0.6f, "world.creature(map=469,id=11983)", false, {}, {}});
            layout.Encounters.push_back({614, 14601, "Ebonroc", -7358.19f, -994.32f, 477.35f, 3.69f, "world.creature(map=469,id=14601)", false, {}, {}});
            layout.Encounters.push_back({615, 11981, "Flamegor", -7407.94f, -1031.04f, 477.35f, 0.87f, "world.creature(map=469,id=11981)", false, {}, {}});
            layout.Encounters.push_back({616, 14020, "Chromaggus", -7515.34f, -1029.62f, 476.73f, 5.33f, "world.creature(map=469,id=14020)", false, {}, {}});
            layout.Encounters.push_back({617, 11583, "Nefarian", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({175946, GateKind::Passage, {610}, {}, "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/instance_blackwing_lair.cpp:35"});
        profile.Gates.push_back({175185, GateKind::Passage, {611}, {}, "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/instance_blackwing_lair.cpp:37"});
        profile.Gates.push_back({179365, GateKind::Passage, {612}, {}, "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/instance_blackwing_lair.cpp:38"});
        profile.Gates.push_back({179117, GateKind::Passage, {616}, {}, "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/instance_blackwing_lair.cpp:39"});
        profile.Gates.push_back({179117, GateKind::Room, {617}, {}, "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/instance_blackwing_lair.cpp:40"});
        profile.Gates.push_back({176966, GateKind::Room, {617}, {}, "src/server/scripts/EasternKingdoms/BlackrockMountain/BlackwingLair/instance_blackwing_lair.cpp:41"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 509;
        profile.Name = "Ruins of Ahn'Qiraj";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Kalimdor/RuinsOfAhnQiraj/instance_ruins_of_ahnqiraj.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4008;
            layout.EntranceX = -8429.74f;
            layout.EntranceY = 1512.14f;
            layout.EntranceZ = 31.9074f;
            layout.EntranceO = 2.58f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4008)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({718, 15348, "Kurinnaxx", -8822.2f, 1625.82f, 19.8057f, 3.88463f, "world.creature(map=509,id=15348)", false, {}, {}});
            layout.Encounters.push_back({719, 15341, "General Rajaxx", -9129.73f, 1602.5f, 26.5441f, 5.53269f, "world.creature(map=509,id=15341)", false, {}, {}});
            layout.Encounters.push_back({720, 15340, "Moam", -8845.52f, 2260.14f, 21.4697f, 4.64258f, "world.creature(map=509,id=15340)", false, {}, {}});
            layout.Encounters.push_back({721, 15370, "Buru the Gorger", -9235.98f, 1234.07f, -63.6578f, 5.89921f, "world.creature(map=509,id=15370)", false, {}, {}});
            layout.Encounters.push_back({722, 15369, "Ayamiss the Hunter", -9719.61f, 1514.75f, 27.5523f, 0.767945f, "world.creature(map=509,id=15369)", false, {}, {}});
            layout.Encounters.push_back({723, 15339, "Ossirian the Unscarred", -9502.8f, 2042.65f, 105.31f, 5.65487f, "world.creature(map=509,id=15339)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 531;
        profile.Name = "Ahn'Qiraj Temple";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Ouro ground arena and encounter-specific route transitions require a dedicated adapter. Missing verified event anchors: Ouro.";
        profile.Source = "src/server/scripts/Kalimdor/TempleOfAhnQiraj/instance_temple_of_ahnqiraj.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4010;
            layout.EntranceX = -8231.33f;
            layout.EntranceY = 2010.6f;
            layout.EntranceZ = 129.331f;
            layout.EntranceO = 0.929912f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4010)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({709, 15263, "The Prophet Skeram", -8346.05f, 2080.98f, 125.732f, 0.401426f, "world.creature(map=531,id=15263)", false, {}, {}});
            layout.Encounters.push_back({710, 15544, "Silithid Royalty", -8598.54f, 2165.3f, -4.01691f, 2.83f, "world.creature(map=531,id=15544)", false, {}, {}});
            layout.Encounters.push_back({711, 15516, "Battleguard Sartura", -8302.48f, 1657.66f, -29.8133f, 0.22f, "world.creature(map=531,id=15516)", false, {}, {}});
            layout.Encounters.push_back({712, 15510, "Fankriss the Unyielding", -8085.39f, 1196.72f, -91.97f, 0.62f, "world.creature(map=531,id=15510)", false, {}, {}});
            layout.Encounters.push_back({713, 15299, "Viscidus", -7992.36f, 908.19f, -52.62f, 1.68f, "world.creature(map=531,id=15299)", false, {}, {}});
            layout.Encounters.push_back({714, 15509, "Princess Huhuran", -8515.8f, 1693.65f, -90.4847f, 1.57f, "world.creature(map=531,id=15509)", false, {}, {}});
            layout.Encounters.push_back({715, 15275, "Twin Emperors", -9023.67f, 1176.24f, -104.226f, 0.767945f, "world.creature(map=531,id=15275)", false, {}, {}});
            layout.Encounters.push_back({716, 15517, "Ouro", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({717, 15727, "C'thun", -8578.65f, 1985.85f, 100.304f, 3.49066f, "world.creature(map=531,id=15727)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({180636, GateKind::Passage, {709}, {}, "src/server/scripts/Kalimdor/TempleOfAhnQiraj/instance_temple_of_ahnqiraj.cpp:44"});
        profile.Gates.push_back({180634, GateKind::Passage, {714}, {}, "src/server/scripts/Kalimdor/TempleOfAhnQiraj/instance_temple_of_ahnqiraj.cpp:45"});
        profile.Gates.push_back({180634, GateKind::Room, {715}, {}, "src/server/scripts/Kalimdor/TempleOfAhnQiraj/instance_temple_of_ahnqiraj.cpp:46"});
        profile.Gates.push_back({180635, GateKind::Passage, {715}, {}, "src/server/scripts/Kalimdor/TempleOfAhnQiraj/instance_temple_of_ahnqiraj.cpp:47"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 532;
        profile.Name = "Karazhan";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Opera/chess shared actors and terrace access require dedicated interaction adapters.";
        profile.Source = "src/server/scripts/EasternKingdoms/Karazhan/instance_karazhan.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4131;
            layout.EntranceX = -11100.0f;
            layout.EntranceY = -2003.98f;
            layout.EntranceZ = 49.8927f;
            layout.EntranceO = 0.577268f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4131)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({652, 16152, "Attumen the Huntsman", -11126.3f, -1929.11f, 49.329f, 1.69297f, "world.creature(map=532,id=16151)", true, {}, {}});
            layout.Encounters.push_back({653, 15687, "Moroes", -10982.7f, -1877.93f, 81.8119f, 4.62512f, "world.creature(map=532,id=15687)", false, {}, {}});
            layout.Encounters.push_back({654, 16457, "Maiden of the Virtue", -10945.9f, -2103.79f, 92.7942f, 0.872665f, "world.creature(map=532,id=16457)", false, {}, {}});
            layout.Encounters.push_back({655, 16812, "Opera Event", -10866.7f, -1781.03f, 90.5517f, 1.41372f, "world.creature(map=532,id=16812)", false, {}, {}});
            layout.Encounters.push_back({656, 15691, "The Curator", -11169.1f, -1908.56f, 165.765f, 3.81472f, "world.creature(map=532,id=15691)", false, {}, {}});
            layout.Encounters.push_back({657, 15688, "Terestian Illhoof", -11240.6f, -1704.27f, 179.32f, 0.663225f, "world.creature(map=532,id=15688)", false, {}, {}});
            layout.Encounters.push_back({658, 16524, "Shade of Aran", -11165.5f, -1911.71f, 232.009f, 2.29267f, "world.creature(map=532,id=16524)", false, {}, {}});
            layout.Encounters.push_back({659, 15689, "Netherspite", -11134.0f, -1582.82f, 278.794f, 4.47585f, "world.creature(map=532,id=15689)", false, {}, {}});
            layout.Encounters.push_back({660, 22520, "Chess Event", -11084.9f, -1911.71f, 221.153f, 0.10472f, "world.creature(map=532,id=22520)", false, {}, {}});
            layout.Encounters.push_back({661, 15690, "Prince Malchezaar", -10962.2f, -2018.73f, 275.443f, 3.1057f, "world.creature(map=532,id=15690)", false, {}, {}});
            layout.Encounters.push_back({662, 17225, "Nightbane", -11003.7f, -1760.19f, 140.253f, 0.296706f, "world.creature(map=532,id=17225)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({184274, GateKind::Room, {662}, {}, "src/server/scripts/EasternKingdoms/Karazhan/instance_karazhan.cpp:63"});
        profile.Gates.push_back({184280, GateKind::Room, {662}, {}, "src/server/scripts/EasternKingdoms/Karazhan/instance_karazhan.cpp:64"});
        profile.Gates.push_back({185134, GateKind::Room, {661}, {}, "src/server/scripts/EasternKingdoms/Karazhan/instance_karazhan.cpp:65"});
        profile.Gates.push_back({184277, GateKind::Passage, {660}, {}, "src/server/scripts/EasternKingdoms/Karazhan/instance_karazhan.cpp:66"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 533;
        profile.Name = "Naxxramas";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5192;
            layout.EntranceX = 3019.34f;
            layout.EntranceY = -3434.36f;
            layout.EntranceZ = 293.99f;
            layout.EntranceO = 6.27f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5192)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({695, 16028, "Patchwerk", 3256.36f, -3230.33f, 294.063f, 6.04746f, "world.creature(map=533,id=16028)", false, {}, {}});
            layout.Encounters.push_back({697, 15931, "Grobbulus", 3227.58f, -3378.3f, 311.326f, 2.22165f, "world.creature(map=533,id=15931)", false, {}, {}});
            layout.Encounters.push_back({699, 15932, "Gluth", 3283.09f, -3156.96f, 297.788f, 3.82227f, "world.creature(map=533,id=15932)", false, {}, {}});
            layout.Encounters.push_back({682, 15954, "Noth the Plaguebringer", 2671.65f, -3489.11f, 261.375f, 3.89492f, "world.creature(map=533,id=15954)", false, {}, {}});
            layout.Encounters.push_back({684, 15936, "Heigan the Unclean", 2793.86f, -3707.38f, 276.627f, 2.4f, "world.creature(map=533,id=15936)", false, {}, {}});
            layout.Encounters.push_back({686, 16011, "Loatheb", 2909.0f, -3997.41f, 274.188f, 1.5708f, "world.creature(map=533,id=16011)", false, {}, {}});
            layout.Encounters.push_back({674, 15956, "Anub'Rekhan", 3308.59f, -3476.29f, 287.161f, 3.19395f, "world.creature(map=533,id=15956)", false, {}, {}});
            layout.Encounters.push_back({678, 15953, "Grand Widow Faerlina", 3353.25f, -3620.1f, 261.08f, 4.72984f, "world.creature(map=533,id=15953)", false, {}, {}});
            layout.Encounters.push_back({680, 15952, "Maexxna", 3522.2587f, -3882.1697f, 294.541046f, 1.91986f, "instance_naxxramas.cpp Maexxna CircleBoundary center+(20,10); verified same-room VMAP/terrain combat floor and v20 ground route", false, {}, {}});
            layout.Encounters.push_back({701, 15928, "Thaddius", 3450.45f, -2931.42f, 312.091f, 5.49779f, "src/server/scripts/Northrend/Naxxramas/boss_thaddius.cpp:165 Stalagg ground platform; offline v20 route verified", true, {}, {}});
            layout.Encounters.push_back({689, 16061, "Instructor Razuvious", 2758.93f, -3107.12f, 267.685f, 3.93846f, "world.creature(map=533,id=16061)", false, {}, {}});
            layout.Encounters.push_back({691, 16060, "Gothik the Harvester", 2705.95f, -3412.45f, 267.688f, 2.19126f, "world.spell_target_position(ID=28026) native live-side combat floor; offline v20 route verified", true, {}, {}});
            layout.Encounters.push_back({693, 16065, "The Four Horsemen", 2517.62f, -2959.38f, 245.636f, 5.72468f, "world.creature(map=533,id=16065)", false, {}, {}});
            layout.Encounters.push_back({703, 15989, "Sapphiron", 3522.39f, -5236.78f, 137.709f, 4.50295f, "world.creature(map=533,id=15989)", false, {680, 701, 686, 693}, {}});
            layout.Encounters.push_back({706, 15990, "Kel'Thuzad", 3749.68f, -5114.06f, 142.115f, 2.93215f, "world.creature(map=533,id=15990)", false, {703}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({181123, GateKind::Passage, {695}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:110"});
        profile.Gates.push_back({181123, GateKind::Room, {697}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:111"});
        profile.Gates.push_back({181120, GateKind::Passage, {699}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:112"});
        profile.Gates.push_back({181121, GateKind::Passage, {699}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:113"});
        profile.Gates.push_back({181200, GateKind::Room, {682}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:114"});
        profile.Gates.push_back({181201, GateKind::Passage, {682}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:115"});
        profile.Gates.push_back({181202, GateKind::Passage, {682}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:116"});
        profile.Gates.push_back({181202, GateKind::Room, {684}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:117"});
        profile.Gates.push_back({181203, GateKind::Passage, {684}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:118"});
        profile.Gates.push_back({181241, GateKind::Passage, {684}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:119"});
        profile.Gates.push_back({181241, GateKind::Room, {686}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:120"});
        profile.Gates.push_back({181211, GateKind::Passage, {686}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:121"});
        profile.Gates.push_back({181231, GateKind::Passage, {686}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:122"});
        profile.Gates.push_back({181126, GateKind::Room, {674}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:123"});
        profile.Gates.push_back({181195, GateKind::Passage, {674}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:124"});
        profile.Gates.push_back({181235, GateKind::Room, {678}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:125"});
        profile.Gates.push_back({194022, GateKind::Passage, {678}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:126"});
        profile.Gates.push_back({181209, GateKind::Passage, {678}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:127"});
        profile.Gates.push_back({181209, GateKind::Room, {680}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:128"});
        profile.Gates.push_back({181212, GateKind::Passage, {680}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:129"});
        profile.Gates.push_back({181233, GateKind::Passage, {680}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:130"});
        profile.Gates.push_back({181121, GateKind::Room, {701}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:131"});
        profile.Gates.push_back({181213, GateKind::Passage, {701}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:132"});
        profile.Gates.push_back({181232, GateKind::Passage, {701}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:133"});
        profile.Gates.push_back({181124, GateKind::Room, {691}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:134"});
        profile.Gates.push_back({181170, GateKind::Room, {691}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:135"});
        profile.Gates.push_back({181125, GateKind::Passage, {691}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:136"});
        profile.Gates.push_back({181119, GateKind::Passage, {691}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:137"});
        profile.Gates.push_back({181119, GateKind::Room, {693}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:138"});
        profile.Gates.push_back({181210, GateKind::Passage, {693}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:139"});
        profile.Gates.push_back({181230, GateKind::Passage, {693}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:140"});
        profile.Gates.push_back({181228, GateKind::Room, {706}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp:141"});
        profile.Gates.push_back({181575, GateKind::Passage, {680}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp"});
        profile.Gates.push_back({181576, GateKind::Passage, {701}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp"});
        profile.Gates.push_back({181577, GateKind::Passage, {686}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp"});
        profile.Gates.push_back({181578, GateKind::Passage, {693}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp"});
        profile.Gates.push_back({181225, GateKind::Passage, {703}, {}, "src/server/scripts/Northrend/Naxxramas/instance_naxxramas.cpp"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 534;
        profile.Name = "The Battle for Mount Hyjal";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Two-camp waves and faction-base transitions require a dedicated event adapter.";
        profile.Source = "src/server/scripts/Kalimdor/CavernsOfTime/BattleForMountHyjal/instance_hyjal.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4311;
            layout.EntranceX = 5066.79f;
            layout.EntranceY = -1791.9f;
            layout.EntranceZ = 1321.65f;
            layout.EntranceO = 2.35619f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4311)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({618, 17767, "Rage Winterchill", 4936.22f, -1513.44f, 1327.19f, 4.10407f, "world.creature_summon_groups(summoner=534,group=8,entry=17767)", true, {}, {}});
            layout.Encounters.push_back({619, 17808, "Anetheron", 4938.75f, -1510.62f, 1327.08f, 4.17698f, "world.creature_summon_groups(summoner=534,group=17,entry=17808)", true, {}, {}});
            layout.Encounters.push_back({620, 17888, "Kaz'rogal", 5526.32f, -2449.31f, 1468.57f, 5.38635f, "world.creature_summon_groups(summoner=534,group=26,entry=17888)", true, {}, {}});
            layout.Encounters.push_back({621, 17842, "Azgalor", 5526.62f, -2449.26f, 1468.58f, 5.36069f, "world.creature_summon_groups(summoner=534,group=35,entry=17842)", true, {}, {}});
            layout.Encounters.push_back({622, 17968, "Archimonde", 5601.94f, -3446.28f, 1577.49f, 3.7001f, "world.creature(map=534,id=17968)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({182060, GateKind::Passage, {619}, {}, "src/server/scripts/Kalimdor/CavernsOfTime/BattleForMountHyjal/instance_hyjal.cpp:36"});
        profile.Gates.push_back({182061, GateKind::Passage, {621}, {}, "src/server/scripts/Kalimdor/CavernsOfTime/BattleForMountHyjal/instance_hyjal.cpp:37"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 540;
        profile.Name = "Hellfire Citadel: The Shattered Halls";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/HellfireCitadel/ShatteredHalls/instance_shattered_halls.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4151;
            layout.EntranceX = -40.8716f;
            layout.EntranceY = -19.7538f;
            layout.EntranceZ = -13.8065f;
            layout.EntranceO = 1.11133f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4151)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({408, 16807, "Grand Warlock Nethekurse", 172.663f, 289.61f, -8.11541f, 6.01108f, "world.creature(map=540,id=16807)", false, {}, {}});
            layout.Encounters.push_back({410, 16809, "Warbringer O'mrogg", 375.12f, 57.5781f, -7.21592f, 6.17847f, "world.creature(map=540,id=16809)", false, {}, {}});
            layout.Encounters.push_back({412, 16808, "Warchief Kargath Bladefist", 231.25f, -83.6449f, 5.02341f, 6.26573f, "world.creature(map=540,id=16808)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({182539, GateKind::Passage, {408}, {}, "src/server/scripts/Outland/HellfireCitadel/ShatteredHalls/instance_shattered_halls.cpp:38"});
        profile.Gates.push_back({182540, GateKind::Passage, {408}, {}, "src/server/scripts/Outland/HellfireCitadel/ShatteredHalls/instance_shattered_halls.cpp:39"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 542;
        profile.Name = "Hellfire Citadel: The Blood Furnace";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/HellfireCitadel/BloodFurnace/instance_blood_furnace.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4152;
            layout.EntranceX = -3.9967f;
            layout.EntranceY = 14.6363f;
            layout.EntranceZ = -44.8009f;
            layout.EntranceO = 4.88748f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4152)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({402, 17381, "The Maker", 327.17f, 137.816f, 9.61546f, 4.72121f, "world.creature(map=542,id=17381)", false, {}, {}});
            layout.Encounters.push_back({404, 17380, "Broggok", 455.336f, -1.82919f, 9.6299f, 1.43117f, "world.creature(map=542,id=17380)", false, {}, {}});
            layout.Encounters.push_back({406, 17377, "Keli'dan the Breaker", 326.503f, -86.0028f, -24.577f, 3.59538f, "world.creature(map=542,id=17377)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({181811, GateKind::Room, {402}, {}, "src/server/scripts/Outland/HellfireCitadel/BloodFurnace/instance_blood_furnace.cpp:25"});
        profile.Gates.push_back({181812, GateKind::Passage, {402}, {}, "src/server/scripts/Outland/HellfireCitadel/BloodFurnace/instance_blood_furnace.cpp:26"});
        profile.Gates.push_back({181822, GateKind::Room, {404}, {}, "src/server/scripts/Outland/HellfireCitadel/BloodFurnace/instance_blood_furnace.cpp:27"});
        profile.Gates.push_back({181819, GateKind::Passage, {404}, {}, "src/server/scripts/Outland/HellfireCitadel/BloodFurnace/instance_blood_furnace.cpp:28"});
        profile.Gates.push_back({181823, GateKind::Passage, {406}, {}, "src/server/scripts/Outland/HellfireCitadel/BloodFurnace/instance_blood_furnace.cpp:29"});
        profile.Gates.push_back({181766, GateKind::Passage, {406}, {}, "src/server/scripts/Outland/HellfireCitadel/BloodFurnace/instance_blood_furnace.cpp:30"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 543;
        profile.Name = "Hellfire Citadel: Ramparts";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "The final Vazruden event platform is disconnected in offline navigation; its generated ground arrival/route requires an explicit adapter.";
        profile.Source = "src/server/scripts/Outland/HellfireCitadel/HellfireRamparts/instance_hellfire_ramparts.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4150;
            layout.EntranceX = -1355.24f;
            layout.EntranceY = 1641.12f;
            layout.EntranceZ = 68.2491f;
            layout.EntranceO = 0.6687f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4150)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "The final Vazruden event platform is disconnected in offline navigation; its generated ground arrival/route requires an explicit adapter.";
            layout.Encounters.push_back({393, 17306, "Watchkeeper Gargolmar", -1187.19f, 1530.46f, 68.4997f, 2.40991f, "world.creature(map=543,id=17306)", false, {}, {}});
            layout.Encounters.push_back({395, 17308, "Omor the Unscarred", -1122.34f, 1718.41f, 89.4315f, 3.75246f, "world.creature(map=543,id=17308)", false, {}, {}});
            layout.Encounters.push_back({397, 17537, "Vazruden the Herald", -1378.46f, 1698.25f, 104.065f, 0.147869f, "world.creature(map=543,id=17307)", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 544;
        profile.Name = "Magtheridon's Lair";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/HellfireCitadel/MagtheridonsLair/instance_magtheridons_lair.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4153;
            layout.EntranceX = 187.843f;
            layout.EntranceY = 35.9232f;
            layout.EntranceZ = 67.9252f;
            layout.EntranceO = 4.79879f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4153)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({651, 17257, "Magtheridon", -18.7012f, 2.24051f, -0.320873f, 3.00197f, "world.creature(map=544,id=17257)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({183847, GateKind::Room, {651}, {}, "src/server/scripts/Outland/HellfireCitadel/MagtheridonsLair/instance_magtheridons_lair.cpp:30"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 545;
        profile.Name = "Coilfang: The Steamvault";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/CoilfangReservoir/SteamVault/instance_steam_vault.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4364;
            layout.EntranceX = -13.8425f;
            layout.EntranceY = 6.7542f;
            layout.EntranceZ = -4.2586f;
            layout.EntranceO = 0.0f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4364)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({315, 17797, "Hydromancer Thespia", 88.3971f, -316.111f, -7.78743f, 3.03687f, "world.creature(map=545,id=17797)", false, {}, {}});
            layout.Encounters.push_back({317, 17796, "Mekgineer Steamrigger", -330.083f, -121.506f, -7.98511f, 5.06145f, "world.creature(map=545,id=17796)", false, {}, {}});
            layout.Encounters.push_back({319, 17798, "Warlord Kalithresh", -95.4188f, -552.031f, 8.27027f, 1.44862f, "world.creature(map=545,id=17798)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({183049, GateKind::Interaction, {}, {184125, 184126}, "src/server/scripts/Outland/CoilfangReservoir/SteamVault/instance_steam_vault.cpp"});
        profile.Interactions.push_back({184125, 0, 315, 0, 0, "Activate the Hydromancer's access panel.", "src/server/scripts/Outland/CoilfangReservoir/SteamVault/instance_steam_vault.cpp", false});
        profile.Interactions.push_back({184126, 0, 317, 0, 0, "Activate the Mekgineer's access panel.", "src/server/scripts/Outland/CoilfangReservoir/SteamVault/instance_steam_vault.cpp", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 546;
        profile.Name = "Coilfang: The Underbog";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "The Ghazan aquatic arena exit is disconnected in offline navigation; a verified generated swim/drop transition is required.";
        profile.Source = "src/server/scripts/Outland/CoilfangReservoir/underbog/instance_the_underbog.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4363;
            layout.EntranceX = 9.71391f;
            layout.EntranceY = -16.2008f;
            layout.EntranceZ = -2.75334f;
            layout.EntranceO = 5.57082f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4363)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "The Ghazan aquatic arena exit is disconnected in offline navigation; a verified generated swim/drop transition is required.";
            layout.Encounters.push_back({321, 17770, "Hungarfen", -121.344f, -388.626f, 36.8659f, 1.39626f, "world.creature(map=546,id=17770)", false, {}, {}});
            layout.Encounters.push_back({323, 18105, "Ghaz'an", 193.68f, -425.001f, 43.536f, 4.91f, "world.creature(map=546,id=18105)", false, {}, {}});
            layout.Encounters.push_back({330, 17826, "Swamplord Musel'ek", 288.582f, -121.831f, 29.7033f, 6.07879f, "world.creature(map=546,id=17826)", false, {}, {}});
            layout.Encounters.push_back({332, 17882, "The Black Stalker", 143.432f, 9.12584f, 27.6458f, 4.2237f, "world.creature(map=546,id=17882)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 547;
        profile.Name = "Coilfang: The Slave Pens";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Required Slave Pens fall/swim transitions remain disconnected in offline navigation; generated group traversal needs an explicit proof or adapter.";
        profile.Source = "src/server/scripts/Outland/CoilfangReservoir/SlavePens/instance_the_slave_pens.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4365;
            layout.EntranceX = 120.101f;
            layout.EntranceY = -131.957f;
            layout.EntranceZ = -0.801547f;
            layout.EntranceO = 1.47574f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4365)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "Required Slave Pens fall/swim transitions remain disconnected in offline navigation; generated group traversal needs an explicit proof or adapter.";
            layout.Encounters.push_back({304, 17941, "Mennu the Betrayer", 49.4763f, -380.219f, 3.03558f, 3.17405f, "world.creature(map=547,id=17941)", false, {}, {}});
            layout.Encounters.push_back({305, 17991, "Rokmar the Crackler", 18.3212f, -448.448f, 3.0559f, 3.3803f, "world.creature(map=547,id=17991)", false, {}, {}});
            layout.Encounters.push_back({306, 17942, "Quagmirran", -281.096f, -667.138f, 9.40212f, 5.84685f, "world.creature(map=547,id=17942)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 548;
        profile.Name = "Coilfang: Serpentshrine Cavern";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Bridge console and submerged Lurker arena require a dedicated water/bridge adapter. Missing verified event anchors: The Lurker Below.";
        profile.Source = "src/server/scripts/Outland/CoilfangReservoir/SerpentShrine/instance_serpent_shrine.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4416;
            layout.EntranceX = 2.5343f;
            layout.EntranceY = -0.022318f;
            layout.EntranceZ = 821.727f;
            layout.EntranceO = 0.004512f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4416)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({623, 21216, "Hydross the Unstable", -239.843f, -366.494f, -0.74459f, 1.22173f, "world.creature(map=548,id=21216)", false, {}, {}});
            layout.Encounters.push_back({624, 21217, "The Lurker Below", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({625, 21215, "Leotheras the Blind", 376.543f, -438.631f, 29.6083f, 2.67035f, "world.creature(map=548,id=21215)", false, {}, {}});
            layout.Encounters.push_back({626, 21214, "Fathom-Lord Karathress", 456.869f, -539.741f, -7.46373f, 6.10865f, "world.creature(map=548,id=21214)", false, {}, {}});
            layout.Encounters.push_back({627, 21213, "Morogrim Tidewalker", 370.829f, -723.939f, -14.005f, 2.93215f, "world.creature(map=548,id=21213)", false, {}, {}});
            layout.Encounters.push_back({628, 21212, "Lady Vashj", 29.9902f, -922.409f, 42.9852f, 1.39626f, "world.creature(map=548,id=21212)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 550;
        profile.Name = "Tempest Keep";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/TempestKeep/Eye/instance_the_eye.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4470;
            layout.EntranceX = -10.8021f;
            layout.EntranceY = -1.15045f;
            layout.EntranceZ = -2.42833f;
            layout.EntranceO = 6.22821f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4470)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({730, 19514, "Al'ar", 331.0f, 0.01f, -2.38f, 0.0f, "src/server/scripts/Outland/TempestKeep/Eye/boss_alar.cpp alarPoints[POINT_MIDDLE] grounded phase2 arena", true, {}, {}});
            layout.Encounters.push_back({731, 19516, "Void Reaver", 424.235f, 403.475f, 14.9773f, 4.99164f, "world.creature(map=550,id=19516)", false, {}, {}});
            layout.Encounters.push_back({732, 18805, "High Astromancer Solarian", 432.74f, -373.645f, 18.0138f, 1.39626f, "world.creature(map=550,id=18805)", false, {}, {}});
            layout.Encounters.push_back({733, 19622, "Kael'thas Sunstrider", 795.408f, -1.60475f, 48.8118f, 3.14159f, "world.creature(map=550,id=19622)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({184324, GateKind::Room, {733}, {}, "src/server/scripts/Outland/TempestKeep/Eye/instance_the_eye.cpp:42"});
        profile.Gates.push_back({184325, GateKind::Room, {733}, {}, "src/server/scripts/Outland/TempestKeep/Eye/instance_the_eye.cpp:43"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 552;
        profile.Name = "Tempest Keep: The Arcatraz";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/TempestKeep/arcatraz/instance_arcatraz.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4468;
            layout.EntranceX = -1.23165f;
            layout.EntranceY = 0.0143459f;
            layout.EntranceZ = -0.204293f;
            layout.EntranceO = 0.0157123f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4468)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({495, 20870, "Zereketh the Unbound", 273.607f, -122.98f, -10.0399f, 2.98738f, "world.creature(map=552,id=20870)", false, {}, {}});
            layout.Encounters.push_back({497, 20885, "Dalliah the Doomsayer", 137.234f, 128.506f, 22.5245f, 1.01229f, "world.creature(map=552,id=20885)", false, {}, {}});
            layout.Encounters.push_back({499, 20886, "Wrath-Scryer Soccothrates", 136.2f, 168.31f, 22.5245f, 5.23599f, "world.creature(map=552,id=20886)", false, {}, {}});
            layout.Encounters.push_back({501, 20912, "Harbinger Skyriss", 445.763f, -191.639f, 44.64f, 1.6f, "arcatraz.cpp:546", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({184318, GateKind::Passage, {499}, {}, "src/server/scripts/Outland/TempestKeep/arcatraz/instance_arcatraz.cpp:24"});
        profile.Gates.push_back({184319, GateKind::Passage, {497}, {}, "src/server/scripts/Outland/TempestKeep/arcatraz/instance_arcatraz.cpp:25"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 553;
        profile.Name = "Tempest Keep: The Botanica";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/TempestKeep/botanica/instance_the_botanica.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4467;
            layout.EntranceX = 40.0395f;
            layout.EntranceY = -28.613f;
            layout.EntranceZ = -1.1189f;
            layout.EntranceO = 2.35856f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4467)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({504, 17976, "Commander Sarannis", 150.964f, 296.034f, -4.56771f, 2.35736f, "world.creature(map=553,id=17976)", false, {}, {}});
            layout.Encounters.push_back({506, 17975, "High Botanist Freywinn", 116.326f, 455.57f, -4.9414f, 3.38594f, "world.creature(map=553,id=17975)", false, {}, {}});
            layout.Encounters.push_back({508, 17978, "Thorngrin the Tender", 4.9486f, 596.578f, -15.0783f, 4.69494f, "world.creature(map=553,id=17978)", false, {}, {}});
            layout.Encounters.push_back({510, 17980, "Laj", -204.125f, 391.249f, -14.13185f, 0.0174533f, "world.creature(map=553,id=17980) grounded on local VMAP Tk_Atrium.wmo floor", false, {}, {}});
            layout.Encounters.push_back({512, 17977, "Warp Splinter", 63.8407f, 391.882f, -27.8938f, 3.21141f, "world.creature(map=553,id=17977)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 554;
        profile.Name = "Tempest Keep: The Mechanar";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/TempestKeep/Mechanar/instance_mechanar.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4469;
            layout.EntranceX = -28.906f;
            layout.EntranceY = 0.680314f;
            layout.EntranceZ = -1.81282f;
            layout.EntranceO = 0.0345509f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4469)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({1019710, 19710, "Gatewatcher Iron-Hand", 181.852f, -77.1169f, 0.00772764f, 3.48411f, "mechanar.h:DATA_GATEWATCHER_IRON_HAND;world.creature(map=554,id=19710)", false, {}, {}});
            layout.Encounters.push_back({1019218, 19218, "Gatewatcher Gyro-Kill", 85.5276f, 20.2005f, 15.0044f, 0.663225f, "mechanar.h:DATA_GATEWATCHER_GYROKILL;world.creature(map=554,id=19218)", false, {}, {}});
            layout.Encounters.push_back({514, 19219, "Mechano-Lord Capacitus", 208.226f, -13.0494f, -2.11654f, 3.36498f, "world.creature(map=554,id=19219)", false, {}, {}});
            layout.Encounters.push_back({516, 19221, "Nethermancer Sepethrea", 326.517f, 13.1959f, 27.9199f, 3.22886f, "world.creature(map=554,id=19221)", false, {}, {}});
            layout.Encounters.push_back({518, 19220, "Pathaleon the Calculator", 139.542f, 149.319f, 25.659f, 4.59022f, "world.creature(map=554,id=19220)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({184632, GateKind::Passage, {1019710}, {}, "src/server/scripts/Outland/TempestKeep/Mechanar/instance_mechanar.cpp"});
        profile.Gates.push_back({184322, GateKind::Passage, {1019218}, {}, "src/server/scripts/Outland/TempestKeep/Mechanar/instance_mechanar.cpp"});
        profile.Gates.push_back({184449, GateKind::Room, {516}, {}, "src/server/scripts/Outland/TempestKeep/Mechanar/instance_mechanar.cpp:26"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 555;
        profile.Name = "Auchindoun: Shadow Labyrinth";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/Auchindoun/ShadowLabyrinth/instance_shadow_labyrinth.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4407;
            layout.EntranceX = 0.488033f;
            layout.EntranceY = -0.215935f;
            layout.EntranceZ = -1.12788f;
            layout.EntranceO = 3.15888f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4407)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({255, 18731, "Ambassador Hellmaw", -156.675f, 4.98273f, 8.15639f, 4.67748f, "world.creature(map=555,id=18731)", false, {}, {}});
            layout.Encounters.push_back({256, 18667, "Blackheart the Inciter", -328.209f, -39.0554f, 12.6888f, 0.0174533f, "world.creature(map=555,id=18667)", false, {}, {}});
            layout.Encounters.push_back({257, 18732, "Grandmaster Vorpil", -253.548f, -263.646f, 17.1697f, 3.05433f, "world.creature(map=555,id=18732)", false, {}, {}});
            layout.Encounters.push_back({258, 18708, "Murmur", -157.895f, -497.322f, 15.8651f, 1.5625f, "world.creature(map=555,id=18708)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({183296, GateKind::Passage, {256}, {}, "src/server/scripts/Outland/Auchindoun/ShadowLabyrinth/instance_shadow_labyrinth.cpp:26"});
        profile.Gates.push_back({183295, GateKind::Passage, {257}, {}, "src/server/scripts/Outland/Auchindoun/ShadowLabyrinth/instance_shadow_labyrinth.cpp:27"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 556;
        profile.Name = "Auchindoun: Sethekk Halls";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/Auchindoun/SethekkHalls/instance_sethekk_halls.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4406;
            layout.EntranceX = -4.6811f;
            layout.EntranceY = -0.0930796f;
            layout.EntranceZ = 0.0062f;
            layout.EntranceO = 0.0353424f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4406)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({252, 18472, "Darkweaver Syth", -144.827f, 173.557f, 1.76865f, 0.0698132f, "world.creature(map=556,id=18472)", false, {}, {}});
            layout.Encounters.push_back({253, 23035, "Anzu", -87.61f, 287.84f, 26.5f, 2.33f, "world.smart_scripts(entryorguid=2185100,summon=23035)", true, {}, {}});
            layout.Encounters.push_back({254, 18473, "Talon King Ikiss", 44.7227f, 286.96f, 25.1521f, 3.97935f, "world.creature(map=556,id=18473)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({183398, GateKind::Passage, {254}, {}, "src/server/scripts/Outland/Auchindoun/SethekkHalls/instance_sethekk_halls.cpp:24"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 557;
        profile.Name = "Auchindoun: Mana-Tombs";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Optional Yor event arena still lacks a source-verified ground anchor. Missing verified event anchors: Yor.";
        profile.Source = "src/server/scripts/Outland/Auchindoun/ManaTombs/instance_mana_tombs.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4405;
            layout.EntranceX = 0.0191f;
            layout.EntranceY = 0.9478f;
            layout.EntranceZ = -0.9543f;
            layout.EntranceO = 3.03164f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4405)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({248, 18341, "Pandemonius", -67.9913f, -118.934f, -1.1978f, 3.91872f, "world.creature(map=557,id=18341)", false, {}, {}});
            layout.Encounters.push_back({249, 18343, "Tavarok", -321.717f, -222.183f, -0.777635f, 0.366519f, "world.creature(map=557,id=18343)", false, {}, {}});
            layout.Encounters.push_back({250, 22930, "Yor", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({251, 18344, "Nexus-Prince Shaffar", -184.366f, 9.33347f, 16.8174f, 2.94961f, "world.creature(map=557,id=18344)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 558;
        profile.Name = "Auchindoun: Auchenai Crypts";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/Auchindoun/AuchenaiCrypts/instance_auchenai_crypts.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4404;
            layout.EntranceX = -21.8975f;
            layout.EntranceY = 0.16f;
            layout.EntranceZ = -0.1206f;
            layout.EntranceO = 0.0353412f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4404)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({246, 18371, "Shirrak the Dead Watcher", -50.9133f, -163.133f, 26.3687f, 0.0185413f, "world.creature(map=558,id=18371)", false, {}, {}});
            layout.Encounters.push_back({247, 18373, "Exarch Maladaar", 68.1311f, -387.821f, 26.5891f, 3.18791f, "world.creature(map=558,id=18373)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 560;
        profile.Name = "The Escape From Durnholde";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Thrall escort/checkpoints and reset behavior require a dedicated escort adapter. Missing verified event anchors: Epoch Hunter, Captain Skarloc, Lieutenant Drake.";
        profile.Source = "src/server/scripts/Kalimdor/CavernsOfTime/EscapeFromDurnholdeKeep/instance_old_hillsbrad.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 0;
            layout.EntranceX = 0.0f;
            layout.EntranceY = 0.0f;
            layout.EntranceZ = 0.0f;
            layout.EntranceO = 0.0f;
            layout.EntranceSource = "";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({282, 18096, "Epoch Hunter", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({284, 17862, "Captain Skarloc", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({286, 17848, "Lieutenant Drake", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 564;
        profile.Name = "Black Temple";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4598;
            layout.EntranceX = 96.4462f;
            layout.EntranceY = 1002.35f;
            layout.EntranceZ = -86.9984f;
            layout.EntranceO = 6.15675f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4598)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({601, 22887, "High Warlord Naj'entus", 434.943f, 739.254f, 15.0699f, 1.6057f, "world.creature(map=564,id=22887)", false, {}, {}});
            layout.Encounters.push_back({602, 22898, "Supremus", 702.141f, 650.715f, 75.0493f, 1.50098f, "world.creature(map=564,id=22898)", false, {}, {}});
            layout.Encounters.push_back({603, 22841, "Shade of Akama", 449.595f, 401.194f, 118.621f, 0.0f, "world.creature(map=564,id=22841)", false, {}, {}});
            layout.Encounters.push_back({604, 22871, "Teron Gorefiend", 606.641f, 402.173f, 187.173f, 3.14159f, "world.creature(map=564,id=22871)", false, {}, {}});
            layout.Encounters.push_back({605, 22948, "Gurtogg Bloodboil", 744.302f, 277.077f, 63.8392f, 6.12611f, "world.creature(map=564,id=22948)", false, {}, {}});
            layout.Encounters.push_back({606, 23420, "Reliquary of Souls", 497.772f, 184.166f, 94.6049f, 4.67748f, "world.creature(map=564,id=22856)", true, {}, {}});
            layout.Encounters.push_back({607, 22947, "Mother Shahraz", 945.313f, 149.078f, 197.158f, 1.43117f, "world.creature(map=564,id=22947)", false, {}, {}});
            layout.Encounters.push_back({608, 23426, "The Illidari Council", 737.455f, 305.054f, 277.526f, 3.12414f, "world.creature(map=564,id=23426)", false, {}, {}});
            layout.Encounters.push_back({609, 22917, "Illidan Stormrage", 705.732f, 304.988f, 353.925f, 0.0f, "world.creature(map=564,id=22917)", false, {608}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({185483, GateKind::Passage, {601}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:29"});
        profile.Gates.push_back({185483, GateKind::Room, {602}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:30"});
        profile.Gates.push_back({185882, GateKind::Passage, {602}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:31"});
        profile.Gates.push_back({185478, GateKind::Room, {603}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:32"});
        profile.Gates.push_back({185480, GateKind::Room, {604}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:33"});
        profile.Gates.push_back({186153, GateKind::Room, {604}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:34"});
        profile.Gates.push_back({185892, GateKind::Passage, {605}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:35"});
        profile.Gates.push_back({185479, GateKind::Passage, {605}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:36"});
        profile.Gates.push_back({185479, GateKind::Passage, {604}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:37"});
        profile.Gates.push_back({185479, GateKind::Passage, {606}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:38"});
        profile.Gates.push_back({185482, GateKind::Passage, {607}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:39"});
        profile.Gates.push_back({185481, GateKind::Room, {608}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:40"});
        profile.Gates.push_back({186152, GateKind::Room, {608}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:41"});
        profile.Gates.push_back({186262, GateKind::Room, {609}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:42"});
        profile.Gates.push_back({186261, GateKind::Room, {609}, {}, "src/server/scripts/Outland/BlackTemple/instance_black_temple.cpp:43"});
        profile.Gates.push_back({185905, GateKind::Passage, {608}, {}, "instance_black_temple.cpp:150;boss_illidan.cpp:1003 Akama gate scene adapter"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 565;
        profile.Name = "Gruul's Lair";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Outland/GruulsLair/instance_gruuls_lair.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4535;
            layout.EntranceX = 62.7842f;
            layout.EntranceY = 35.462f;
            layout.EntranceZ = -3.9835f;
            layout.EntranceO = 1.41844f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4535)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({649, 18831, "High King Maulgar", 145.786f, 190.979f, -11.5417f, 3.68118f, "world.creature(map=565,id=18831)", false, {}, {}});
            layout.Encounters.push_back({650, 19044, "Gruul the Dragonkiller", 239.919f, 359.057f, -4.65222f, 3.01282f, "world.creature(map=565,id=19044)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({184468, GateKind::Passage, {649}, {}, "src/server/scripts/Outland/GruulsLair/instance_gruuls_lair.cpp:24"});
        profile.Gates.push_back({184662, GateKind::Room, {650}, {}, "src/server/scripts/Outland/GruulsLair/instance_gruuls_lair.cpp:25"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 568;
        profile.Name = "Zul'Aman";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Gong/start/prisoner timed events require a dedicated event adapter.";
        profile.Source = "src/server/scripts/EasternKingdoms/ZulAman/instance_zulaman.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4738;
            layout.EntranceX = 120.7f;
            layout.EntranceY = 1776.0f;
            layout.EntranceZ = 43.46f;
            layout.EntranceO = 4.7713f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4738)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({778, 23574, "Akil'zon", 376.353f, 1407.34f, 75.5313f, 3.45575f, "world.creature(map=568,id=23574)", false, {}, {}});
            layout.Encounters.push_back({779, 23576, "Nalorakk", 16.9616f, 1414.6f, 11.9265f, 6.23082f, "world.creature(map=568,id=23576)", false, {}, {}});
            layout.Encounters.push_back({780, 23578, "Jan'alai", -18.6421f, 1150.46f, 18.7947f, 3.19395f, "world.creature(map=568,id=23578)", false, {}, {}});
            layout.Encounters.push_back({781, 23577, "Halazzi", 370.257f, 1135.74f, 6.54913f, 4.76475f, "world.creature(map=568,id=23577)", false, {}, {}});
            layout.Encounters.push_back({782, 24239, "Hex Lord Malacrass", 117.363f, 923.569f, 33.9726f, 1.58825f, "world.creature(map=568,id=24239)", false, {}, {}});
            layout.Encounters.push_back({783, 23863, "Zul'jin", 119.981f, 674.245f, 51.8245f, 1.46608f, "world.creature(map=568,id=23863)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({186859, GateKind::Room, {783}, {}, "src/server/scripts/EasternKingdoms/ZulAman/instance_zulaman.cpp:51"});
        profile.Gates.push_back({186303, GateKind::Passage, {781}, {}, "src/server/scripts/EasternKingdoms/ZulAman/instance_zulaman.cpp:52"});
        profile.Gates.push_back({186304, GateKind::Room, {781}, {}, "src/server/scripts/EasternKingdoms/ZulAman/instance_zulaman.cpp:53"});
        profile.Gates.push_back({186858, GateKind::Room, {778}, {}, "src/server/scripts/EasternKingdoms/ZulAman/instance_zulaman.cpp:54"});
        profile.Gates.push_back({187035, GateKind::Passage, {778}, {}, "src/server/scripts/EasternKingdoms/ZulAman/instance_zulaman.cpp:55"});
        profile.Gates.push_back({187036, GateKind::Passage, {780}, {}, "src/server/scripts/EasternKingdoms/ZulAman/instance_zulaman.cpp:56"});
        profile.Gates.push_back({187037, GateKind::Passage, {781}, {}, "src/server/scripts/EasternKingdoms/ZulAman/instance_zulaman.cpp:57"});
        profile.Gates.push_back({186860, GateKind::Passage, {779}, {}, "src/server/scripts/EasternKingdoms/ZulAman/instance_zulaman.cpp:58"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 574;
        profile.Name = "Utgarde Keep";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4745;
            layout.EntranceX = 153.789f;
            layout.EntranceY = -86.548f;
            layout.EntranceZ = 12.551f;
            layout.EntranceO = 0.304f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4745)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({572, 23953, "Prince Keleseth", 193.121f, 197.492f, 40.815f, 0.174533f, "world.creature(map=574,id=23953)", false, {}, {}});
            layout.Encounters.push_back({574, 24201, "Skarvold & Dalronn", 112.023f, -40.2865f, 118.861f, 2.18166f, "world.creature(map=574,id=24201)", false, {}, {}});
            layout.Encounters.push_back({576, 23954, "Ingvar the Plunderer", 242.677f, -333.595f, 180.56f, 5.22671f, "world.creature(map=574,id=23954)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({186692, GateKind::Interaction, {}, {186688}, "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp"});
        profile.Gates.push_back({186609, GateKind::Interaction, {}, {186688}, "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp"});
        profile.Gates.push_back({186693, GateKind::Interaction, {}, {186689}, "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp"});
        profile.Gates.push_back({186610, GateKind::Interaction, {}, {186689}, "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp"});
        profile.Gates.push_back({186691, GateKind::Interaction, {}, {186690}, "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp"});
        profile.Gates.push_back({186611, GateKind::Interaction, {}, {186690}, "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp"});
        profile.Gates.push_back({186756, GateKind::Passage, {576}, {}, "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp"});
        profile.Gates.push_back({186694, GateKind::Passage, {576}, {}, "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp"});
        profile.Interactions.push_back({186688, 0, 0, 0, 0, "Operate the bellows to cool this forge.", "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp", false});
        profile.Interactions.push_back({186689, 0, 0, 0, 0, "Operate the bellows to cool this forge.", "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp", false});
        profile.Interactions.push_back({186690, 0, 0, 0, 0, "Operate the bellows to cool this forge.", "src/server/scripts/Northrend/UtgardeKeep/UtgardeKeep/instance_utgarde_keep.cpp", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 575;
        profile.Name = "Utgarde Pinnacle";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/UtgardeKeep/UtgardePinnacle/instance_utgarde_pinnacle.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4747;
            layout.EntranceX = 584.117f;
            layout.EntranceY = -327.974f;
            layout.EntranceZ = 110.138f;
            layout.EntranceO = 3.122f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4747)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({578, 26668, "Svala Sorrowgrave", 296.632f, -346.075f, 90.6307f, 4.60767f, "world.creature(map=575,id=29281)", true, {}, {191745}});
            layout.Encounters.push_back({580, 26687, "Gortok Palehoof", 320.791f, -453.145f, 104.806f, 3.14159f, "world.creature(map=575,id=26687)", false, {}, {188593}});
            layout.Encounters.push_back({582, 26693, "Skadi the Ruthless", 343.02f, -507.325f, 104.567f, 2.96706f, "world.creature(map=575,id=26693)", false, {}, {}});
            layout.Encounters.push_back({584, 26861, "King Ymiron", 392.835f, -286.809f, 109.284f, 4.7822f, "world.creature(map=575,id=26861)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({192173, GateKind::Passage, {582}, {}, "src/server/scripts/Northrend/UtgardeKeep/UtgardePinnacle/instance_utgarde_pinnacle.cpp"});
        profile.Gates.push_back({192174, GateKind::Passage, {584}, {}, "src/server/scripts/Northrend/UtgardeKeep/UtgardePinnacle/instance_utgarde_pinnacle.cpp"});
        profile.Interactions.push_back({188593, 0, 0, 0, 0, "Activate the sphere to awaken the generated guardian.", "src/server/scripts/Northrend/UtgardeKeep/UtgardePinnacle/instance_utgarde_pinnacle.cpp", false});
        profile.Interactions.push_back({191745, 0, 0, 0, 0, "Use the mirror to challenge the generated guardian.", "src/server/scripts/Northrend/UtgardeKeep/UtgardePinnacle/instance_utgarde_pinnacle.cpp", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 576;
        profile.Name = "The Nexus";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/Nexus/Nexus/instance_nexus.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4983;
            layout.EntranceX = 145.87f;
            layout.EntranceY = -10.554f;
            layout.EntranceZ = -16.636f;
            layout.EntranceO = 1.528f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4983)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({520, 26731, "Grand Magus Telestra", 494.727f, 89.1288f, -16.0413f, 6.02139f, "world.creature(map=576,id=26731)", false, {}, {}});
            layout.Encounters.push_back({522, 26763, "Anomalus", 637.67f, -289.121f, -9.13252f, 4.74729f, "world.creature(map=576,id=26763)", false, {}, {}});
            layout.Encounters.push_back({524, 26794, "Ormorok the Tree-Shaper", 264.959f, -225.415f, -9.01765f, 5.89921f, "world.creature(map=576,id=26794)", false, {}, {}});
            layout.Encounters.push_back({526, 26723, "Keristrasza", 301.454f, -5.45831f, -15.4808f, 3.12414f, "world.creature(map=576,id=26723)", false, {520, 522, 524}, {188526, 188527, 188528}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({188526, GateKind::Passage, {520}, {}, "src/server/scripts/Northrend/Nexus/Nexus/instance_nexus.cpp"});
        profile.Gates.push_back({188527, GateKind::Passage, {522}, {}, "src/server/scripts/Northrend/Nexus/Nexus/instance_nexus.cpp"});
        profile.Gates.push_back({188528, GateKind::Passage, {524}, {}, "src/server/scripts/Northrend/Nexus/Nexus/instance_nexus.cpp"});
        profile.Interactions.push_back({188526, 0, 520, 0, 0, "Release this containment sphere after defeating its guardian.", "src/server/scripts/Northrend/Nexus/Nexus/instance_nexus.cpp", false});
        profile.Interactions.push_back({188527, 0, 522, 0, 0, "Release this containment sphere after defeating its guardian.", "src/server/scripts/Northrend/Nexus/Nexus/instance_nexus.cpp", false});
        profile.Interactions.push_back({188528, 0, 524, 0, 0, "Release this containment sphere after defeating its guardian.", "src/server/scripts/Northrend/Nexus/Nexus/instance_nexus.cpp", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 578;
        profile.Name = "The Oculus";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Drake vehicle/platform travel requires a bot-safe transport adapter.";
        profile.Source = "src/server/scripts/Northrend/Nexus/Oculus/instance_oculus.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5246;
            layout.EntranceX = 1055.93f;
            layout.EntranceY = 986.85f;
            layout.EntranceZ = 361.07f;
            layout.EntranceO = 5.745f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5246)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({529, 27654, "Drakos the Interrogator", 947.794f, 1045.8f, 360.051f, 0.314159f, "world.creature(map=578,id=27654)", false, {}, {}});
            layout.Encounters.push_back({531, 27447, "Varos Cloudstrider", 1285.6f, 1070.36f, 439.515f, 3.57792f, "world.creature(map=578,id=27447)", false, {}, {}});
            layout.Encounters.push_back({533, 27655, "Mage-Lord Urom", 1177.47f, 937.722f, 527.405f, 2.21657f, "world.creature(map=578,id=27655)", false, {}, {}});
            layout.Encounters.push_back({535, 27656, "Ley-Guardian Eregos", 1077.04f, 1086.21f, 655.497f, 4.18879f, "world.creature(map=578,id=27656)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 580;
        profile.Name = "The Sunwell";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Source-profiled; native environment contract requires further adapter validation. Missing verified event anchors: Felmyst, M'uru.";
        profile.Source = "src/server/scripts/EasternKingdoms/SunwellPlateau/instance_sunwell_plateau.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4889;
            layout.EntranceX = 1790.65f;
            layout.EntranceY = 925.67f;
            layout.EntranceZ = 15.15f;
            layout.EntranceO = 3.1f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4889)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({724, 24892, "Kalecgos", 1704.22f, 924.758f, 53.1608f, 1.53589f, "world.creature(map=580,id=24850)", true, {}, {}});
            layout.Encounters.push_back({725, 24882, "Brutallus", 1463.83f, 611.512f, 21.57f, 1.62316f, "world.creature(map=580,id=24882)", false, {}, {}});
            layout.Encounters.push_back({726, 25038, "Felmyst", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({727, 25165, "Eredar Twins", 1813.98f, 625.911f, 33.4038f, 3.1492f, "world.creature(map=580,id=25165)", false, {}, {}});
            layout.Encounters.push_back({728, 25840, "M'uru", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({729, 25315, "Kil'jaeden", 1698.45f, 628.03f, 28.1989f, 0.331613f, "world.creature(map=580,id=25608)", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({187990, GateKind::Room, {728}, {}, "src/server/scripts/EasternKingdoms/SunwellPlateau/instance_sunwell_plateau.cpp:29"});
        profile.Gates.push_back({188118, GateKind::Passage, {728}, {}, "src/server/scripts/EasternKingdoms/SunwellPlateau/instance_sunwell_plateau.cpp:30"});
        profile.Gates.push_back({188523, GateKind::Room, {724}, {}, "src/server/scripts/EasternKingdoms/SunwellPlateau/instance_sunwell_plateau.cpp:31"});
        profile.Gates.push_back({188524, GateKind::Room, {724}, {}, "src/server/scripts/EasternKingdoms/SunwellPlateau/instance_sunwell_plateau.cpp:32"});
        profile.Gates.push_back({188421, GateKind::Room, {724}, {}, "src/server/scripts/EasternKingdoms/SunwellPlateau/instance_sunwell_plateau.cpp:33"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 585;
        profile.Name = "Magister's Terrace";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/EasternKingdoms/MagistersTerrace/instance_magisters_terrace.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4887;
            layout.EntranceX = 7.09f;
            layout.EntranceY = -0.45f;
            layout.EntranceZ = -2.8f;
            layout.EntranceO = 0.05f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4887)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({415, 24723, "Selin Fireheart", 242.075f, 0.300781f, 1.83991f, 3.19395f, "world.creature(map=585,id=24723)", false, {}, {}});
            layout.Encounters.push_back({417, 24744, "Vexallus", 231.367f, -214.346f, -6.32328f, 1.51844f, "world.creature(map=585,id=24744)", false, {}, {}});
            layout.Encounters.push_back({419, 24560, "Priestess Delrissa", 126.901f, 19.1547f, -19.9215f, 4.74729f, "world.creature(map=585,id=24560)", false, {}, {}});
            layout.Encounters.push_back({421, 24664, "Kael'thas Sunstrider", 148.549f, 186.981f, -16.6441f, 4.74729f, "world.creature(map=585,id=24664)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({187979, GateKind::Passage, {415}, {}, "src/server/scripts/EasternKingdoms/MagistersTerrace/instance_magisters_terrace.cpp:47"});
        profile.Gates.push_back({188065, GateKind::Room, {415}, {}, "src/server/scripts/EasternKingdoms/MagistersTerrace/instance_magisters_terrace.cpp:48"});
        profile.Gates.push_back({187896, GateKind::Passage, {417}, {}, "src/server/scripts/EasternKingdoms/MagistersTerrace/instance_magisters_terrace.cpp:49"});
        profile.Gates.push_back({187770, GateKind::Passage, {419}, {}, "src/server/scripts/EasternKingdoms/MagistersTerrace/instance_magisters_terrace.cpp:50"});
        profile.Gates.push_back({188064, GateKind::Room, {421}, {}, "src/server/scripts/EasternKingdoms/MagistersTerrace/instance_magisters_terrace.cpp:51"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 595;
        profile.Name = "The Culling of Stratholme";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Arthas escort/waves/time-event doors require a dedicated event adapter. Missing verified event anchors: Meathook, Salram the Fleshcrafter, Chrono-Lord Epoch, Mal'ganis.";
        profile.Source = "src/server/scripts/Kalimdor/CavernsOfTime/CullingOfStratholme/instance_culling_of_stratholme.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 0;
            layout.EntranceX = 0.0f;
            layout.EntranceY = 0.0f;
            layout.EntranceZ = 0.0f;
            layout.EntranceO = 0.0f;
            layout.EntranceSource = "";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({297, 26529, "Meathook", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({298, 26530, "Salram the Fleshcrafter", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({299, 26532, "Chrono-Lord Epoch", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({300, 0, "Mal'ganis", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 598;
        profile.Name = "Sunwell Fix (Unused)";
        profile.Status = MapSupport::Excluded;
        profile.Reason = "Unused/development DBC map without instance source.";
        profile.Source = "";
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 599;
        profile.Name = "Halls of Stone";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/Ulduar/HallsOfStone/instance_halls_of_stone.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5010;
            layout.EntranceX = 1153.24f;
            layout.EntranceY = 806.164f;
            layout.EntranceZ = 195.937f;
            layout.EntranceO = 4.715f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5010)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({564, 27977, "Krystallus", 1008.56f, 759.914f, 208.706f, 2.56563f, "world.creature(map=599,id=27977)", false, {}, {}});
            layout.Encounters.push_back({566, 27975, "Maiden of Grief", 842.632f, 666.047f, 190.116f, 0.0f, "world.creature(map=599,id=27975)", false, {}, {}});
            layout.Encounters.push_back({568, 28070, "Tribunal of Ages", 917.253f, 351.925f, 203.69878f, 0.0f, "brann_bronzebeard.cpp:735 POINT_TRIBUNAL_LORE ground arena", true, {}, {193907}});
            layout.Encounters.push_back({570, 27978, "Sjonnir the Ironshaper", 1295.21f, 667.157f, 189.691f, 3.19395f, "world.creature(map=599,id=27978)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({191295, GateKind::Room, {568}, {}, "src/server/scripts/Northrend/Ulduar/HallsOfStone/instance_halls_of_stone.cpp"});
        profile.Gates.push_back({191296, GateKind::Interaction, {}, {193906}, "src/server/scripts/Northrend/Ulduar/HallsOfStone/instance_halls_of_stone.cpp"});
        profile.Gates.push_back({191671, GateKind::Passage, {568}, {}, "src/server/scripts/Northrend/Ulduar/HallsOfStone/instance_halls_of_stone.cpp"});
        profile.Gates.push_back({191670, GateKind::Passage, {568}, {}, "src/server/scripts/Northrend/Ulduar/HallsOfStone/instance_halls_of_stone.cpp"});
        profile.Gates.push_back({191669, GateKind::Passage, {568}, {}, "src/server/scripts/Northrend/Ulduar/HallsOfStone/instance_halls_of_stone.cpp"});
        profile.Gates.push_back({191527, GateKind::Passage, {568}, {}, "src/server/scripts/Northrend/Ulduar/HallsOfStone/instance_halls_of_stone.cpp"});
        profile.Interactions.push_back({193907, 0, 0, 0, 0, "Activate the Tribunal console to awaken this expedition's guardian.", "src/server/scripts/Northrend/Ulduar/HallsOfStone/instance_halls_of_stone.cpp", false});
        profile.Interactions.push_back({193906, 0, 568, 0, 0, "The Tribunal is defeated. Activate Sjonnir's access console.", "src/server/scripts/Northrend/Ulduar/HallsOfStone/instance_halls_of_stone.cpp", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 600;
        profile.Name = "Drak'Tharon Keep";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/DraktharonKeep/instance_drak_tharon_keep.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 4998;
            layout.EntranceX = -517.343f;
            layout.EntranceY = -487.976f;
            layout.EntranceZ = 11.01f;
            layout.EntranceO = 4.831f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=4998)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({370, 26630, "Trollgore", -266.176f, -660.147f, 26.511f, 0.0f, "world.creature(map=600,id=26630)", false, {}, {}});
            layout.Encounters.push_back({372, 26631, "Novos the Summoner", -379.27f, -737.728f, 27.3133f, 4.45059f, "world.creature(map=600,id=26631)", false, {}, {}});
            layout.Encounters.push_back({374, 27483, "King Dred", -544.874f, -696.974f, 30.2951f, 4.06062f, "world.creature(map=600,id=27483)", false, {}, {}});
            layout.Encounters.push_back({376, 26632, "The Prophet Tharon'ja", -236.826f, -675.405f, 131.948f, 4.76475f, "world.creature(map=600,id=26632)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({189299, GateKind::Room, {372}, {}, "src/server/scripts/Northrend/DraktharonKeep/instance_drak_tharon_keep.cpp"});
        profile.Gates.push_back({189300, GateKind::Room, {372}, {}, "src/server/scripts/Northrend/DraktharonKeep/instance_drak_tharon_keep.cpp"});
        profile.Gates.push_back({189301, GateKind::Room, {372}, {}, "src/server/scripts/Northrend/DraktharonKeep/instance_drak_tharon_keep.cpp"});
        profile.Gates.push_back({189302, GateKind::Room, {372}, {}, "src/server/scripts/Northrend/DraktharonKeep/instance_drak_tharon_keep.cpp"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 601;
        profile.Name = "Azjol-Nerub";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Hadronox to Anubarak uses a required descent outside the static walking graph; generated bot-safe descent must be adapted and verified.";
        profile.Source = "src/server/scripts/Northrend/AzjolNerub/AzjolNerub/instance_azjol_nerub.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5117;
            layout.EntranceX = 413.314f;
            layout.EntranceY = 795.968f;
            layout.EntranceZ = 831.351f;
            layout.EntranceO = 5.5f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5117)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "Hadronox to Anubarak uses a required descent outside the static walking graph; generated bot-safe descent must be adapted and verified.";
            layout.Encounters.push_back({264, 28684, "Krik'thir the Gatewatcher", 529.56f, 646.233f, 777.408f, 1.53589f, "world.creature(map=601,id=28684)", false, {}, {}});
            layout.Encounters.push_back({265, 28921, "Hadronox", 522.531f, 544.911f, 674.679f, 5.63362f, "world.creature(map=601,id=28921)", false, {}, {}});
            layout.Encounters.push_back({266, 29120, "Anub'arak", 551.018f, 248.278f, 223.972f, 1.5708f, "world.creature(map=601,id=29120)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({192395, GateKind::Passage, {264}, {}, "src/server/scripts/Northrend/AzjolNerub/AzjolNerub/instance_azjol_nerub.cpp:29"});
        profile.Gates.push_back({192396, GateKind::Room, {266}, {}, "src/server/scripts/Northrend/AzjolNerub/AzjolNerub/instance_azjol_nerub.cpp:30"});
        profile.Gates.push_back({192397, GateKind::Room, {266}, {}, "src/server/scripts/Northrend/AzjolNerub/AzjolNerub/instance_azjol_nerub.cpp:31"});
        profile.Gates.push_back({192398, GateKind::Room, {266}, {}, "src/server/scripts/Northrend/AzjolNerub/AzjolNerub/instance_azjol_nerub.cpp:32"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 602;
        profile.Name = "Halls of Lightning";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/Ulduar/HallsOfLightning/instance_halls_of_lightning.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5093;
            layout.EntranceX = 1331.47f;
            layout.EntranceY = 259.619f;
            layout.EntranceZ = 53.398f;
            layout.EntranceO = 4.772f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5093)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({556, 28586, "General Bjarngrim", 1262.0f, -26.9f, 33.5f, 4.7273f, "world.creature(map=602,id=28586)", false, {}, {}});
            layout.Encounters.push_back({558, 28587, "Volkhan", 1332.38f, -102.078f, 56.801f, 2.07694f, "world.creature(map=602,id=28587)", false, {}, {}});
            layout.Encounters.push_back({560, 28546, "Ionar", 1081.99f, -261.809f, 61.2913f, 0.017453f, "world.creature(map=602,id=28546)", false, {}, {}});
            layout.Encounters.push_back({562, 28923, "Loken", 1186.47f, 33.8305f, 60.8132f, 3.15905f, "world.creature(map=602,id=28923)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({191325, GateKind::Passage, {558}, {}, "src/server/scripts/Northrend/Ulduar/HallsOfLightning/instance_halls_of_lightning.cpp:27"});
        profile.Gates.push_back({191326, GateKind::Passage, {560}, {}, "src/server/scripts/Northrend/Ulduar/HallsOfLightning/instance_halls_of_lightning.cpp:28"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 603;
        profile.Name = "Ulduar";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Vehicle entrance, tram, lifts and keeper teleporters require explicit transport/layout adapters. Missing verified event anchors: Yogg-Saron, Algalon the Observer.";
        profile.Source = "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5379;
            layout.EntranceX = -914.041f;
            layout.EntranceY = -148.98f;
            layout.EntranceZ = 463.137f;
            layout.EntranceO = 6.28f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5379)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({758, 33113, "Flame Leviathan", 420.728f, -15.3721f, 409.804f, 3.05873f, "world.creature(map=603,id=33113)", false, {}, {}});
            layout.Encounters.push_back({759, 33118, "Ignis the Furnace Master", 586.542f, 378.798f, 360.923f, 4.7822f, "world.creature(map=603,id=33118)", false, {}, {}});
            layout.Encounters.push_back({760, 33186, "Razorscale", 588.0f, -178.0f, 490.0f, 1.6f, "world.creature(map=603,id=33186)", false, {}, {}});
            layout.Encounters.push_back({761, 33293, "XT-002 Deconstructor", 886.275f, -12.0545f, 409.602f, 3.12941f, "world.creature(map=603,id=33293)", false, {}, {}});
            layout.Encounters.push_back({762, 32867, "The Iron Council", 1587.18f, 121.027f, 427.268f, -0.905341f, "world.creature(map=603,id=32867)", false, {}, {}});
            layout.Encounters.push_back({763, 32930, "Kologarn", 1797.15f, -24.4027f, 448.741f, 3.1935f, "world.creature(map=603,id=32930)", false, {}, {}});
            layout.Encounters.push_back({764, 33515, "Auriaya", 1938.74f, 42.0643f, 411.519f, 1.81816f, "world.creature(map=603,id=33515)", false, {}, {}});
            layout.Encounters.push_back({765, 32845, "Hodir", 2000.85f, -204.335f, 432.758f, 4.71239f, "world.creature(map=603,id=32845)", false, {}, {}});
            layout.Encounters.push_back({766, 32865, "Thorim", 2131.02f, -297.65f, 438.331f, 1.69297f, "world.creature(map=603,id=32865)", false, {}, {}});
            layout.Encounters.push_back({767, 32906, "Freya", 2338.46f, -52.3255f, 425.552f, 3.1765f, "world.creature(map=603,id=32906)", false, {}, {}});
            layout.Encounters.push_back({768, 33432, "Mimiron", 2744.65f, 2569.46f, 364.397f, 3.14159f, "world.creature(map=603,id=33432)", false, {}, {}});
            layout.Encounters.push_back({769, 33271, "General Vezax", 1852.78f, 81.3856f, 342.461f, 1.65806f, "world.creature(map=603,id=33271)", false, {}, {}});
            layout.Encounters.push_back({770, 33288, "Yogg-Saron", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({771, 32871, "Algalon the Observer", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({194630, GateKind::Room, {758}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:33"});
        profile.Gates.push_back({194905, GateKind::Passage, {758}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:34"});
        profile.Gates.push_back({194631, GateKind::Room, {761}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:35"});
        profile.Gates.push_back({194554, GateKind::Room, {762}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:36"});
        profile.Gates.push_back({194556, GateKind::Passage, {762}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:37"});
        profile.Gates.push_back({194776, GateKind::Room, {768}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:38"});
        profile.Gates.push_back({194774, GateKind::Room, {768}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:39"});
        profile.Gates.push_back({194775, GateKind::Room, {768}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:40"});
        profile.Gates.push_back({194442, GateKind::Room, {765}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:41"});
        profile.Gates.push_back({194441, GateKind::Passage, {765}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:42"});
        profile.Gates.push_back({194634, GateKind::Passage, {765}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:43"});
        profile.Gates.push_back({194255, GateKind::Passage, {765}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:44"});
        profile.Gates.push_back({194255, GateKind::Passage, {768}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:45"});
        profile.Gates.push_back({194255, GateKind::Passage, {766}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:46"});
        profile.Gates.push_back({194255, GateKind::Passage, {767}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:47"});
        profile.Gates.push_back({194750, GateKind::Passage, {769}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:48"});
        profile.Gates.push_back({194910, GateKind::Room, {771}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:51"});
        profile.Gates.push_back({194715, GateKind::Room, {771}, {}, "src/server/scripts/Northrend/Ulduar/Ulduar/instance_ulduar.cpp:52"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 604;
        profile.Name = "Gundrak";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5206;
            layout.EntranceX = 1882.32f;
            layout.EntranceY = 631.027f;
            layout.EntranceZ = 176.696f;
            layout.EntranceO = 3.14159f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5206)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({384, 29304, "Slad'ran", 1775.13f, 674.981f, 129.3f, 1.67552f, "world.creature(map=604,id=29304)", false, {}, {}});
            layout.Encounters.push_back({386, 29573, "Drakkari Colossus", 1672.96f, 743.488f, 143.338f, 3.12414f, "world.creature(map=604,id=29307)", true, {}, {}});
            layout.Encounters.push_back({388, 29305, "Moorabi", 1772.47f, 809.537f, 129.3f, 4.72984f, "world.creature(map=604,id=29305)", false, {}, {}});
            layout.Encounters.push_back({390, 29306, "Gal'darah", 1914.75f, 743.654f, 136.579f, 0.017453f, "world.creature(map=604,id=29306)", false, {}, {}});
            layout.Encounters.push_back({1029932, 29932, "Eck the Ferocious", 1642.712f, 934.646f, 107.205f, 0.767f, "boss_eck.cpp:EckHomePosition (native combat arena after intro)", true, {388}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({192632, GateKind::Passage, {388}, {}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp:26"});
        profile.Gates.push_back({192569, GateKind::Passage, {1029932}, {}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp:27"});
        profile.Gates.push_back({192568, GateKind::Room, {390}, {}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp:28"});
        profile.Gates.push_back({193208, GateKind::Passage, {390}, {}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp:29"});
        profile.Gates.push_back({193209, GateKind::Passage, {390}, {}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp:30"});
        profile.Gates.push_back({193188, GateKind::Interaction, {}, {192518, 192519, 192520}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp"});
        profile.Gates.push_back({192633, GateKind::Interaction, {}, {192518, 192519, 192520}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp"});
        profile.Gates.push_back({192564, GateKind::Interaction, {}, {192518, 192519, 192520}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp"});
        profile.Gates.push_back({192565, GateKind::Interaction, {}, {192518, 192519, 192520}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp"});
        profile.Gates.push_back({192566, GateKind::Interaction, {}, {192518, 192519, 192520}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp"});
        profile.Gates.push_back({192567, GateKind::Interaction, {}, {192518, 192519, 192520}, "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp"});
        profile.Interactions.push_back({192518, 0, 384, 0, 0, "Activate the altar. All three altars lower the bridge to Gal'darah.", "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp", false});
        profile.Interactions.push_back({192519, 0, 388, 0, 0, "Activate the altar. All three altars lower the bridge to Gal'darah.", "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp", false});
        profile.Interactions.push_back({192520, 0, 386, 0, 0, "Activate the altar. All three altars lower the bridge to Gal'darah.", "src/server/scripts/Northrend/Gundrak/instance_gundrak.cpp", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 608;
        profile.Name = "Violet Hold";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Prisoner alternatives/cells/portal waves require a dedicated wave director.";
        profile.Source = "src/server/scripts/Northrend/VioletHold/instance_violet_hold.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5209;
            layout.EntranceX = 1808.82f;
            layout.EntranceY = 803.93f;
            layout.EntranceZ = 44.364f;
            layout.EntranceO = 6.282f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5209)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({542, 29315, "First Prisoner", 1871.46f, 871.036f, 43.4152f, 5.11381f, "world.creature(map=608,id=29315)", false, {}, {}});
            layout.Encounters.push_back({544, 29316, "Second Prisoner", 1893.9f, 728.126f, 47.7502f, 1.6057f, "world.creature(map=608,id=29316)", false, {}, {}});
            layout.Encounters.push_back({546, 31134, "Cyanigosa", 1892.29126f, 805.696838f, 38.438862f, 3.139621f, "violet_hold.h:MiddleRoomLocation (Cyanigosa landed arena)", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 615;
        profile.Name = "The Obsidian Sanctum";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Drake and Sartharion arena routes require magma/unsafe terrain outside the bot-safe navigation graph; safe generated routes need an explicit adapter.";
        profile.Source = "src/server/scripts/Northrend/ChamberOfAspects/ObsidianSanctum/instance_obsidian_sanctum.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5243;
            layout.EntranceX = 3228.58f;
            layout.EntranceY = 385.86f;
            layout.EntranceZ = 65.549f;
            layout.EntranceO = 1.578f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5243)";
            layout.Status = MapSupport::SourceProfiled;
            layout.Reason = "Drake and Sartharion arena routes require magma/unsafe terrain outside the bot-safe navigation graph; safe generated routes need an explicit adapter.";
            layout.Encounters.push_back({737, 30452, "Tenebron", 3239.07f, 657.235f, 86.8775f, 4.74729f, "world.creature(map=615,id=30452)", false, {}, {}});
            layout.Encounters.push_back({739, 30451, "Shadron", 3363.06f, 525.28f, 98.362f, 4.76475f, "world.creature(map=615,id=30451)", false, {}, {}});
            layout.Encounters.push_back({741, 30449, "Vesperon", 3145.68f, 520.71f, 89.7f, 4.64258f, "world.creature(map=615,id=30449)", false, {}, {}});
            layout.Encounters.push_back({743, 28860, "Sartharion", 3246.57f, 551.263f, 58.6164f, 4.66003f, "world.creature(map=615,id=28860)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 616;
        profile.Name = "The Eye of Eternity";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "No standalone VMAP tree; aerial/vehicle platform requires a dedicated geometry adapter.";
        profile.Source = "src/server/scripts/Northrend/Nexus/EyeOfEternity/instance_eye_of_eternity.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5290;
            layout.EntranceX = 728.055f;
            layout.EntranceY = 1329.03f;
            layout.EntranceZ = 275.0f;
            layout.EntranceO = 5.51524f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5290)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({735, 28859, "Malygos", 747.61f, 1393.43f, 295.972f, 3.03832f, "world.creature(map=616,id=28859)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 619;
        profile.Name = "Ahn'kahet: The Old Kingdom";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/AzjolNerub/ahnkahet/instance_ahnkahet.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5215;
            layout.EntranceX = 333.351f;
            layout.EntranceY = -1109.94f;
            layout.EntranceZ = 69.772f;
            layout.EntranceO = 0.553f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5215)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({259, 29309, "Elder Nadox", 679.892f, -905.467f, 25.6978f, 3.66519f, "world.creature(map=619,id=29309)", false, {}, {}});
            layout.Encounters.push_back({260, 29308, "Prince Taldaram", 528.734f, -845.998f, 11.5426f, 0.680678f, "boss_prince_taldaram.cpp ACTION_REMOVE_PRISON ground landing; v20 local ground projection", true, {}, {193093, 193094}});
            layout.Encounters.push_back({261, 29310, "Jedoga Shadowseeker", 372.330994f, -705.278015f, -16.179716f, 5.42797f, "boss_jedoga_shadowseeker.cpp JedogaPosition[1] ground combat landing", true, {}, {}});
            layout.Encounters.push_back({262, 30258, "Amanitar", 340.173f, -878.592f, -74.8638f, 0.331613f, "world.creature(map=619,id=30258)", false, {}, {}});
            layout.Encounters.push_back({263, 29311, "Herald Volazj", 519.913f, -441.813f, 26.4394f, 4.72984f, "world.creature(map=619,id=29311)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({192236, GateKind::Passage, {260}, {}, "src/server/scripts/Northrend/AzjolNerub/ahnkahet/instance_ahnkahet.cpp:38"});
        profile.Gates.push_back({193564, GateKind::Interaction, {}, {193093, 193094}, "instance_ahnkahet.cpp + boss_prince_taldaram.cpp ACTION_REMOVE_PRISON"});
        profile.Interactions.push_back({193093, 0, 0, 0, 0, "One prison sphere is deactivated. Both spheres must be used before this guardian awakens.", "instance_ahnkahet.cpp DATA_TELDRAM_SPHERE1", false});
        profile.Interactions.push_back({193094, 0, 0, 0, 0, "One prison sphere is deactivated. Both spheres must be used before this guardian awakens.", "instance_ahnkahet.cpp DATA_TELDRAM_SPHERE2", false});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 624;
        profile.Name = "Vault of Archavon";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/VaultOfArchavon/instance_vault_of_archavon.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5258;
            layout.EntranceX = -505.96f;
            layout.EntranceY = -103.353f;
            layout.EntranceZ = 157.0f;
            layout.EntranceO = 0.0f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5258)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({773, 31125, "Archavon the Stone Watcher", 138.885f, -101.531f, 91.401f, 3.12414f, "world.creature(map=624,id=31125)", false, {}, {}});
            layout.Encounters.push_back({775, 33993, "Emalon the Storm Watcher", -218.726f, -288.57f, 91.5494f, 1.58825f, "world.creature(map=624,id=33993)", false, {}, {}});
            layout.Encounters.push_back({777, 35013, "Koralon the Flame Watcher", -218.521f, 104.391f, 91.8297f, 4.69494f, "world.creature(map=624,id=35013)", false, {}, {}});
            layout.Encounters.push_back({886, 38433, "Toravon the Ice Watcher", -43.3316f, -288.708f, 91.2511f, 1.58825f, "world.creature(map=624,id=38433)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 631;
        profile.Name = "Icecrown Citadel";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Gunship/transports and phased floor transitions require a full route adapter. Missing verified event anchors: Icecrown Gunship Battle, Sindragosa. Unresolved native gate-to-encounter bindings: GO_CRIMSON_HALL_DOOR, GO_GREEN_DRAGON_BOSS_ENTRANCE.";
        profile.Source = "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5670;
            layout.EntranceX = 76.8638f;
            layout.EntranceY = 2211.37f;
            layout.EntranceZ = 30.0f;
            layout.EntranceO = 3.14965f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5670)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({857, 36612, "Lord Marrowgar", -401.37f, 2211.14f, 42.0772f, 0.0f, "world.creature(map=631,id=36612)", false, {}, {}});
            layout.Encounters.push_back({858, 36855, "Lady Deathwhisper", -634.691f, 2211.39f, 51.9808f, 0.034907f, "world.creature(map=631,id=36855)", false, {}, {}});
            layout.Encounters.push_back({859, 36948, "Icecrown Gunship Battle", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({860, 37813, "Deathbringer Saurfang", -461.512f, 2211.11f, 541.197f, 3.14159f, "world.creature(map=631,id=37813)", false, {}, {}});
            layout.Encounters.push_back({861, 36626, "Festergut", 4267.92f, 3137.26f, 360.593f, 4.67748f, "world.creature(map=631,id=36626)", false, {}, {}});
            layout.Encounters.push_back({862, 36627, "Rotface", 4445.87f, 3137.31f, 360.593f, 4.71239f, "world.creature(map=631,id=36627)", false, {}, {}});
            layout.Encounters.push_back({863, 36678, "Professor Putricide", 4356.19f, 3262.9f, 389.482f, 1.48353f, "world.creature(map=631,id=36678)", false, {}, {}});
            layout.Encounters.push_back({864, 37970, "Blood Council", 4680.29f, 2769.24f, 364.17f, 3.14159f, "world.creature(map=631,id=37970)", false, {}, {}});
            layout.Encounters.push_back({865, 37955, "Queen Lana'thel", 4624.88f, 2768.31f, 402.192f, 3.05433f, "world.creature(map=631,id=37955)", false, {}, {}});
            layout.Encounters.push_back({866, 36789, "Valithria Dreamwalker", 4203.65f, 2483.89f, 364.961f, 5.51524f, "world.creature(map=631,id=36789)", false, {}, {}});
            layout.Encounters.push_back({867, 36853, "Sindragosa", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({868, 36597, "The Lich King", 428.597f, -2123.88f, 864.959f, 0.0f, "world.creature(map=631,id=36597)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({201857, GateKind::Room, {857}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:150"});
        profile.Gates.push_back({202242, GateKind::Passage, {857}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:151"});
        profile.Gates.push_back({201911, GateKind::Passage, {857}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:152"});
        profile.Gates.push_back({201910, GateKind::Passage, {857}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:153"});
        profile.Gates.push_back({201563, GateKind::Room, {858}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:154"});
        profile.Gates.push_back({201825, GateKind::Passage, {860}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:155"});
        profile.Gates.push_back({201371, GateKind::Room, {861}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:156"});
        profile.Gates.push_back({201370, GateKind::Room, {862}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:157"});
        profile.Gates.push_back({201376, GateKind::Room, {864}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:158"});
        profile.Gates.push_back({201378, GateKind::Passage, {864}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:160"});
        profile.Gates.push_back({201377, GateKind::Passage, {864}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:161"});
        profile.Gates.push_back({201746, GateKind::Room, {865}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:162"});
        profile.Gates.push_back({201755, GateKind::Passage, {865}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:163"});
        profile.Gates.push_back({201375, GateKind::Room, {866}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:165"});
        profile.Gates.push_back({201374, GateKind::Passage, {866}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:166"});
        profile.Gates.push_back({201373, GateKind::Room, {867}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:171"});
        profile.Gates.push_back({201373, GateKind::Passage, {867}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:172"});
        profile.Gates.push_back({201369, GateKind::Passage, {867}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:173"});
        profile.Gates.push_back({201379, GateKind::Passage, {867}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:174"});
        profile.Gates.push_back({202396, GateKind::Room, {867}, {}, "src/server/scripts/Northrend/IcecrownCitadel/instance_icecrown_citadel.cpp:175"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 632;
        profile.Name = "The Forge of Souls";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/FrozenHalls/ForgeOfSouls/instance_forge_of_souls.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5635;
            layout.EntranceX = 4922.86f;
            layout.EntranceY = 2175.63f;
            layout.EntranceZ = 638.734f;
            layout.EntranceO = 2.00355f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5635)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({830, 36497, "Bronjahm", 5297.31f, 2506.46f, 686.151f, 3.24631f, "world.creature(map=632,id=36497)", false, {}, {}});
            layout.Encounters.push_back({832, 36502, "Devourer of Souls", 5661.75f, 2507.39f, 708.912f, 4.08407f, "world.creature(map=632,id=36502)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 649;
        profile.Name = "Trial of the Crusader";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Sequential shared-arena encounters and collapsing floor require a wave/platform adapter. Missing verified event anchors: Northrend Beasts, Lord Jaraxxus, Faction Champions, Val'kyr Twins, Anub'arak.";
        profile.Source = "src/server/scripts/Northrend/CrusadersColiseum/TrialOfTheCrusader/instance_trial_of_the_crusader.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 0;
            layout.EntranceX = 0.0f;
            layout.EntranceY = 0.0f;
            layout.EntranceZ = 0.0f;
            layout.EntranceO = 0.0f;
            layout.EntranceSource = "";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({632, 34797, "Northrend Beasts", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({636, 34780, "Lord Jaraxxus", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({640, 0, "Faction Champions", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({644, 34496, "Val'kyr Twins", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            layout.Encounters.push_back({648, 34564, "Anub'arak", 0.0f, 0.0f, 0.0f, 0.0f, "", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 650;
        profile.Name = "Trial of the Champion";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Joust/start event and sequential shared arena require a vehicle/event adapter.";
        profile.Source = "src/server/scripts/Northrend/CrusadersColiseum/TrialOfTheChampion/instance_trial_of_the_champion.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5505;
            layout.EntranceX = 805.227f;
            layout.EntranceY = 618.038f;
            layout.EntranceZ = 412.393f;
            layout.EntranceO = 3.1456f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5505)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({336, 35572, "Grand Champions", 780.43f, 607.15f, 411.82f, 0.0f, "instance_trial_of_the_champion.cpp:731", true, {}, {}});
            layout.Encounters.push_back({339, 35119, "Argent Champion", 746.67f, 684.08f, 412.5f, 4.65f, "instance_trial_of_the_champion.cpp:SpawnPosition", true, {}, {}});
            layout.Encounters.push_back({341, 35451, "The Black Knight", 751.003357f, 638.145508f, 411.570129f, 3.14159265f, "instance_trial_of_the_champion.cpp:exitPos grounded arena", true, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 658;
        profile.Name = "Pit of Saron";
        profile.Status = MapSupport::Adapted;
        profile.Reason = "Source-backed ground arenas and reviewed door/device adapter. Every generated run still requires geometry/route proof.";
        profile.Source = "src/server/scripts/Northrend/FrozenHalls/PitOfSaron/instance_pit_of_saron.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5637;
            layout.EntranceX = 435.743f;
            layout.EntranceY = 212.413f;
            layout.EntranceZ = 528.709f;
            layout.EntranceO = 6.25646f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5637)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({834, 36494, "Forgemaster Garfrost", 712.137f, -215.701f, 527.066f, 5.8679f, "world.creature(map=658,id=36494)", false, {}, {}});
            layout.Encounters.push_back({836, 36476, "Krick", 852.849f, 123.528f, 510.029f, 3.26377f, "world.creature(map=658,id=36476)", false, {}, {}});
            layout.Encounters.push_back({838, 36658, "Overlrod Tyrannus", 1023.46f, 159.12f, 628.2f, 5.23f, "boss_scourgelord_tyrannus.cpp ACTION_START_TYRANNUS_FIGHT exitPos ground landing", true, {834, 836}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({201885, GateKind::Passage, {834, 836}, {}, "instance_pit_of_saron.cpp:225 GO_ICE_WALL"});
        profile.Gates.push_back({201848, GateKind::Passage, {838}, {}, "pit_of_saron.cpp:1255 POINT_OPEN_PORTCULLIS"});
        profile.EnvironmentHelpers = {36848, 36847};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 668;
        profile.Name = "Halls of Reflection";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Escape escort, ice walls and timed waves require a dedicated event adapter.";
        profile.Source = "src/server/scripts/Northrend/FrozenHalls/HallsOfReflection/instance_halls_of_reflection.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5683;
            layout.EntranceX = 5239.46f;
            layout.EntranceY = 1932.99f;
            layout.EntranceZ = 707.695f;
            layout.EntranceO = 0.785398f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5683)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({840, 38113, "Marwyn", 5335.33f, 1982.38f, 709.32f, 2.33994f, "world.creature(map=668,id=38113)", false, {}, {}});
            layout.Encounters.push_back({842, 38112, "Falric", 5284.16f, 2030.69f, 709.319f, 5.48939f, "world.creature(map=668,id=38112)", false, {}, {}});
            layout.Encounters.push_back({844, 36954, "Escaped from Arthas", 5552.77f, 2262.57f, 733.012f, 4.15523f, "world.creature(map=668,id=36954)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    {
        MapProfile profile;
        profile.MapId = 724;
        profile.Name = "The Ruby Sanctum";
        profile.Status = MapSupport::SourceProfiled;
        profile.Reason = "Halion phase portals and separate combat planes require an instance-plane adapter.";
        profile.Source = "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp";
        {
            MapLayout layout;
            layout.Id = 1;
            layout.Name = "Full instance";
            layout.EntranceTriggerId = 5869;
            layout.EntranceX = 3274.0f;
            layout.EntranceY = 533.531f;
            layout.EntranceZ = 87.665f;
            layout.EntranceO = 3.16f;
            layout.EntranceSource = "world.areatrigger_teleport(ID=5869)";
            layout.Status = MapSupport::Adapted;
            layout.Reason = "";
            layout.Encounters.push_back({888, 39863, "Halion", 3156.0f, 533.811f, 72.9882f, 3.15905f, "world.creature(map=724,id=39863)", false, {}, {}});
            layout.Encounters.push_back({890, 39751, "Baltharus the Warborn", 3153.06f, 389.486f, 86.2596f, 5.63741f, "world.creature(map=724,id=39751)", false, {}, {}});
            layout.Encounters.push_back({892, 39747, "Saviana Ragefire", 3151.39f, 636.852f, 78.7396f, 0.0f, "world.creature(map=724,id=39747)", false, {}, {}});
            layout.Encounters.push_back({894, 39746, "General Zarithrian", 3049.7f, 528.125f, 89.5219f, 0.0f, "world.creature(map=724,id=39746)", false, {}, {}});
            profile.Layouts.push_back(std::move(layout));
        }
        profile.Gates.push_back({203005, GateKind::Passage, {890}, {}, "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp:36"});
        profile.Gates.push_back({203006, GateKind::Passage, {892}, {}, "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp:37"});
        profile.Gates.push_back({203006, GateKind::Passage, {890}, {}, "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp:38"});
        profile.Gates.push_back({203006, GateKind::Room, {894}, {}, "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp:39"});
        profile.Gates.push_back({203037, GateKind::Passage, {888}, {}, "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp:40"});
        profile.Gates.push_back({203036, GateKind::Passage, {888}, {}, "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp:41"});
        profile.Gates.push_back({203035, GateKind::Passage, {888}, {}, "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp:42"});
        profile.Gates.push_back({203034, GateKind::Passage, {888}, {}, "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp:43"});
        profile.Gates.push_back({203624, GateKind::Room, {888}, {}, "src/server/scripts/Northrend/ChamberOfAspects/RubySanctum/instance_ruby_sanctum.cpp:44"});
        profile.EnvironmentHelpers = {};
        profile.UtilityChests = {};
        profiles.push_back(std::move(profile));
    }
    return profiles;
}
}
