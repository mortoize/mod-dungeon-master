# Forrásmutató és bizonyítékjegyzék

A pontos megállapítások és következményeik a RESEARCH dokumentumban, a teljes modulindex a SOURCE-INDEX.json állományban szerepelnek. Az alábbi linkek rögzített commitokra mutatnak, nem változó master tartalomra.

| Megállapítás | Vizsgált út | Elsődleges forrás |
|---|---|---|
| F01 | GM mód és frakció | [src/server/game/Entities/Player/Player.cpp:2247](https://github.com/mod-playerbots/azerothcore-wotlk/blob/03fe795879c9b076116d7fcbc19499dfc871a48c/src/server/game/Entities/Player/Player.cpp#L2247) |
| F02 | Pool SQL előszűrés | [src/DungeonMasterMgr.cpp:248](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DungeonMasterMgr.cpp#L248) |
| F04/F05 | DB aktorok | [src/DMGeneratedActors.cpp:316](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DMGeneratedActors.cpp#L316) |
| F04/F05 | DB GO-k | [src/DMGeneratedActors.cpp:321](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DMGeneratedActors.cpp#L321) |
| F04 | Általános GO-use vétó | [src/DMGeneratedActors.cpp:399](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DMGeneratedActors.cpp#L399) |
| F04 | Core GO-use út | [src/server/game/Entities/GameObject/GameObject.cpp:1554](https://github.com/mod-playerbots/azerothcore-wotlk/blob/03fe795879c9b076116d7fcbc19499dfc871a48c/src/server/game/Entities/GameObject/GameObject.cpp#L1554) |
| F10 | Elite keresés | [src/DungeonMasterMgr.cpp:1043](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DungeonMasterMgr.cpp#L1043) |
| F12 | Hiányzó aktor halálnak vétele | [src/DungeonMasterMgr.cpp:3675](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DungeonMasterMgr.cpp#L3675) |
| F13 | Manuális XP | [src/DungeonMasterMgr.cpp:2143](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DungeonMasterMgr.cpp#L2143) |
| F13/F15 | Natív killreward | [src/server/game/Entities/Unit/Unit.cpp:13793](https://github.com/mod-playerbots/azerothcore-wotlk/blob/03fe795879c9b076116d7fcbc19499dfc871a48c/src/server/game/Entities/Unit/Unit.cpp#L13793) |
| F15 | Natív instance binding | [src/server/game/Entities/Unit/Unit.cpp:13959](https://github.com/mod-playerbots/azerothcore-wotlk/blob/03fe795879c9b076116d7fcbc19499dfc871a48c/src/server/game/Entities/Unit/Unit.cpp#L13959) |
| F14 | Postázási út | [src/DungeonMasterMgr.cpp:2253](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DungeonMasterMgr.cpp#L2253) |
| F14 | Melléklet-kezelés | [src/server/game/Mails/Mail.cpp:95](https://github.com/mod-playerbots/azerothcore-wotlk/blob/03fe795879c9b076116d7fcbc19499dfc871a48c/src/server/game/Mails/Mail.cpp#L95) |
| F20/F21 | Ranglista | [src/DungeonMasterMgr.cpp:3250](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DungeonMasterMgr.cpp#L3250) |
| F22 | Kattintható magyarázat | [src/scripts/npc_dungeon_master.cpp:37](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/scripts/npc_dungeon_master.cpp#L37) |
| F27 | Tényleges parancstábla | [src/scripts/dm_command_script.cpp:29](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/scripts/dm_command_script.cpp#L29) |
| F27 | Közös indítási belépési út | [src/DMExpeditionRuntime.cpp:222](https://github.com/mortoize/mod-dungeon-master/blob/8248f1c14eff272ba15d8b1dba81286d4f0a8a26/src/DMExpeditionRuntime.cpp#L222) |
| F16 | Maphoz rendelt botstratégia | [src/Bot/PlayerbotAI.cpp:1748](https://github.com/mod-playerbots/mod-playerbots/blob/b239315262c40ddb968ed6f14878aded345e908a/src/Bot/PlayerbotAI.cpp#L1748) |

## Kiegészítő kutatási források

- F28: [Spell.dbc + spell_dbc betöltése](https://github.com/mod-playerbots/azerothcore-wotlk/blob/03fe795879c9b076116d7fcbc19499dfc871a48c/src/server/game/DataStores/DBCStores.cpp#L365), [SQL NULL/DBC-fallback szabály](https://github.com/mod-playerbots/azerothcore-wotlk/blob/03fe795879c9b076116d7fcbc19499dfc871a48c/src/server/shared/DataStores/DBCDatabaseLoader.cpp#L103). Az összevont 4748-as index az EFFECTIVE-SPELL-CANDIDATES/SUMMARY állományban van;654 érintett scriptnévhez forrásmutató készült.

- [DM upstream](https://github.com/trauntrow/mod-dungeon-master), összes elérhető issue és PR az UPSTREAM.json-ban. Más szerver hibajelentése nem automatikus helyi reprodukció.
- [AzerothCore FactionTemplate](https://www.azerothcore.org/wiki/factiontemplate); a konkrét faction/react/GM viselkedéshez a pinned core forrás az elsődleges.
- [Emblem of Triumph](https://www.wowhead.com/wotlk/item=47241/emblem-of-triumph), [Emblem of Frost](https://www.wowhead.com/wotlk/item=49426/emblem-of-frost). A céladat tényleges mezőit a külön CURRENCY-METADATA.json rögzíti.
-77 map,74 instance-forrás és 1003 környezeti/állapot API sormutató: MAP-CONTRACTS.json és MAP-ADAPTERS.md.
-4563 spelljelölt: SPELL-CANDIDATES.json; trigger/script függőségösszesítés: SPELL-DEPENDENCY-SUMMARY.json. Ezek statikus jelöltek, nem futtathatósági igazolások.
