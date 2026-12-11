# Dungeon Master — teljes megvalósítási terv

Állapot: kutatásból levezetett terv, 2026-12-11. Új C++/SQL/config változás, build vagy telepítés ebben a körben nem készült. A követelmények R01–R40 azonosítóit a REQUIREMENTS, a forrásmegállapítások F01–F28 azonosítóit a RESEARCH dokumentum tartalmazza.

## 1. Hatókör és eredmény

A cél egy véletlenszerű, teljes dungeon- vagy raidútvonalat használó DM-expedíció. Party, Raid10 és Raid25 mellett külön Normal/Heroic/Mythic választható. A map/layout, ellenfelek, bossjelleg, képességcsomag és HP-fázisok sorsoltak; az adott futam terve wipe, out/in és reconnect alatt állandó. A natív map környezete működik, de az eredeti boss-AI és jutalomrendszer nem veszi át a generált encounter irányítását.

Csak a mod-dungeon-master és a hozzá szükséges szűk core/PlayerBots szerződés tartozik ide. Más telepített modul fejlesztése, hostfrissítés, új célkiszolgáló-stack/hálózat és PR nem része a munkának. A fejlesztés Playerbot core-on marad. A felhasználó által tesztelt HD-kliens képi próbája külön elfogadási kapu.

Megőrzendő: accountok/karakterek, régi DM statok, városi NPC-helyek, az eredeti WOTLK stack címei, a leállított két realm adatai. az aktív realm marad az aktív realm. A mostani kör kizárólag dokumentálás.

## 2. Elsőként rendezendő alapok

Az új sokbossos/összetett AI nem épülhet a jelenlegi bizonytalan credit-, környezet- és jutalomutakra.

1. Teljes RunId+mapId+instanceId izoláció minden update/death/rez/stray/loot/teleport ágban; explicit actoréletciklus. Hiányzó/unloaded objektum nem halál.
2. Telt táskás új Item mentése a postázási tranzakcióban; idempotens kézbesítés. A forrásból igazolt mentéshiány nem jelenti azt, hogy már találtunk elveszett éles tárgyat.
3. Egyetlen XP-/credit-/native-binding policy. A normál raidmentés és quest/achievement/rep nem szivároghat a DM-ből a natív játékba.
4. Központi harci NPC-szűrés és normalizálás minden spawnhoz; GM-védettség felismerése. Nem írunk új factiont minden normál világ-NPC sablonjára.
5. A boss-„fázis” utólagos, közeli elitekből való találgatásának eltávolítása az Expedition útból.
6. Szelektív GO-kezelés az általános gossip-vétó, trap/chest törlés és helperirtás helyett.

Ezek után következhet biztonságosan a teljes map populációja és az új fázisos AI.

## 3. Felelősségek és adatmodell

| Elem | Felelősség | Nem feladata |
|---|---|---|
| AdmissionService | Közös minimumszint, profilkapuk, roster, csoportállapot és indítás ellenőrzése | Harci statok menet közbeni újraszámolása |
| RunBlueprint | Verziózott, immutable seed/layout/roster/szint/iLvl/loot/AI terv | Élő Creature pointer vagy változó globális config tárolása |
| MapProfile | Bejárat, összefüggő layout, arénák, útvonal, kapuk, környezeti szerződés | Bossok eredeti scriptjének automatikus visszaállítása |
| EncounterDirector | Encounterállapot, pull/reset/death, kapunyitás, checkpoint és completion | Eltűnt elitekből halált/fázist kitalálni |
| ActorRegistry | Run/encounter/actor ownership és életciklus | Minden mapcreature-t DM-ellenségnek tekinteni |
| PopulationPlanner | Szűrt modellek, trashcsoportok, bosshelyek, szakaszos aktiválás | A csoportméretből 1/2/3 bossdarabszámot képezni |
| GeometryService | Modell + hely + mozgási tér illesztése; cache és diagnosztika | Minden modell player-méretre zsugorítása |
| BossController + MechanicLibrary | Fázisok, castok, hazard/add életciklus és kompatibilitás | Véletlen tetszőleges spellID végrehajtása |
| EnvironmentAdapter | GO/helper/event és generált encounter összekapcsolása | Eredeti bosscredit vagy natív jutalom létrehozása |
| RewardService + ledger | Egyetlen kill-/completion-jogosultság és tartós, egyszeri kiosztás | Kliens jelenlétére bízni a már megszerzett jutalom megőrzését |
| DM UI/Diagnostics | Angol leírás, elérhető műveletek, operátori okok/inspect | Rejtett bossképességek előzetes kiszivárogtatása |
| PlayerBots bridge | DM-re szűrt stratégia és publikus veszélyjelzések | Botoknak jövőbeli fázissort elárulni |

Az új részek külön fájlokba kerüljenek. A nagy DungeonMasterMgr fokozatosan koordinátor legyen, ne újabb több ezer soros kapcsoló. A policy/tervgenerálás tiszta adatfüggvényekre váljon le; a core objektumokhoz kapcsolódó adapter maradjon vékony.

Stabil azonosítók: RunId, LayoutId/Version, ArenaId, EncounterId, ActorId, MechanicInstanceId, RewardEventId. A natív boss entry és DungeonEncounter ID forrásadat, nem azonos a generált encounter hiteles identitásával. Egy többtestű natív encounter egy arénaprofil lehet, nem automatikusan annyi új boss, ahány creature szerepel benne.

A sorsolás független alfolyamokat kap: layout, populáció, encounterenkénti modell, fázis, képesség és loot. A containeriteráció, gridbetöltési sorrend vagy egy új vizuális random hívás nem változtatja meg a többi boss tervét. A seed mellett generator-/profil-/katalógusverzió és hash szükséges a reprodukcióhoz.

## 4. Jelentkezés, csoport és skálázás

### Közös minimumszint

Új `DungeonMaster.Admission.MinLevel` javasolt alapérték: 10, érvényes tartomány 1–80. A profil MinLevel/iLvl/létszám-kapui ettől külön megmaradnak. Minden résztvevőnek teljesítenie kell a közös szintet; a profil szintátlagolása sem enged be ez alatti tagot. A bot ugyanolyan csoporttag.

Példa: közös minimum 20, Party.Normal minimum 10 → egy 19-es tag miatt nincs indulás. Közös minimum 10, Raid10 minimum 80 → a raidhez továbbra is 80 kell. NPC és admin által indított normál futam ugyanazt a kaput használja. Ha később külön diagnosztikai bypass készül, explicit, naplózott és jutalom nélküli legyen; az adminjog önmagában nem bypass.

Jelenleg nincs külön `.dm join` parancs; a kérés jelentkezési szabály, nem kötelező új parancs. Egy esetleges későbbi join alias ugyanarra a szolgáltatásra mutasson.

### Indítási sorrend

Állapot/csoport/leader ellenőrzése → egyéni közös minimum → profil minden kapuja → roster és szint/iLvl snapshot → map/layout és útvonal/geometry validáció → seedelt blueprint → privát instance létrehozása → returnpoint/journal → teleport. Sikertelenség minden lépésnél felszabadítja a foglalást; nincs félbehagyott bind vagy reward.

Az avg iLvl definíciója az induláskori felszerelt slotokhoz kötött, a kétkezes fegyver/üres slot szabály dokumentált. Nem bagban hordott legjobb tárgyat használunk. MinMemberILvl és AverageILvl külön feltétel; az átlag nem rejtheti el a kötelező egyéni minimumot. Gearcsere, reload és későbbi rosterbővülés nem csökkenti a már létrehozott boss erejét.

A harci szint, HP, sebzés, armor és képességerő külön görbe. Mode adja a Party/10/25 teljes harci keretét; a tier a nehézséget; az avg iLvl hatása korlátozott és konfigurált. Kevés résztvevővel indított Raid25 nem válik automatikusan ötfős raidjutalmas futammá. A jelenlegi solo-policy külön megmarad a Party profilban. A szinthez kötött képesség- és lootkeretek a teljes fallback útban érvényesek.

Rögzített induló roster az alap; reconnect ugyanannak a karakternek engedett. Új backfill alapból tiltott. Leadercsere nem törli a futamot; kick/leave lezárja a kilépő visszatérési jogosultságát, a már megszerzett reward claimjét viszont nem törli. Ha az utolsó ember elhagyta a futamot, a botok nem tartják életben korlátlanul: üres-run TTL, biztonságos botkivezetés. Bot és játékos teleportját azonos instance és tulajdonosi szabály vezeti.

## 5. Teljes mapok, több boss és működő környezet

### Lefedettség

A MAP-MATRIX mind 77 DBC dungeon/raid bejegyzést tartalmazza. Ebből 74-hez találtunk instance-forrást; a 3 unused/fejlesztési bejegyzés nem célja az automatikus megnyitásnak. Az aktuális 31 sorsolható map nem felső korlát. Minden használható layout végigmegy ugyanazon profilozáson és elfogadási kapun; a komplex mapok nem tűnnek el „unsafe map” komment mögött.

Minden profil állapota: researched → adapter-required → implemented → server-validated → client-validated → enabled. Hiba esetén indokolt disabled státusz és operátori ok, nem véletlen félkész futam. A kutatási forrás jelenléte nem server-validated minősítés.

### MapProfile tartalma

- Bejárat és végpont, összefüggő szárny/layout, talaj/fall/fluid/transport zónák, teleport-/checkpointpontok.
- Encounterjegyzék natív referenciaadatokkal, ArenaId, alternatív bosshelyek és harci mozgási tér.
- Gráf: útvonalszakaszok, zárolt, de eseménnyel nyitható kapuk és teljesülési feltételeik. Nem minősítjük végleg elérhetetlennek a most még zárt ajtó mögötti termet.
- GO és helper osztályozás; használható eszközök, tűz/csapda, kapu, event, utility-láda és jutalomláda külön.
- Mode-/szint-/geometriai támogatás, actor/hazard költség, native difficulty kiválasztása és követelményei.
- Boss CountPolicy: `native` alapértelmezés vagy validált `[min,max]`, csak valódi, elérhető arénákra.

Deadmines 7, MoltenCore 10 és Naxxramas 15 natív encountere teljes profil kiindulása. Ezek nem korlátozhatók 1/2/3 bossra a csoportméret alapján. Scarlet Monastery/Dire Maul/egyéb szárnyas map esetében az adott elérhető layout bossjegyzéke érvényes, nem minden mapId alatti szárny összege. Opcionális hosszúságprofil lehet rövid/teljes, de alapból a teljes kiválasztott layout járható.

Az eventből létrejövő bossnak is explicit arénája lesz: Sneed, Tuten'kash, Ghaz'rilla, Kirtonos, Balnazzar/Ramstein, Majordomo/Ragnaros, Vazruden, Anzu/Yor, Svala és Colossus típusú esetek nem veszhetnek el a statikus spawnlistából. A map header MAX_ENCOUNTERS mezője önmagában nem bosslétszám: Deadminesben két nyilvántartott eseményhez hét natív encounter tartozik.

### Környezeti adapter

Az eredeti instance script teljes visszakapcsolása két versengő bossállapotot okozna. Helyette a DM EncounterDirector egyetlen hiteles állapota irányítja a környezethez szükséges átvezetéseket. Ha core SetBossState használható, az legyen az egyetlen állapot; ha egy külön DM registry szükséges, a core állapot ennek adaptere, ne második független igazság.

| Környezeti elem | Tervezett kezelés |
|---|---|
| Szabad ajtó/gomb/kar | Eredeti használat engedett, scoped interakciós ellenőrzéssel |
| Bosskapu | Arena/Encounter állapot nyitja-zárja; wipe és teljesítés ugyanazt az állapotot követi |
| Tűz/csapda | Eredeti környezet megőrzött vagy DM hazard-adapter; fair sebzés, vizuál és cleanup |
| Ágyú/por/eszköz | Utility tárgy/event és a hozzá tartozó helper megőrzött; generált kapuhoz illesztett feltétel |
| Event-hullám | Térkép szerinti eventgép; az ellenfelek saját random blueprintet kapnak |
| Lift/transport/teleporter | Útvonal és visszatérés működéséhez szükséges natív viselkedés célzottan megtartott |
| Jármű/platform/fázisterület | Külön map-adapter, bot-/klienspróbával; nincs ellenőrizetlen automatikus engedélyezés |
| Utility-láda | Kulcs/haladási kellék; nem eredeti raidlootot tartalmazó reward chest |
| Eredeti jutalomláda | Tiltott natív jutalom vagy DM ledgerhez kötött egyszeri saját jutalom |
| Environment helper | Megtartott saját szereppel; nem XP/loot/killcount célpont és nem random mobjelölt |

A DB spawnokat nem töröljük általánosan. Profil dönti el, melyik eredeti harci actor cserélendő és melyik környezeti segéd szükséges. A stray sweeper csak ténylegesen nem engedélyezett aktort távolít el: nem tüntetheti el a szándékosan megtartott helpert, petet vagy service NPC-t.

Kiemelt adaptercsaládok: Deadmines ágyú/ajtó; Blackfathom tűz/oltár; Uldaman oltár/kapu; Gnomeregan kezelőszervek; BRD arena/lyceum/eszközök; Scholomance/Stratholme ajtó- és eventlánc; BWL/AQ/Karazhan környezet és speciális arénák; VioletHold/BlackMorass/Culling/Hyjal/HoR hullámok; Oculus/EoE/ToChampion/Ulduar/ICCGunship jármű/platform; Gundrak/Steamvault/SSC kezelőszervek és hidak. A MAP-ADAPTERS melléklet mind 77 bejegyzéshez kijelöli a vizsgálandó szerződést.

## 6. Ellenfélkészlet, ellenségesség és látvány

### Pool és szerepek

Minden trash/boss/rare/add/pótlás ugyanazon CombatActorPolicy-n megy át. A döntés a template/movement/vehicle/flags/immunity/aura/model adatok, ismert segédszerep és karbantartott kivételek együttese. A névszűrő kiegészítő védelem, nem fő algoritmus. A hiányzó movementrekord nem automatikus jóváhagyás.

Kizárt: dummy/target/archery célpont, repülőgép és légi-only actor, debug/event/quest-only helper, nem támadható/megölhetetlen szerep, hibás/invisible modell. Ground-compatible combat Mechanical és ellenőrzött földi sárkány továbbra is lehet. Environment szerepben egy szükséges nem harci helper jelen lehet a mapon, de nem sorsolható ellenfélnek.

Spawn és reset után faction 14/REACT_AGGRESSIVE és a kiválasztott harci szerephez szükséges attackable flag/aura állapot normalizált. A hostile döntést nem szabad felülírnia egy eredeti NPC AI-nak vagy késői template-resetnek. Mindkét játékosfrakcióval és botokkal kell LOS/range aggrót igazolni. A a vizsgált admin karakter esetén talált aktív GM mód miatt a UI valódi szöveges figyelmeztetést ad; nem kapcsolja ki titokban a GM védettségét.

### Méretezés

A sorrend: megfelelő aréna/pozíció → illő modell → célméret → biztonsági illesztés. Nem az a cél, hogy egy szűk pont legkisebb sugara az egész nagy terem bossát player-méretűre szorítsa.

Mérési alap: natív modell bounds + display/template scale; talaj, plafon és oldaltér több pontból; az aréna teljes harci mozgási burka, nem csupán spawnközép. A többfázisú boss legnagyobb tervezett alakja, turn/cast pozíció, ajtó és leash is belefér. Oszlop/lépcső/felülnyitott tér külön eset. A vizuál, collision és combat reach korlátjai külön szabályt kapnak; a reach ne tegye elérhetetlenné vagy indokolatlanul nagy melee-körűvé a bosst.

Kalibrációs induló tartományok: bossmagasság keskeny térben 3–5, közepesben 5–9, nagy arénában 9–15 játékegység; modell- és profilfüggően. Ezek nem kötelező ráerőltetett méretek és nem igazolt fizikai méteradatok. A geometria szerint túl nagy modell helyett másik modell/pozíció választható. Ha nincs bizonyított jó megoldás, az aréna nem aktiválható hibás clippinggel.

A geometriai felmérés előkészítéskor/cache-ből történjen, ne minden AI tickben. Az inspect mutassa a natív és végső méretet, teremmagasságot/-szélességet, limiting reason-t, geometry confidence-t és alternatív pozíciót. A szerver VMAP/MMAP/DBC megléte és a HD-kliens módosított M2-je közötti eltérést képi próba döntse el.

## 7. Random, valódi többfázisú boss-AI

### Fázissorsolás

- Bossként 1–3 összes fázis, a kezdőt is beleszámítva. Ez 0–2 HP-váltást jelent.
- Konfigurálható min/max fázisszám, HP-ablak és minimális különbség. Kezdő javaslat:15–85% között, minimum 20 százalékpont rés; a sorsolt értékek egyediek és csökkenők.
- Az EncounterId-hez kötött terv wipe után ugyanaz. A küszöböt nem folyamatos RNG dönti el.
- Egy fázis aktív mechanikái, célzási mintája vagy szerepe érdemben változik. Egyedül a cooldown gyorsítása nem új fázis.
- Gyógyulás nem léptet vissza. Egyetlen nagy ütés több küszöböt is keresztezhet: az állapot sorrendben előrelép, a már átugrott fázis kötelező castjai nem zúdulnak egyszerre a csoportra. Nincs mesterséges HP-lock/halhatatlanság csak azért, hogy minden fázis látszódjon. Halál esetén nincs utólagos fáziscast.
- Fázisváltás atomikusan leállítja a korábbi fázis ütemezett akcióit, és a definíció szerinti tartós hazardokat tartja csak meg. Leash, threat és alap harci állapot a fázisváltástól nem esik szét.

Példa, kizárólag a terv szemléltetésére: Frost caster →62%-nál Shadow area control →29%-nál Fire assault. Egy másik boss lehet egyfázisú fizikai harcos. A kliens előre csak a boss jellegét látja, a konkrét 62/29%-ot és képességeket nem.

### MechanicDefinition

Minden engedélyezett mechanika verziózott adatot kap: forráscommit/szerző, spellgyökér és teljes triggerlánc, caster/target típus, school-mask, szint/mód/tier, cast/channel/interrupt/dispel, range/LOS, forma/radius, figyelmeztetés, időzítés, damage/heal scaling, add/hazard költség, aura/GO cleanup és kompatibilitási címkék.

Állapot: candidate → dependency-reviewed → ported → unit-validated → runtime-validated → bot/client-validated → enabled. A 4563-as DBC-részjegyzék kutatási index, nem runtime pool. A 33 konkrét kezdő jelölt jóváhagyását is egyenként kell elvégezni. Fő spell/gyermek/visual helyes kiválasztása kötelező; a WailingSouls 68899/68871 példa mutatja, miért nem jó a név vagy egy véletlen szám alapján castolás.

A fenti 4563 a DBC-részhalmaz; az SQL-kiegészítéssel 4748 jelölt az aktuális teljes összevont index. A jóváhagyás a szerver betöltési sorrendjét követi: DBC → spell_dbc (NULL-fallback szabály) → SpellMgr korrekció/custom attribútum → script/rank öröklés → tényleges runtime SpellInfo. SQL-only ID-nál a kliensvizuál külön követelmény; a két nem létező numerikus hivatkozás és a nyers missing-trigger/sentinel jelzések nem engedélyezhetők automatikusan.

A kiválasztás két szintű: bossjelleg (Fire/Frost/Shadow/physical/hybrid) és kompatibilis mechanikacsomag. Fázisonként kezdetben 2–5 aktív mechanika javasolt, aktív veszélykerettel és egymást kizáró címkékkel. A teljes school-mask bővíthető; Fire/Frost/Shadow kötelező első készlet. Egy később engedélyezett új iskolához nem kell új switch-alapú bossmotor.

### Skálázás és kombinációs szabályok

Nem minden WotLK raidspell skálázható ugyanúgy. Külön kezelendő a fixsebzés, százalékos HP-hatás, periódikus aura, több célpontra osztott sebzés, gyógyítás, kontroll és játékost ölelő script. A natív normal/heroic/raid-size választás helyett a DM profil dönt; ha egy SpellScript natív difficultyra vagy eredeti boss entryre támaszkodik, DM adapter szükséges.

Kerülendő: globális SpellInfo mutáció; tetszőleges damage felülírása scriptelt instantkill helyett; eredeti helper létrehozása tulajdonosi/cap/cleanup szerződés nélkül. Nem átvihető natív mechanika státusza indokolt excluded/adapter-required legyen. A forrás-/licencjóváírás átvett mechanikánál akkor is kell, ha az adapter új kód.

Tisztességes korlátok: csak tankra irányuló cleave/kúp; véletlen távoli célpontnál előjelzés és elérhető menekülőhely; ismételt teljes csoportkontroll és mozgáskényszer ne zárja ki egymás ellenjátékát. Solo esetben külső kiszabadításra kötelező FrostBlast nem engedett. Dispel/interrupt-követelmény csak a snapshot alapján rendelkezésre álló képességgel vagy alternatív ellenjátékkal. A bot képessége ugyanúgy számíthat, mint az emberé, a bot vezérlési korlátja is figyelembe vett.

Add: sajátActorId/EncounterId, kontrollált pool, szám/időkeret, nincs új bosscredit vagy bossloot/XP. Kezdő cap: Party/Raid10 legfeljebb 2, Raid25 legfeljebb 3 aktív add, kb 20 mp élettartammal, mechanikánként felülírható jóváhagyott keretben. A túlterhelés nem hozhat létre tickről tickre új summonáradatot.

## 8. PlayerBots illesztés

A natív mapId alapján felkerülő Naxx/Onyxia/MC stb. encounterstratégiák DM-ben félrevezetők lehetnek, mert a bossnév/entry már nem ugyanazt a harcot jelenti. A DM instance-ban a natív encounterrouting kikapcsolandó, miközben az általános class/spec/role rotáció megmarad. Kilépéskor a normál stratégia visszaáll; másik normál Naxx instance nem kap DM policyt.

A bot a mindenki számára látható castot, aggrót, groundaurát, trapet és explicit telegraphet használja. Egy scoped bridge publikálhat hazard alakot/hatókört, interrupt/dispel információt és biztonságos célpozíciót. Nem publikus jövőbeli fázist vagy sorsolt következő célt nem olvashat. A jelenlegi MaxAoeAvoidRadius 15 és whitelist-szemantika külön ellenőrzendő a nagy arénáknál.

Elsőként szabványos, a botmotor által már ismert vizuál/ground aura használható. Ha ez nem elég, kis PlayerBots fork-kiegészítés szükséges a DM nyilvános szerződéséhez. Nincs SQL vagy teljes mapkeresés botonként/tickenként. A tervezett bosscsomag csak akkor kerül az engedélyezett poolba, ha a szükséges botreakció is megvan.

## 9. Killcredit, XP, loot és emblémák

### Egyetlen jutalomút

RewardEventId alapja a hiteles encounter/actor halálesemény, nem a hiányzó Creature pointer és nem a lefutó hook száma. A run globális killcount egyszer nő; a személyes participation külön adat. Add, environment helper és service actor nem normál jutalomforrás.

Az XP-hez egyetlen, a natív realm rate/csoport/rested/pet/hook szabályt megtartó út szükséges. A jelenlegi manuális GiveXP és a natív KillRewarder párhuzamossága megszűnik. A DM extra XPMultiplier dokumentáltan egyszer alkalmazott; a realm 7x rate-et nem szorozzuk fel még egyszer véletlenül. A natív quest/rep/achievement/bind oldaleffekt alapból tiltott DM-owned enemyre, külön policyvel engedélyezhető.

Javasolt integráció: először a meglévő core hookok teljes megfelelésének ellenőrzése; ahol nincs kellően korai, külön reward/credit/bind veto, szűk, alapból változatlan eredményű core szerződés. Lehetőleg actorra szűrt kill-policy válassza külön az XP-t, lootot, pénzt, rep/quest/achievement creditet és permanent bindingot. A SetLootRewardDisabled önmagában nem megoldás: nem fedi le a későbbi PermBindAllPlayers ágat.

Alternatíva a kontrollált DM-surrogate creature template: megszüntethet natív entryfüggőségeket, de új ID/namecache/migráció/modelldata és más botillesztési árat jelent. Alapjavaslat az eredeti megjelenés/nevek megtartása a szükséges minimális per-actor core policyval; globális template const_cast vagy flagsExtra SQL átírás nincs.

### Loot és jogosultság

Mód/tier és szint adja az iLvl/RequiredLevel keretet, minden fallbackben kötelezően. Személyes itemnél a class/race/faction/skill/spell és tényleges fegyver-/páncélhasználat is ellenőrzött. A lootforrás-politika külön konfigurálható; induló javaslat a szintnek megfelelő PvE pool, PvP/vendor/crafted kivételek explicit engedéllyel. Ez termékbeállítás, nem a jelenlegi pool már létező garanciája.

Natív corpse loot nem keveredhet a generált loothoz. A csoportloot Need/Greed maradhat; a személyes completion más csatorna. Fázisváltás, add és respawn nem ad új bosslootot. Több boss több bosseseményt jelenthet, de a futam teljes aranykerete külön szabály; nem bossdarabszám×létszám arányban korlátlan.

A végső öléskor a résztvételi szabály szerint jogosult karakterek reward-claimje tartós. A 30 mp completion alatti out/disconnect nem törli a megkeresett jutalmat. Az encounterenkénti emblémához ugyanígy az adott boss jogosult rosterét kell rögzíteni. Néző, későn belépő, kizárt, nem jogosult vagy aktív részvétel nélkül jutalmat gyűjtő karakter kezelését közös policy vezeti. Emberi reward alapból; botjutalom külön opt-in, nem 100 bot által a gazdának továbbadott tokenfarm.

### EoT/EoF a 80-as expedíciókban

A felhasználó által kért kiosztás: Party → Emblem of Triumph (47241), Raid10/Raid25 → Emblem of Frost (49426). A céladatban mindkettő 80-as,80-as szintet igénylő emblem item. A DM kiosztás saját szabály, nem a natív RDF daily reward meghívása.

Javasolt konfigurációs szerződés, még nem implementált nevek:

| Kulcs/család | Jelentés / induló javaslat |
|---|---|
| `Rewards.Emblems.Enable` | A teljes emblémarendszer kapcsolója |
| `Rewards.Emblems.MinEncounterLevel` |80; a futam/encounter snapshot effektív szintje |
| `Rewards.Emblems.MinPlayerLevel` |80; a személyes jogosultság szintje az eseménynél |
| `Rewards.Emblems.<Mode>.Item` | Party 47241; Raid10/25 49426;0 tiltás |
| `Rewards.Emblems.<Mode>.<Tier>.PerBoss` | Induló javaslat 1,0 kikapcsolja ezt az eseményt |
| `Rewards.Emblems.<Mode>.<Tier>.Completion` | Induló javaslat 2,0 kikapcsolja ezt az eseményt |
| `Rewards.Emblems.DailyCap` | Opcionális személyes napi limit;0 nincs napi limit |
| `Rewards.Emblems.BotRecipients` | Alapból 0; gazdasági és botinventár-kezelési policyhoz kötött |

A teljes kulcsok `DungeonMaster.` prefixet kapnak. Mennyiségek mind a kilenc profilnál külön állíthatók, akár boss-only vagy completion-only is. A Party nem ad EoF-ot pusztán Mythic cím miatt, a Raid pedig nem vált EoT-ra attól, hogy kevesen indultak el. Jutalomváltozás csak új futamot érint.

A „80-as” alapértelmezés a generált harci snapshotra vonatkozik. Egy 80-ra skálázott Deadmines Party is jogosult lehet; egy eredetileg 80-as mapra alacsonyabb szintre generált futam nem. A boss 83-as szinteltolása mellett a futam 80-as bázisa számít. Vegyes csoportnál a 80 alatti karakter nem kap automatikusan 80-as emblemet attól, hogy a csoportátlag 80 közelében van. Eltérő szintpolitika csak explicit konfigurációval.

Idempotens kulcs: `(RunId, EncounterId vagy Completion, RecipientGuid, RewardKind)`, a konkrét item/count a claimben snapshotolva. Wipe, új bossfázis, out/in, reconnect, ismételt callback és worker retry nem növeli a már jóváírt mennyiséget. A napi limit számlálása és claim létrehozása tranzakciós; a szervernap/időzóna definiált. Limitbe ütközés eredménye előre rögzített, retry nem használhatja fel a következő nap keretét ugyanarra a claimre.

Az emblemet a core szabályos item/currency útján kell jóváírni. Nem közvetlen karaktertábla-módosítással és nem kizárólag klienspacketből. Telített tárgy/stack, currencymegjelenítés, reconnect és vendorhasználat külön próba. Tárgykézbesítési hiba esetén tartós claim marad; ha a core engedi a levelet, a melléklet az Item mentésével együtt kerül ugyanabba a tranzakcióba. A mailbox és Currency fül közti tényleges viselkedést nem feltételezzük ellenőrzés nélkül.

### Tranzakciós kézbesítés

Reward ledger állapot: earned → delivering → delivered/failed-retryable, egyedi DB kulccsal és idempotens workerrel. Új postai tárgy `SaveToDB(trans)` + mail + mail_items + claim állapot ugyanazon tranzakció része. Online bag/gold kézbesítésnél a core SaveInventoryAndGoldToDB/SaveGoldToDB útja és a ledger commit együtt vizsgálandó; hibánál ne maradjon csak memóriában átadott, de újra kiosztható tárgy.

Corpse loot és aktív Need/Greed roll mellett a run cleanup nem törölheti a még elosztás alatt álló tárgyat. Várakozási/lezárási szabály és diagnosztika szükséges. Mail/inventory/reward ledger tartóssági hibapontjai a VALIDATION kapui.

## 10. Angol kezelőfelület és teleport

A főszöveg tartalmazza a magyarázatot, aktuális mód/tier/szint/iLvl feltételeket, nem elérhető választás okát, emblémaszabályt és GM figyelmeztetést. Ezek valódi szövegek; nem `Note` actionre kattintható gossip-opciók. Egy nem elérhető Raid25 választás a szövegtörzsben szerepel okkal, nem látszik működő gombnak.

Csak végrehajtható művelet marad a listában: elérhető mód/tier, Start/Confirm, Back, Return to expedition, Leave. Az action végrehajtásakor a szerver újraellenőrzi a kapukat, a régi/hamisított gossip sender/action nem kerüli meg őket. Vissza és Goodbye marad natív UI művelet.

Példa szövegtörzs: `Raid 25 requires level 80 and average item level 232. Your group does not meet these requirements.` Másik: `Level 80 Party rewards: 1 Emblem of Triumph per boss, plus 2 on completion.` A számok az aktív profilból jönnek; nincs kézzel karbantartott, a configtól eltérő súgó.

A 3.3.5a gossip option packet nem ad disabled-sor jelzőt. Az npc_text külön lekérdezés/caching miatt személyre szabott szöveghez scoped NPC-text megoldás szükséges. Statikus, lokalizálható szövegek saját ID-vel; dinamikus adathoz előbb a meglévő API teljes alkalmasságát kell igazolni, szükség esetén kis core query-response helperrel. Nem frissítünk közös npc_text DB sort minden játékos menünyitásakor, és nem bízunk véletlen textId-cache felülírásban.

Előre csak jelleg, csoportméret/tier, követelmények, jutalom és becsült hossz jelenik meg. Pontos bossképesség, HP-fázis és seedből levezethető rejtett terv csak jogosult inspectben. Harcban olvasható angol warning/cast/telegraph segít az ellenjátékban.

`.dm out` saját eredeti visszatérési pontra visz, `.dm in` azonos RunId/instance biztonságos checkpointjára. Harc, halál, folyamatban lévő teleport, esés/jármű és idegen instanceállapot ellenőrzött. A botok visszatérése ugyanarra a futamra koordinált. Üres-run TTL után a lejárt futam nem állítható vissza új lootért.

Az RHC-szerű viselkedés működésbeli cél, nem hamis LFG állapot. A gyári RDF-szem adapter opcionális: csak a kliens-/LFG-csoportprotokoll teljes támogatásával; Raid25 nem kaphat úgy natív RDF flaget, mintha ötfős random heroic lenne. A fő funkció NPC és parancs alatt addon nélkül használható.

## 11. Életciklus, restart, legacy és statisztika

Runállapotok: preparing → active ↔ temporarily-empty → completing → completed; külön aborting/aborted. Encounter: planned/unspawned → ready → combat → defeated; evade/reset vissza ready, de nem új blueprint. Actor: planned, spawned/alive, unloaded, dead-confirmed, despawned, cleanup. Csak hiteles owned death vált creditet.

Wipekor ütemezett akciók, addok, hazardok, célzott aurák és ideiglenes GO-k takarítása; egyszer teljesített boss nem éled újra creditért. Encounterenkénti leash arénára/útvonalra korlátozott, nincs 5000-es körkeresés. Sikertelen reset safe-abortot eredményezhet, nem beragadt combatot vagy örök harci auraszivárgást.

Restart alapműködés: safe-abort + orphan recovery, tartós már megszerzett rewardkézbesítéssel. A journal a seed/profil/layout/roster/eredmény és jutalomesemények bizonyíthatóságát adja. Teljes harci checkpoint-resume nem a DMX1 képessége; külön későbbi policy lehet, csak teljes aura/GO/encounter/version és rollback szabállyal. Friss kód nem tölthet be inkompatibilis régi blueprintet csendben.

Javasolt additív táblák: `dm_runs`, `dm_run_participants`, `dm_run_encounters`, `dm_reward_claims`, opcionális `dm_reward_limits`, séma-/profilverzió. Pontos kulcsok, indexek és retention a megvalósításkor a meglévő sémához igazítottak. Aktív útban nem tickenkénti SQL: előkészítés/cached adat, aszinkron esemény/jutalomírás és korlátozott munkasor. Async callback nem tart raw Player/Creature/Session pointert; RunId/GUID alapján, tulajdonosi szálon újraellenőriz.

A meglévő core World/Map frissítési barrierét tiszteletben kell tartani. A puszta Session pointer-visszaadásból nem állítunk bizonyított párhuzamos adatrace-t; az új ütemezés viszont explicit thread-ownership szerződést kapjon. Reload új immutable configsnapshotot publikál, aktív futam nem olvas vegyes régi/új mezőket.

Disable: új indulás azonnal tiltott, aktív futam alapból drainelve; explicit abort policy biztonságos kivezetéssel. A damage/ownership védelmek az aktív run teljes lezárásáig működjenek, ne szűnjenek meg egy globális Enable 0 miatt.

Legacy challenge és roguelike ugyanazt a biztonságos actor/reward/session infrastruktúrát használja. Az eredeti módválasztás és statadat megmarad. A globális Kings StackAmount patch és a valódi paladin aura túlterhelése megszűnik; saját, capped buffdefiníció kell. A MaxBuffs valóban hasson, a uint32→uint8 szűkülés és floor-scaling túlcsordulás ellenőrzött. A jelen terv nem követel új Raid25 roguelike termékmódot; a meglévő út hibáinak rendbetétele kötelező.

Statisztika: run globális és személyes érték külön; mob/boss count nem személyenként összeadva. Rekordhoz seed, layout/generator/profile hash, mode/tier, levelband, roster és teljesítési feltételek. Teljes/rövid layout és eltérő profil nem versenyez félrevezetően egy időlistán. Régi rekordok legacy kategóriában maradnak; nincs adatvesztő törlés.

## 12. Konfiguráció és diagnosztika

Minden dokumentált kulcsnak legyen értelmezett fogyasztója és megfigyelhető hatása. A CONFIG-USAGE 49 gettert és 10 hívó nélküli kulcsot azonosít; ezeket implementálni, dokumentált aliasra terelni vagy deprecálni kell. Az EliteDamageMult, XP/gold/itemchance, Death.RespawnAtStart, Completion.Announcement, Rogue.MaxBuffs hatástalansága nem maradhat rejtett.

Konfigurációs családok: Admission; kilenc Mode/Tier profil; Maps/Layouts/CountPolicy; Actors/Eligibility; Geometry; Boss.Phases; Mechanics/Compatibility/Budgets; Rewards/Emblems; Session/Teleport/TTL; Bots; Legacy/Roguelike; Diagnostics. A paraméteres profilok fájlformátumát csak a szükséges szigorú parser és a core SQL-loader lehetőségeinek összevetése után választjuk ki. Nem kell egy új külső szolgáltatás; a scalar config és verziózott adatprofil elég.

Validáció: range, min≤max, véges float, értelmes küszöb/gap kombináció, létező spell/item/map, ütköző arénák, elérhető kapugráf, modekapacitás és ütemezési keretek. Hibás profil fail-closed és konkrét logok, nem csendes clamp az ismeretlen értékre. Egymásnak ellentmondó régi/új kulcsnál dokumentált precedencia és warning. Az alap time limit jelenleg kikapcsolt; a teljes maphoz nem vezetünk be véletlen kötelező 30 perces limitet. Ha engedélyezett, hosszúság-/profilfüggő és a UI-ban látható.

Operátori inspect: run/profile/layout/seed; roster/gates; actor ownership/faction/react/flags; méret és limiting reason; encounter/fázis aktuális állapot; aktív hazard/add; GO/gate feltétele; reward claim és retry ok. Játékosnak csak a szükséges magyarázat. Ratelimitelt hibalog, aggregált metric; nincs játékosjelszó vagy DB secret a jelentésben.

## 13. Teljesítmény és erőforráskeretek

A teljes map blueprint nem jelent minden NPC állandó aktív gridben tartását. Szakaszok előkészítve, közeledésre spawn/aktiválás; bossútvonal és visszatérés megtartott. Előfeltétel a hiányzó actor≠halott javítás. Boss/corpse/loot és event állapotot a grid unload nem veszíti el.

Külön aktív cap: run mob, boss, add, hazard, timer, geoquery; világösszes concurrent run és előkészítési queue. A jelenlegi MaxConcurrentRuns 20 és MaxMobs 160 nem automatikusan helyes egy 15 bossos raidhez, ezért teljesítménykeret és szakaszolás alapján hangolandó. Cap elérésekor szabályos defer/controlled degradation, nem gameplayt elrontó bosseldobás. Memória- és queuekorlát, TTL és cleanup idempotencia kötelező.

Geometria és pool előfeldolgozása egyszer/profile cache; AI-ban saját registry és térindex. Nincs tickenkénti SQL, mindenbotra teljesmapscan vagy 5000-es sugarú bosskeresés. Mérési összehasonlítás ugyanazon gép/build/botprofil mellett; a cél nem egy másik éles szolgáltatás terhelése. Elfogadási küszöbök a VALIDATION dokumentumban.

## 14. Megvalósítási sorrend és munkacsomagok

| Csomag | Tartalom | Függőség és kilépési feltétel |
|---|---|---|
| W00 | Rögzített baseline, R01–R40 trace, profil-/katalógusséma és forrásjóváírás | Terv elfogadott fejlesztési alap, Playerbot integráció tiszta |
| W01 P0 | ActorRegistry, teljes izoláció, valódi death-state, legacy elite-találgatás leválasztása | Két azonos mapú futam és unloaded actor regresszió helyes |
| W02 P0 | Reward ledger, mail Item-save, XP/native credit/bind szerződés | Egyszeri tartós kiosztás és változatlan normál világ |
| W03 P0 | Közös admission minimum; NPC pool/harci normalizálás/GM diagnosztika | Minden belépési/spawnút ugyanazt a policyt követi |
| W04 | MapProfile/EncounterDirector, arena/gategraph, staged population | Teljes bossroster, eventboss és újranyíló útvonal hiteles |
| W05 | Szelektív GO/helper és map-adapterek, mind 77 státuszának végigvezetése | Minden engedélyezett layout minden környezeti útja igazolt |
| W06 | GeometryService, nagyobb teremarányos látvány | Szűk/közepes/nagy aréna, útvonal és HD-képi próba helyes |
| W07 | Fázismotor, kompatibilitás, mechanic scheduler és hazard/add lifecycle |1/2/3 fázis, burst/heal/reset/death és fair kombinációk helyesek |
| W08 | Képességportok és PlayerBots bridge | Fire/Frost/Shadow+physical induló család, minden engedélyezett elem külön minősített |
| W09 | Loot eligibility, EoT/EoF és budgetek | Kilenc profil,80-as kapuk, cap és retry/claim helyes |
| W10 | Valódi szöveges angol UI, out/in, roster/súgó/diagnosztika | Hamisított/stale action nem bypass; cache és két kliens nem keveredik |
| W11 | Legacy/Rogue közös utak, buff/config/statok, restart/drain | Régi adat megőrzött, hatásos config és tiszta cleanup |
| W12 | Egység-/célzott runtime-/kliensvalidáció, teljesítménymérés | VALIDATION minden kötelező kapuja teljesült |
| W13 | Review, commit/push, célzott image és kiadás | Eredeti stack/network/IP, egy aktív realm, PR nélkül |

A csomagok kis reviewolható commitokra bonthatók. Kódfejlesztéskor a repository releváns C++/SQL/config/build és tesztszabályai újra elolvasandók. Átvett upstream kód megfelelő author/co-author és pontos forráscommit megjelölést kap. Az opcionális upstream PR továbbra sem engedélyezett.

Nem tekinthető késznek a lista, ha csak Deadmines kap új kézi profilt, miközben a többi map státusz nélkül marad. A 77-es mátrix minden bejegyzésére döntés kell; unused/test kizárás indokolt, a használható mapoknál konkrét adapter és validáció. A 4748 jelölt nem mind kötelezően végrehajtható képesség: a kizárt vagy adaptert igénylő státusz is kutatási eredmény. A runtime pool kizárólag igazolt elemekből áll.

## 15. Migráció, ellenőrzés és majdani kiadás

Új sémák additívak; régi adatok és NPC spawnhelyek megmaradnak. A DM base SQL nem fut újra. Core SQL csak a repository engedélyezett pending-update helyén; modulmigráció csak külön, a modul updater által ténylegesen felvett updatefájlként. A build/deployment modullistája és updater include útvonala külön ellenőrizendő, nem elég egy új SQL-t rossz mappába másolni.

Az éles indulás előtt új futamok drainelve, aktív completion/reward claim lezárva, schema/profile kompatibilitás ellenőrizve. Aktív run új verzióra átírása helyett safe-abort vagy befejezés. A DM disable később új futamokat állít meg, nem szakítja le a tulajdonosi védelmet. Ez nem igényel eredeti gépállapot-mentési projektet; a tartós karakteradat védelme és az additív migráció a változás része.

Fordítás a meglévő Linux buildkörnyezet Playerbot checkoutban; tesztelés a DM-re kijelölt izolált környezetben, az éles célkiszolgáló terhelése nélkül. A jelen körben nincs build. A majdani image tartalmazza a pontos core/modul/PlayerBots refet, profil-/migrációverziót és buildazonosítót, immutable tag/digest mellett. Csak a szükséges worldserver/DM konfiguráció frissül az eredeti `<local deployment path>` stackben. Másik realm vagy éles szolgáltatás újraindítása nem része ennek.

Kiadási kapu: az új kódra vonatkozó eredmények, nem a régi 6069 teszt újraidézése; végigjátszható teljes dungeon/raid útvonal; legalább egy teljes 15 bossos profil; normál világ regresszió; jutalom crash/retry és GM-off aggró; felhasználói HD-klienspróba. A kiadás után megfigyelendő: actor/hazard leak, stuck combat, claim backlog, XP/loot drift, map tick, bot stranded és orphan bind. Hibánál új DM futamok letilthatók a többi szolgáltatás érintése nélkül.

## 16. Javasolt alapdöntések

Teljes kiválasztott layout; csoportmérettől független bossroster;1–3 összes fázis; verziózott seedelt terv; eredeti környezet szelektív adapterrel; minősített Fire/Frost/Shadow+physical pool; nagyobb, geometriailag illesztett modellek; emberi személyes jutalom;80-as Party EoT és Raid EoF; közös 10-es jelentkezési minimum külön szigorúbb profilkapukkal; restart safe-abort, reward claim megőrzéssel.

Ezek tervezett induló értékek és szerződések. A forrásból igazolt hibák javítása és a méréssel hangolt értékek külön szerepelnek a munkacsomagokban. A kutatás minden területet lefed; a jövőbeli implementáció és klienspróba eredményét nem állítja előre sikeresnek.
