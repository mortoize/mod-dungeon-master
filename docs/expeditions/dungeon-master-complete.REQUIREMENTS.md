# Dungeon Master — követelményjegyzék

Hatókör: csak DM, a szükséges core/PlayerBots integrációval. A többi modul és az általános szerverüzemeltetés nem fejlesztési cél. Ez a jegyzék az elfogadási feltételeket rögzíti; nem állítja, hogy az új működés már elkészült.

| ID | Követelmény | Elfogadási feltétel |
|---|---|---|
| R01 | Állandóan véletlen generált tartalom | Map/layout, téma, ellenfél/modellek, bossok, fázisok és képességcsomagok futaminduláskor sorsoltak. Ugyanazon futam nem dob újra wipe/teleport/reconnect miatt. |
| R02 | Party/10/25 és külön nehézség | Kilenc önálló profil; a csoportkapacitás nem bossdarabszám. Natív mapdifficulty külön adat, nem a DM tier helyettesítője. |
| R03 | Szint/iLvl/létszám belépési feltételek | Minden konfigurált feltétel együtt érvényes; pontos küszöb elfogadott. MinMember és átlag külön. Bot beleszámít. Invalid profil zárt. |
| R04 | Induláskori harci és szabály-snapshot | Későbbi gearcsere/configreload nem módosít aktív boss erőt/lootot/útvonalat. A teljes blueprint verziózott és naplózható. |
| R05 | Minden generált harci ellenfél hostile/aggressive | GM-off Alliance/Horde ember és bot közelítésére LOS/range szerint támad; reset után is helyes. Szolgáltató/pet/helper elkülönített. |
| R06 | GM diagnosztika | A GM mód nem kapcsolódik ki titokban. A játékos érti, hogy a védettség/visibility miért tiltja az aggrót. Az account adminjog külön fogalom. |
| R07 | Érvényes ellenfél- és modellkészlet | Célpontbábuk, repülőgépek, légi működést igénylő NPC-k, event/debug/quest segédek és használhatatlan modellek nem sorsolhatók. Combat Mechanical/ellenőrzött földi sárkány nem teljes típustiltás áldozata. |
| R08 | Minden spawnút ugyanazt a policyt követi | Trash, boss, rare, add, pótlás és respawn nem kerülheti meg a szűrőt vagy a harci normalizálást. A környezeti helpernek külön szerepe van. |
| R09 | Változatos, nem apró modellek | Nagy arénában a boss látványosan nagyobb lehet. A célméret modell-/szerep-/teremfüggő és konfigurálható, nem egységes player-méret. |
| R10 | Geometriai illeszkedés | Jobb spawnpont/modell keresése megelőzi a zsugorítást. Fej/plafon, mozgási tér, lépcső, ajtó és leash figyelembe vett; harci reach nem nő aránytalanul a látvánnyal. |
| R11 | Működő környezet | Használható ajtó, gomb, kar, tűz/csapda, szükséges eszköz, utility-láda és event megmarad vagy map-adapterrel működik. Nincs általános GO-use vétó. |
| R12 | Egyetlen encounter/progresszió | Boss, kapu, checkpoint, környezeti event és completion közös hiteles encounterazonosítót és állapotot használ. Nincs idegen elitekből találgatott bossfázis. |
| R13 | Teljes, sokbossos map | A valódi encounter/arénajegyzék követhető; Deadmines 7/MC 10/Naxx 15 lehet teljes profil alapja. Fix 1/2/3 korlát nincs. |
| R14 | Konfigurálható bossdarabszám | Mapprofil natív darabszámot vagy érvényes min/max sorsolást ad. Több boss csak külön, elérhető arénával lehet; hibás terv még a teleport előtt elutasított. |
| R15 | Minden használható map kutatott státuszt kap | A 77 DBC bejegyzés mind szerepel a mátrixban; unused/test map kizárás indokolt. Az aktuálisan sorsolható 31 nem marad az új támogatás elvi plafonja. |
| R16 | Eseményből keletkező boss és többbejáratos map | Sneed/Ragnaros stb. arénája explicit adat, nem véletlen elite koordináta. Scarlet Monastery/Dire Maul szárnyai külön layoutként értelmezettek. |
| R17 | Random 1–3 összes bossfázis | A kezdőt is beleszámítva 0–2 váltás; csökkenő, egyedi, megfelelő távolságú HP-küszöbök. Gyógyulás nem léptet vissza. |
| R18 | Eltérő fázisviselkedés | Aktív képességek/célzás/minta változik, nem csak sebesség. Több küszöb átütése rendezett; nincs egymásra boruló kötelező AoE vagy mesterséges halhatatlanság. |
| R19 | Teljes képességkatalógus és engedélyezés | DBC+SQL-kiegészítés és runtime SpellInfo alapján minden feltárt jelölt státuszos; futtatni csak külön jóváhagyott definíciót lehet. Fire/Frost/Shadow biztosan szerepel, a teljes school-mask bővíthető. |
| R20 | Megfelelően portolt raid/RHC mechanikák | Script/helper/trigger/terep/natív difficulty függőség felmért. Gyermek/visual spell nem kerül automatikusan főcastként a poolba. Globális SpellInfo nem módosul. |
| R21 | Tisztességes kombinációk és ellenjáték | Solo/kiscsoport/raid, ismert résztvevői képességek, terem és szint alapján választott mechanika. Mozgáskényszer+teljes root és hasonló garantáltan teljesíthetetlen kombináció kizárt. |
| R22 | Botok tudnak játszani a generált encounterben | Nem kényszerülnek idegen natív bossstratégiára a mapId/entry miatt. Csak nyilvános cast/hazard jelzésekre reagálnak, nem látják előre a rejtett fázissorsolást. |
| R23 | Angol, magyarázó, ténylegesen nem interaktív szövegek | Információ/locked ok/statisztika/GM figyelmeztetés nem gossip-opció. Csak végrehajtható művelet kattintható. Natív kliens és NPC-text cache mellett is helyes. |
| R24 | Meglepetés megőrzése | Előre bossjelleg, mód/tier, követelmények és becsült futamhossz látszik; pontos spellek és fázisküszöbök csak operátori diagnosztikában. Harcban olvasható figyelmeztetések vannak. |
| R25 | RHC-jellegű out/in | Saját eredeti visszatérési pont és azonos instance/blueprint/progress. Harc/death/pending/falling/vehicle tiltások megmaradnak. Natív RDF-szem integráció külön kliensfüggő adapter, nem összekevert LFG állapot. |
| R26 | Csoport- és jelenléti szabály | Rögzített roster, leadercsere/disconnect/kick/logout viselkedés dokumentált. Az új belépő nem kerülheti meg a snapshotot. Botok nem tarthatnak korlátlanul gazdátlan futamot életben. |
| R27 | Wipe/reset és állapottisztítás | Időzített cast, add, hazard, GO és célzott aura megszűnik; surviving encounter ugyanazzal a tervvel resetel. Már megszerzett credit nem duplikálódik. |
| R28 | Teljes instance-izoláció | MapId+instanceId+RunId és actor/encounter típus minden update/death/loot/rez/stray/teleport ágban ellenőrzött. Normál instance és player summon érintetlen. |
| R29 | Natív jutalom/lockout mellékhatások kezelése | A DM nem ad véletlenül dupla XP-t, normál raidmentést, eredeti quest/rep/achievement creditet. A policy külön engedélyezhető, a natív világ szabálya nem változik. |
| R30 | Szinthez/módhoz/tierhez illő loot | Kötelező iLvl/RequiredLevel keretek minden fallbackben; személyes jutalomnál class/race/faction/skill használhatóság. Csoportloot marad Need/Greed-kompatibilis. |
| R31 | Egyszeri és tartós jutalomkézbesítés | Kill/encounter/recipient alapú idempotens ledger; új Item a postázási tranzakcióban mentve. Telt táska, kilépés és újrabelépés nem okoz elveszett/dupla jutalmat. |
| R32 | Egyetlen XP-/pénzszabály | Realm rate, csoport, rested, pet/bot és DM extra szorzó egyértelmű. Fázis/add nem új bossjutalom. Futam aranykerete nem nő korlátlanul a boss-/emberszámmal. |
| R33 | Korrekt statisztika és ranglista | Futamglobális és személyes számlálók külön; csoportméret nem többszörözi a run killcountot. Map/layout, mode/tier, levelband és profilverzió szerint összehasonlítható rekordok. |
| R34 | Megbízható konfiguráció | Dokumentált érték tényleg hat, érvényességi tartomány ellenőrzött, régi alias/hatástalan opció jelzett. Reload csak új futamot módosít; disable drain/abort policy koherens. |
| R35 | Legacy/roguelike rendezése | Nem veszhetnek el régi statok; közös biztonságos session/loot/actor utak. Kings globális módosítása megszűnik. Végtelen floor-progress, buffcap és cleanup explicit szabályt kap. |
| R36 | Verziózott állapot és biztonságos restart | Alap safe-abort és orphan recovery megőrzött. Blueprint/eredmény/jutalom naplózható; a teljes checkpoint-resume csak külön, tesztelt későbbi policy lehet. |
| R37 | Teljes maphoz illő terhelés | Teljes layout készülhet, de actor/hazard aktív keret, szakaszos betöltés és üres run TTL véd. Nem tickenkénti SQL/raycast vagy 5000-es körkeresés oldja meg a halálérzékelést. |
| R38 | Biztonságos migráció és kiadás | Karakter/account és a rendezett városi NPC pozíciók maradnak; base SQL nincs újrajátszva. Pinned Playerbot-alap, megfelelő build/test, célzott DM-kiadás az eredeti stackben, PR nélkül. |
| R39 | Konfigurálható 80-as emblémajutalom | Party EoT (47241), Raid10/25 EoF (49426); kapcsoló, encounter- és személyes minimumszint, mód/tier mennyiségek, boss/completion esemény és opcionális napi limit. Ugyanarra a jogosultságra csak egyszer jár, natív loot vagy out/in nem duplázza. |
| R40 | Közös, konfigurálható DM-jelentkezési minimumszint | A DM általános belépési minimuma külön opció, minden új jelentkezőre és botra érvényes. A mód/tier szintkapuval együtt, a szigorúbb feltétel érvényesül; átlagolás nem enged alatta lévő tagot be. NPC, parancs és közvetlen indítás ugyanazt a kaput használja. |

## Alapjavaslatok a megvalósításhoz

- Teljes mapprofil bosslétszám az alap; min/max sorsolás opcionális mapfelülírás.
- Bossként 1–3 összes fázis; HP-ablak 15–85%, min 20 százalékpont rés. Tényleges alapértékek a csapat- és geometriai próbákkal hangolhatók.
- Fire/Frost/Shadow és közös physical/utility katalógus; egy fázisban 2–5 aktív mechanika, közös veszélykerettel. Az összes jelölt nem kapcsolható be egyszerre ellenőrzés nélkül.
- NPC-k csak modell/szerep szerint minősített poolból; nem teljes Mechanical típustiltás.
- A látvány mérete és a combat reach külön keret; a legnagyobb tervezett fázis is belefér az arénába.
- Native achievement/rep/quest/lockout mellékhatás alapból tiltott DM-ben; saját DM progresszió vezetett.
- Végső öléskor szerzett személyes jogosultság nem vész el pusztán a completion-visszaszámlálás alatti disconnect/out miatt; tartós kézbesítés szükséges.
- A közös jelentkezési minimum javasolt alapja 10; ez konfigurálható 1–80 között, és nem írja felül a szigorúbb mód/tier-kapukat. Ez javaslat, nem módosított éles beállítás.
- Embléma csak 80-as effektív encounter-/futamszint és 80-as jogosult karakter mellett az alap. A felhúzott régi map is 80-as expedíció lehet; nem a map eredeti neve/szintje dönti el. Javasolt induló szabály: Party 1 EoT/boss+2/completion, Raid10/25 egyaránt 1 EoF/boss+2/completion; mind a kilenc profilnál felülírható,0-val kikapcsolható. A mennyiségek hangolási javaslatok.
- Normál/RHC csoportállapot nem hamisítva. A gyári RDF-szem csak a szükséges 3.3.5a kliens/state protokoll igazolt támogatásával ígérhető.
- Meglévő futamokhoz safe-abort, új verzióhoz friss blueprint. Későbbi checkpoint-resume nem a mostani bővítés hallgatólagos feltétele.

## Nem része a munkának

A többi telepített modul átalakítása, hostcsomag-/Docker Engine-/Compose frissítés, új célkiszolgáló-stack vagy hálózat, kliens indítása a felhasználó helyett, PR létrehozása. Szükséges core/PlayerBots szerződés-kiegészítés kizárólag DM-függőségként, szűk változtatásként kerülhet be.
