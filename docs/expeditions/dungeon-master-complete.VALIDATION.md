# Dungeon Master — ellenőrzési és elfogadási terv

Állapot: a tervezett új működés ellenőrzési terve. Ebben a kutatási körben nem készült új kód, tesztfájl, build vagy runtime-próba. A korábbi 6069 sikeres teszt,42 kötelező regresszió és 9 profilpróba kizárólag a8248f1c kiadás előzménye, nem a mostani terv bizonyítéka.

## 1. Ellenőrzési rétegek

- **U — determinisztikus policy-/tervgenerálási teszt:** szintkapuk, RNG-stabilitás, kompatibilitás, HP-fázisok, ledgerjogosultság és gráf. Publikus eredményt vizsgál, nem a függvény saját számítását másolja vissza elvárt értéknek.
- **S — célzott izolált szerverpróba:** valódi core objektumok, DB-tranzakciók, instance/GO/AI/loot, PlayerBots, restart és packetút. A meglévő támogatott harness vagy kézi GM/console/SQL megfigyelés használható; ez nem engedély új live-stack e2e fájlok írására.
- **C — felhasználói 3.3.5a HD-klienspróba:** menücache, valódi nem interaktív szöveg, modell/plafon/mozgás, spellvizuál és Currency/loot működés. A kliens indítását a felhasználó végzi.
- **O — mérés/operátori bizonyíték:** version/ref/hash, metric, eseménynapló, tartós claim és leállítás utáni állapot. Titok és személyes accountadat nem kerül nyilvános artifactba.

Egy statikus forrásgrep nem helyettesít egy bosscastot; egy GM `.die` nem igazolja az ellenjátékot; egy hálózati gossip-opció jelenléte nem igazolja a helyes magyarázó szöveget. A kézi próba elfogadható, de megismételhető lépések és megfigyelt eredmény tartozzon hozzá.

## 2. Követelmény → bizonyíték

| ID | Réteg | Kötelező megfigyelés |
|---|---|---|
| R01 | U/S | Ugyanazon seed+verzió+snapshot blueprintje betöltési/iterációs sorrendtől független; wipe/out/in nem reroll. Több seed tényleges tartalmi változatosságot ad, nem csak új RunId-t. |
| R02 | U/S | Mind a 9 mode/tier profil külön indul; Party/10/25 keret és native mapdifficulty nem keveredik, bossdarabszám nem 1/2/3-ra visszaeső. |
| R03 | U/S | Minden egyéni és átlagkapu küszöb−1/küszöb/küszöb+1; szint, iLvl, létszám és bot ugyanazt a döntést adja NPC/parancs alatt. Hibás profil fail-closed. |
| R04 | U/S | Indítás utáni gearcsere/configreload nem módosít meglévő boss statot, fázist, lootot vagy emblémát. Következő futam új snapshotot kap. |
| R05 | S/C | GM-off Alliance és Horde karakterre, valamint botra minden engedélyezett szerep LOS/range szerint piros és támad; evade/reset után is. |
| R06 | S/C | GM-on valódi szöveges figyelmeztetés, nincs rejtett módváltás. GM-off adminjog megtartott; normál hostile/aggró működik. |
| R07 | U/S |5202/5674/15553 és megvizsgált helper/air-only minták nem generálhatók harci ellenfélként; érvényes combat Mechanical és földi sárkány kontrollminta megmarad. |
| R08 | U/S | Trash/boss/rare/add/respawn/pótlás mind ugyanazon policy; direkt, szűrőt kerülő spawnút nem hoz tiltott ellenfelet. Environment külön engedélyezett. |
| R09 | S/C | Keskeny/közepes/nagy aréna; legalább több eltérő natív méretű modell. Nagy terem bossai látványosan nagyobbak lehetnek és nem mind player-méretűek. |
| R10 | U/S/C | Plafon, oszlop, lépcső, ajtó, lejtő, fordulás és teljes leash útvonal; jobb pont/modell előbb választott. Reach/melee és HD-modellek nem hibásak. |
| R11 | S/C | Minden engedélyezett layout minden szükséges ajtó/kar/trap/tűz/eszköz/helper útja működik; a GO-use nem tér vissza általános DM vétóval. |
| R12 | U/S | Encounter kill → megfelelő kapu/checkpoint; dupla death/reset nem léptet kétszer. Egy környezeti elite nem válik bossfázissá. |
| R13 | S | Teljes Deadmines 7, MC 10 és Naxx 15 profil ellenőrzött; a tényleges kiválasztott arénajegyzék és completion megegyezik. Többtestű encounter nincs véletlenül többször számolva. |
| R14 | U/S | Native és min/max policy; szűk intervallum, szélsőérték, túl sok boss és elérhetetlen aréna. Hibás gráf teleport előtt elutasított. |
| R15 | O/S | Mind 77 mapnak indokolt státusza van; minden engedélyezett profilhoz route/environment/runtime bizonyíték. A 3 unused map nem kerül automatikusan poolba. |
| R16 | U/S | Eventboss aréna nem tűnik el statikus spawn hiányában. Scarlet Monastery/Dire Maul layout nem teleportál nem kapcsolt szárnyba. |
| R17 | U/S | Kényszerített 1/2/3 összes fázis,0/1/2 váltás; küszöbök csökkenők, egyediek, gap és HP-ablak teljesül; heal nem léptet vissza. |
| R18 | U/S | HP pontosan küszöbön/előtte/utána, több küszöb egy ütésben, halálos burst és váltás alatti cast. Valódi eltérő loadout, nincs egymásra boruló fáziscast vagy HP-lock. |
| R19 | U/S/O | Minden runtime pool-elem enabled státuszú, verziózott és forráshoz kötött. DBC+SQL/NULL-fallback, ranköröklés és runtime korrekció ellenőrzött. Candidate-only vagy nem létező ID nem castolható. Fire/Frost/Shadow működő képviselői igazoltak. |
| R20 | S | Minden engedélyezett mechanika pontos root/trigger/script/helper útja, normál/heroic és több szint próba. Globális SpellInfo és normál encounter nem változott. |
| R21 | U/S | Solo külső segítségre szoruló freeze nélkül; nincs escape-kényszer+teljes root kombináció. Range/LOS, interrupt/dispel és szerepkapuk működnek. |
| R22 | S | DM mapon nincs idegen natív bossstratégia; melee/ranged/heal bot reagál cast/hazardra. Normál mapra visszatérve natív stratégia visszaáll. |
| R23 | S/C | Info/locked ok/GM szöveg nem szerepel kattintható optionként. Két különböző játékos cache-e nem keveredik; csak elérhető műveletek kattinthatók. |
| R24 | S/C | Előzetes UI csak jelleget és publikus követelményt/jutalmat mutat. Harcban olvasható telegraph; fázisküszöb és konkrét spell előre csak jogosult inspectből elérhető. |
| R25 | S/C | Out→saját returnpoint, in→azonos run/instance/checkpoint. Combat/death/pending/falling/vehicle tiltás; botok követik a saját futamot. Lejárt runra nincs visszaút/reroll. |
| R26 | U/S | Leadercsere, kick/leave, logout, reconnect és utolsó ember távozása. Backfill nem bypass; botok nem tartanak örök üres sessiont. |
| R27 | S | Wipe/reset/evade/death/abort minden hazard/add/timer/aura/GO erőforrást kitakarít. Ugyanaz a blueprint, már jóváírt credit nem ismétlődik. |
| R28 | S | Két egyidejű, azonos mapId-jú DM futam és egy natív instance; egyik sem érinti a másik aktorát, petjét, lootját, rezét vagy bindját. |
| R29 | S | DM-owned natív raidboss-template ölés nem hoz nem szándékolt XP/quest/rep/achievement/bind mellékhatást. Ugyanezen template normál instance-ban eredetileg működik. |
| R30 | U/S | Level/iLvl határ minden elsődleges/fallback ágon; class/race/faction/skill használhatóság és Need/Greed. Nincs véletlen natív raidloot. |
| R31 | S/O | Ismételt death/callback/retry/reconnect alatt egyszeri tartós claim. Bag-full mailhez item_instance és mail_items együtt megvan; crashpontok nem okoznak duplikációt/vesztést. |
| R32 | U/S | Realm rate, rested, group, pet/bot és DM multiplier számszerűen ellenőrzött, egyetlen útból. Bossphase/add nem termel új bosslootot vagy aranykeretet. |
| R33 | U/S | Ugyanazon közös boss 1 run kill, több személyes participation lehet; leaderboard nem szoroz létszámmal. Eltérő layout/profil nem kerül félrevezető időrangsorba. |
| R34 | U/S/O | Minden új és rendezett régi kulcs érvényes/hibás érték, tényleges hatás, precedence/reload. Drain alatt ownership/damage védelem nem kapcsol ki. |
| R35 | S | Legacy és Rogue indítás/floor/completion/end helyes. Kings globális változatlan, MaxBuffs valóban korlát, nincs uint8 wrap vagy normál paladin aura sérülés. Régi stat megmarad. |
| R36 | S/O | Restart/abort/orphan cleanup; rossz verziójú blueprint nem töltődik némán. Earned reward újraindítás után kézbesíthető, aktív combat nem tekintett automatikusan folytathatónak. |
| R37 | S/O | Teljes nagy map staged betöltése nem ad unloaded actorra creditet. Actor/hazard/queue cap és TTL helyes; ismételt futamok után nincs növekvő leak. |
| R38 | S/O | Additív migráció ismételhető és kompatibilis; NPC-városi koordináta/karakter/legacy adat változatlan. Pinned Playerbot image, csak eredeti stack DM célpont, PR nélkül. |
| R39 | U/S/C | Party EoT, Raid10/25 EoF; effective 80 és player 80 határ; mennyiség/boss/completion/kapcsoló/napi cap; wipe/out/in/retry nem dupláz. Currency és vendor működik. |
| R40 | U/S/C | Közös minimum−1/pontosan minimum/+1; szigorúbb profilkapuval együtt. Átlag és magasabb leader nem enged alatta lévő embert/botot; elutasítás angol szövegben érthető. |

## 3. Kritikus forgatókönyvek részletezése

### A. Normál világ és futamok izolációja

Két azonos mapot használó DM run, különinstanceId/RunId, és egy normál instance. Az egyik DM-ben bossölés, wipe, auto-rez, phasechange, out/in és stray cleanup; a másik kettőben HP/actor/GO/bind/reward változatlan. Player summon/pet environment helperrel együtt marad. Ugyanaz a boss entry két helyen sem azonos encounter.

Az unloaded/not-yet-spawned actor nem dead-confirmed. Grid unload és szakaszos populáció mellett killcount/XP/reward nem nő. Valódi halálesemény után ismételt update/deathhook/recovery ugyanazt az egyszeri eredményt adja. A normál világ raidbindingja, quest/rep/achievement és eredeti paladinKings stackje kontrollpróbával megmarad.

### B. Jutalom és tranzakcióhibák

Hibapontok: claim-létrehozás előtt/után; tárgy létrehozása után; inventory/mail tranzakciócommit előtt/után; kézbesítési státusz visszaigazolása előtt; kliens disconnect és worldserver restart. Minden pont után egyetlen gazdasági eredmény legyen, ne csak egyetlen logüzenet.

Telt bag: az új item_instance sor létezik, mail_items arra mutat, a levelet a címzett ténylegesen át tudja venni. Normál bag, teljes stack, több különböző reward, offline címzett és hiányzó/hibás itemdefiníció is próbálandó. A DB unique key védi a párhuzamos újrafeldolgozást. Kiosztott bagitem/gold nem marad csak memóriában ledgercommit mellett.

Végső bossnál jogosult játékos azonnal outol vagy disconnectel; a későbbi completion-jutalma megmarad. Későn érkező/nem jogosult tag nem válik automatikusan jogosulttá. Aktív Need/Greed rollt a completion teleport/cleanup nem semmisít meg. Bossaddnak nincs eredeti bosscorpse-lootja és extra XP-je.

### C. Emblémák pontos határai

Party mindhárom tier →47241; Raid10 és Raid25 mindhárom tier →49426. Kapcsoló 0, item 0, PerBoss 0, Completion 0 külön tiltás. Bossphaseváltás nem bossreward. Utolsó boss és completion külön esemény, mindkettő szándékosan egyszer adhat a saját konfigurált mennyiségéből.

Effektív futamszint 79/80 és személyes szint 79/80;80-as futam 83-as boss-offsettel;80-ra skálázott régi dungeon; alacsonyabb szintre állított eredetileg 80-as map. A jutalom a blueprint szintjét használja, nem a map neve vagy az aktuális, esetleg megváltozott gear alapján dönt.

Napi cap pontosan elérve, eggyel alatta/felette; két rewardworker és két egyidejű boss/completion claim; napváltás; retry a következő napon. Az earned claim mennyisége nem változik új configtól vagy új napi kerettől. Az emblem Currency fülön és a megfelelő vendortranzakcióban látszik, logout/restart után is. Botjutalom alapból nincs, opt-in külön ellenőrzött.

### D. Fázisok és képességek

Determinált seedekkel legyen 1/2/3 fázisú boss. Ellenőrizzük a küszöbön álló HP-t, kerekítést, több küszöb egyszeri átütését, gyógyulást, fázisváltás alatt megszakított castot, evade-et és a halál utáni üres ütemezőt. Halálos burst nem kényszerít mesterséges túlélést; átugrott fázis kötelező AoE-ja nem halmozódik.

Minden mechanikának saját tényleges runtime próbája kell: caster, target, root/child, SpellScript, normál/heroic, DM tier, különböző szint/HP/gear, resistek, immunitás, LOS/range, kontroll és scaling. Egyszerű DBC-eltérés helyett a harcban mért hatás számít. Alacsony szinten nem maradhat raidméretű fixsebzés; százalékos/instantkill mechanika nem kezelhető automatikusan normál sebzésként.

Fairness: solo FrostBlast külső kiszabadítás nélkül ne legyen; root+meneküléskényszer kizárás; nincs biztonságos hely nélküli teljes aréna AoE; interrupt/dispel csak lehetséges ellenjátékkal. Több hazard átfedése és bossmelee együtt sem eredményezhet garantáltan teljesíthetetlen mintát a választott profilban.

### E. Mapok és környezet

Minden enabled layoutnál útvonalbejárás belépéstől completionig, nem csak spawnlistaellenőrzés. Kapu zárás/nyitás/wipe/reset, utility item, eventből létrejövő boss és checkpoint külön rögzített. A környezeti tűz/csapda megfelelően jelez, sebez és takarít; szükséges helper megmarad; eredeti reward chest nem ad natív lootot.

Speciális minták: Deadmines ágyú; több szárnyas map; hullám/event map; lift/teleporter; jármű/platform; többtestű encounter; nagy teljes raidprofil. Naxx 15 nem igazolt egyetlen bosslövéstől vagy a 15 template betöltésétől. A kapugráf jövőben megnyitható szakasza nem kerül hibásan kihagyásra az induláskori reachability miatt.

Geometria: talajhoz viszonyított modellmagasság és szélesség, mennyezet, oldalirány, fordulás, lépcső/ajtó és legnagyobb fázis. A külön HD-patch miatt szervergeometria mellett képi áttekintés is kell. A játékban mért collision/reach és a képernyőn látható modell külön megfigyelés.

### F. Menü, cache és teleport

Két eltérő szintű/iLvl-ű/csoportú karakter egymás után és egyszerre nyitja ugyanazt az NPC-t. Saját követelmény/jutalomszöveget lát, cache-ből nem a másik állapotát. Tiltott/info sor nem option; packet és kattintás is ellenőrzött. Hamisított vagy korábban még elérhető, azóta elavult action újraellenőrzött és biztonságosan elutasított.

Out/in harcon kívül ugyanabba a futamba tér vissza; combat/death/falling/vehicle/pending alatt nem visz el. Elrontott destination, instance TTL, restart utáni orphan és másik bind esetén biztonságos hiba. Leadercsere és reconnect nem új sorsolás; gazdátlan botcsapat nem őriz örökre futamot.

## 4. PlayerBots és teljesítmény

Botpróbák: tank/heal/melee/ranged vegyes Party, Raid10 és Raid25; egyedül ember+botcsapat; több ember vegyes bottal. A bot reagál kúpra, ground hazardra, castinterruptre, dispelre és addcélpontra, de nem indul el még nem jelzett jövőbeli mechanika elől. A natív stratégia csak a DM runban leválasztott. Nagyobb mint 15 sugarú vagy nem kör alakú hazard külön eset.

Mérési alap azonos hardver/ref/build/profil mellett, üres és normál terhelésben. Mérendő: map/world tick p50/p95/p99, aktív actor/hazard/timer, előkészítési idő, SQL query/queue/latency, claim backlog, memória és botdöntési költség. A tesztterhelést izolált környezetben fokozzuk Party→Raid10→Raid25→több egyidejű run irányba, a konfigurált capig. A célkiszolgáló más éles szolgáltatásait nem terheljük próbából.

Kezdő elfogadási célok: nincs szinkron tickenkénti DM SQL vagy teljesmapscan; a hasonló aktív actor/bot/hazard terheléshez tartozó p95 steady tick legfeljebb 10% romlás a rögzített baseline-hoz képest; nincs tartósan növekvő queue/claim backlog. Ha a baseline eleve túlterhelt, előbb izolált mérési környezet kell, nem mesterségesen elfogadott százalék.

Ismételt indítás/befejezés/wipe/out/abort után az actor/hazard/timer/run registry visszatér az induló állapotra. A DB-ben csak a retention szerint szándékosan megtartott journal/claim/stat marad; a memória nem nő futamszámmal korlátlanul. Cap fölött kontrollált elutasítás/defer, nincs félbetöltött boss vagy hiányzó arénák mellett completion.

## 5. Kiadási kapuk és eredményjegyzék

1. R01–R40 mindegyikének van megfigyelt eredménye vagy konkrét indokolt, a végleges runtime poolt nem érintő kizárása. A követelmény nem teljesül pusztán a hozzá rendelt teszt nevével.
2. Nincs nyitott P0 credit/izoláció/mail/actor/környezeti blokkolás. A normál világ kontrollpróbái sikeresek.
3. Minden enabled map/layout és mechanika saját bizonyítékot kap; a jelölt katalógus nem minősül jóváhagyottnak tömegesen. A teljes mapmátrix státuszos.
4. Mind 9 profil, GM-off mindkét frakció, többbossos teljes dungeon/raid, wipe/reconnect/restart, claim crash/retry és új minimumszint/embléma szabály ellenőrzött.
5. Additív migráció, NPC- és karakteradat-megőrzés, eredeti hálózat/stack és pontos image digest dokumentált.
6. A felhasználói HD-klienspróba eredménye rögzített; nélküle a képi/cache/currency elfogadás nem állítható befejezettnek.

Eredményrekord mezői: idő, core/DM/PlayerBots ref, generator/profile/catalog hash, esetazonosító, seed/map/layout/mode/tier, precondition, lépések, megfigyelt eredmény, log/DB/képi bizonyíték, pass/fail és fennmaradó konkrét hiba. Személyes accountadat és secret redaktált. Új kiadásnál a korábbi 6069-es szám mellett az új kódra ténylegesen futtatott ellenőrzések külön szerepelnek.
