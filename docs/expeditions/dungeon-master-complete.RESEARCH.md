# Dungeon Master — teljes kutatási jelentés

Dátum: 2026-12-11, Europe/Budapest. Hatókör: kizárólag a Dungeon Master modul és a működéséhez szükséges core/PlayerBots érintkezési pontok. Ez kutatás és terv, nem végrehajtott fejlesztés vagy új validált kiadás.

## 1. Rögzített alap és módszer

- Modul: `mortoize/mod-dungeon-master`, `feature/random-expeditions`, `8248f1c14eff272ba15d8b1dba81286d4f0a8a26`.
- Core: `mod-playerbots/azerothcore-wotlk`, `Playerbot`, `03fe795879c9b076116d7fcbc19499dfc871a48c`.
- PlayerBots: `b239315262c40ddb968ed6f14878aded345e908a`.
- Modul upstream alap: `trauntrow/mod-dungeon-master`, `612eaf804cd7fc4af74fde66d376a571a5550077`; a kutatáskor változatlan.
- Helyi forrás: Linux buildkörnyezet `<local deployment path>`.
- Élő viszonyítás: célkiszolgáló, az eredeti `<local deployment path>` stack aktív az aktív realm realmje. Csak olvasási lekérdezések történtek.
- A modul minden forrásfájljáról, konfigurációjáról és SQL-fájljáról sor-/funkcióleltár készült; a nagy manager és a roguelike rendszer is része a vizsgálatnak.
- A forrásból végigkövetett utak: indítás, csoport/szint/iLvl-kapuk, mapválasztás, privát instance, spawn, modellek, statok, AI, halál/fázis, wipe, jutalom, teleport, befejezés, leállítás/újrabelépés, statisztika, config és legacy mód.
- A célkiszolgáló `Spell.dbc`, `Map.dbc`, `CreatureModelData.dbc` állományának SHA256 értéke egyezik az elemzett helyi példánnyal.
- A kliens `Wow.exe` verziója `3.3.5.12340`, több HD patch-archívummal. A kliens nem lett elindítva vagy módosítva. A módosított M2-modellek teljes geometriai azonossága nem bizonyított pusztán a szerver DBC-jéből; ezt a képi próbák külön ellenőrzik.

Az „igazolt” az alábbiakban forrásból/adatbázisból levezetett tényt jelent. A kutatási jelölt és a gépi besorolás nem jelent biztonságosan használható képességet vagy végigjátszott mapot.

## 2. A jelenlegi rendszer

Az új Random Expeditions út három csoportméretet és három külön nehézséget ad. A szint/iLvl/létszám belépési szabályok és a harci snapshot már léteznek. A natív mapnehezség ettől külön fogalom: például egy DM Mythic party nem válik automatikusan natív heroic mappá.

A futam seedet, mapot, instanceId-t, résztvevőket, visszatérési pontot és lootkeretet kap. Az instance eredeti scriptjét DM script váltja fel. A DB ellenfeleket kiüríti, majd generált ellenfeleket hoz létre. A bossok saját ScriptedAI-t kapnak. A legacy challenge/roguelike út külön, régebbi működést tartalmaz.

A személyes befejezési jutalom csak csatlakozott emberi kliensnek jár az adott instance-ban; a boss-corpse loot csoportos. A karakterstatisztika és leaderboard táblák megmaradtak. A teljes aktív futam/harci állapot nem folytatható worldserver-restart után: a `DMX 1` jelölés biztonságos orphan recoveryt szolgál.

## 3. Tételes megállapítások

| ID | Megállapítás | Bizonyíték és következmény | Prioritás |
|---|---|---|---|
| F01 | A GM mód magyarázza a sárga/nem aggrózó állapot elsődleges esetét | A spawnok faction 14/REACT_AGGRESSIVE állapotot kapnak. a vizsgált admin karakter mentett beállításában aktív a GM bit. `Player::SetGameMaster` baráti frakciót állít; a DM aggrókeresése kihagyja az IsGameMaster karaktert. Normál játékosmódban külön ellenőrizendő. | P0 diagnosztika |
| F02 | Nem megfelelő harci jelöltek jutnak át | A jelenlegi SQL-előszűrésen átjut 5202 Archery Target,5674 Practice Target,15553 Doctor Weavil's Flying Machine és sok Target/helper. A modellméret ellenőrzése nem szemantikai NPC-szűrés. | P0 |
| F03 | A méretkorlát több lépcsőben túl konzervatív | Típusonként 0.55–1.00 közé szorított szorzó; trash 2.4, sok boss 3.2, nagy terem 8 célmagasság; 80%/70% térmargó; legkisebb sugárirány korlátoz. Ezek játékegységek, nem hitelesített fizikai méteradatok. | P1 |
| F04 | Az eredeti GO-interakciókat általánosan blokkoljuk | `CanGameObjectGossipHello` true-t ad a reserved-instance DB objektumaira; `ScriptMgr::OnGossipHello` és `GameObject::Use` emiatt korán visszatér. A kar/ajtó használata el sem jut a normál logikáig. | P0 |
| F05 | Az eredeti környezet más részei is ki vannak kapcsolva | DB ajtó/gomb nyitottra állítva; DB trap/chest törölve; eredeti creature spawnok eltávolítva; eredeti GO/creature AI felülírva. A tűzhez/kapuhoz szükséges helper is elveszhet. | P0/P1 |
| F06 | A mapkészlet lényegesen szűkebb a rendelkezésre álló világnál |48 regisztrált map, de 28 party+3 raid választható. A DBC 77 instance/raid típusú bejegyzést tartalmaz, köztük 3 üres/unused mapot;74-hez találtam instance-forrást. | P1 |
| F07 | A bossdarabszám a csoportmérethez van kötve | A fix 1/2/3 boss limit ténylegesen létezik. Az eredeti encounterjegyzék Deadmines 7, MC 10, Naxx 15 küzdelmet ad. A nyers elite spawnlista nem encounterjegyzék. | P1 |
| F08 | Sok valódi bossnak nincs statikus, közvetlen spawnpontja | Például Sneed, Tuten'kash, Ghaz'rilla, Kirtonos, Balnazzar, Ramstein, Majordomo/Ragnaros, Vazruden, Anzu, Yor, Svala és Drakkari Colossus esetén event/átalakulás/summon is kellhet. A koordináták egyszerű DB-másolása nem elég. | P1 |
| F09 | A jelenlegi AI hét elemből és egy gyorsulásból áll | Három alapbolt, cleave, ground fire, recovery, adds. Egy 35–55% HP küszöb gyorsítja a közös időközt. Ez még nem 1–3 eltérő fázis. | P1 |
| F10 | Régi, találgató „fázisfelismerés” él az új AI mellett | Halál után 5 mp múlva 5000 egységű környéki keresés és 40 egységen belüli idegen elite promoválása történik. Új környezeti helperrel vagy több bossal ez hibás előléptetést okozhat. Explicit encounter/fázis eseményre kell cserélni. | P0 |
| F11 | Több életcikluság csak mapId-t ellenőriz | A manager Update referenciakeresése, egyes population/stray/auto-rez ágak mapazonosságra támaszkodnak. A teljes izolációhoz minden ilyen útban mapId+instanceId+RunId kell. A veszélyes következmény konkrét reprodukciója külön regressziós próba; a hiányos predikátum forrásból igazolt. | P0 |
| F12 | Hiányzó creature objektum halálként kezelhető | Az Update `!c || !c->IsAlive()` feltétellel is adhat creditet. Többszakaszos/staged population mellett ez különösen hibás. A nem betöltött/nem spawnolt állapot nem halál. | P0 |
| F13 | Az XP két külön útból származhat | A core `Unit::Kill` natív `RewardPlayerAndGroupAtKill` útja után a DM saját `GiveKillXP` is fut, közvetlen `Player::GiveXP(xp,nullptr)` hívással. Ez nem ugyanaz a rate/rested/group/hook szabály. A DM XPMultiplier getternek nincs modulhívója. | P0 |
| F14 | A telt táskás postázásból hiányzik az új Item mentése | A két új Itemet postázó ág nem hív `SaveToDB(trans)`-t. A `MailDraft::AddItem` csak pointert tárol; a `SendMailTo` a mail és mail_items sorokat írja, a nem template-alapú új tárgyat nem menti helyettünk. Snapshotkor 0 DM/Roguelike melléklet volt, így ténylegesen elveszett meglévő mellékletet nem találtam. | P0 |
| F15 | Natív raidmentési mellékhatás lehetséges a DM boss ölésénél | A kiválasztott Onyxia/Golemagg/Maexxna sablonokban aktív az INSTANCE_BIND flag. A core Unit::Kill ezen az alapon PermBindAllPlayers-t hívhat, az eredeti boss-AI nélkül is. A DM végül a saját kötését elengedi, de a futamközbeni natív állapot és az 1 perces csoport-difficulty tiltás nem része a jelenlegi szabálymodellnek. | P1 |
| F16 | A PlayerBots natív stratégiát választ mapId alapján | `ApplyInstanceStrategies` Naxx/Onyxia/MC stb. stratégiát tesz fel, függetlenül a DM instance-tól. Egyes helper/trigger útvonalak bossnév/entry/eredeti encounterviselkedés alapján működnek. A dinamikus DM mechanikákhoz külön, instance-ra szűrt kezelés szükséges. | P1 |
| F17 | A botok általános AoE-kerülése sem korlátlan | Dinamikus aura, GO trap és trigger NPC kezelés létezik; alap MaxAoeAvoidRadius 15. A nagyobb vagy új alakú hazard és az előjelzés nem válik automatikusan ismertté. A whitelist itt kihagyást is jelent, nem minden esetben engedélyezést. | P1 |
| F18 | Tíz konfigurációs getternek nincs modulhívója | Debug, EliteDamageMult, BaseGold, GoldPerMob, GoldPerBoss, XPMultiplier, ItemChance, RespawnAtStart, Completion.Announcement, Roguelike.MaxBuffs. A mezők betöltése nem bizonyítja, hogy hatnak. A JSON részletes használati helyeket ad. | P1 |
| F19 | A loot használhatósági feltételei hiányosak | A jutalompool class/szint/iLvl/minőség alapján szűr, de race/faction, required skill/spell és tényleges fegyver-/páncélhasználat nincs teljesen modellezve. A forrás PvP/vendor/crafted politikát sem választ külön. Ez nem bizonyítja minden kiosztott tárgy hibáját, de a szükséges szűrések hiányát igen. | P1 |
| F20 | A statisztikai összesítés keverhet globális és személyes számlálókat | Minden résztvevő mob/boss számlálója nő, majd a leaderboard ezek összegét menti. Egy közös ölés így csoportmérettel többszöröződhet a run összesítésben. | P1 |
| F21 | A ranglista nem tartalmaz teljes futamprovenanciát | A mode/tier kategória 100+mode*10+tier, de seed, layout- és profilverzió nincs a táblában. Az overall lista különböző méretű és nehézségű futamokat is idő alapján kever. | P1 |
| F22 | A valódi nem interaktív szöveghez más UI út kell | Minden jelenlegi MenuLine tényleges gossip-opció. A 3.3.5a packetben nincs itt disabled-sor jelző. A fő szöveg npc_text ID-n jön külön queryből, és a kliens cache-eli; egy Note action vagy ikoncsere nem oldja meg. | P1 |
| F23 | A legacy Kings-probléma csak az aktív expedition módban van leválasztva | Expedition.Enable 1 mellett nincs közös SpellInfo patch. Legacy-only módban még globális StackAmount 255 módosítás és a valódi paladin Kings aura használata történik. Ez ismert upstream hiba, nem végleges javítás. | P1 legacy |
| F24 | A futam újraindítás utáni folytatása nincs implementálva | DMX1 csak jelölő, a seed/progress/door/phase/reward állapot nem teljes run journal. Biztonságos megszakítás működik; a checkpoint-resume külön termékdöntés és fejlesztés. | P1/P2 |
| F25 | A telepítési base SQL újrafuttatása elhelyezéseket írhat felül | dm_setup törli az 500000 NPC spawnjait/sablonját és újra beszúrja az eredeti helyeket. Új fejlesztéshez append-only update kell, a már rendezett városi pozíciók megőrzésével. | P0 migráció |
| F26 | A kért EoT/EoF tárgy létezik az éles adatban |47241 Emblem of Triumph és 49426 Emblem of Frost: ItemLevel 80, RequiredLevel 80, class 10, bonding 1. A pontos flags/stack adatok a CURRENCY-METADATA mellékletben. A kiosztást külön DM reward-policy és ugyanaz az idempotens ledger kezeli; nem a natív RDF daily rewardot használjuk. | Új követelmény |
| F27 | Nincs külön közös DM-jelentkezési minimum | A kilenc Expedition profilnak van MinLevel kapuja; jelenleg nincs általános Admission.MinLevel. A parancstáblában start/in/out/leave van, külön .dm join nincs. A felhasználó által kért join-szint a közös jelentkezési szolgáltatás feltétele lesz, minden felület alatt. Új parancs nem feltétele ennek. | Új követelmény |
| F28 | A DBC önmagában nem a teljes szerver-spellkészlet | A 190 DBC-ből hiányzó numerikus forráshivatkozás 187 külön ID; közülük 185 létezik az éles spell_dbc táblában. A core betölti az SQL-kiegészítést; NULL mező meglévő DBC-értéket tart meg. A teljes összevont jelöltkészlet 4748 ID. Két további hivatkozás 44955/97630 egyik adatforrásban sem található. | P1 katalógus |

## 4. Teljes képességkutatás

324 bossokat tartalmazó C++ forrásfájl (316 boss_ nevű+8 további), valamint 477 SmartAI castrekord vizsgálata alapján 4563 DBC-ben létező különböző varázslathivatkozás szerepel a jegyzékben. A névben SPELL konstans és egy adott forrásfájlhoz tartozás önmagában nem bizonyítja, hogy a fő boss castolja; helper, visual és gyermekvarázslat is lehet.

A jegyzék összeköti az ID-t a DBC-effektekkel, aura/target/radius adatokkal, forrásfájllal, SmartAI forrással, SpellScript-regisztrációval és DBC triggergráffal.742 jelöltnek van triggergyermeke,748-nak a vizsgált gráfban csatolt spell/aura scriptje.15 gráfban ismételt út/ciklusjelzés keletkezett; ez konzervatív statikus jelzés, nem automatikusan végtelen ciklus bizonyítéka.

Kutatási osztályok:1758 egyszerű szerkezetű, még harci validációt igénylő;2657 adapter-/függőségvizsgálatot igénylő;148 speciális/nem szokványos harci elem. Egyik osztály sem kész futtatási whitelist. A runtime SpellInfo-korrekciókat, SQL override-okat és pontos handler-szemantikát az egyedi jóváhagyás is ellenőrzi.

Minden mellékelt scriptnévhez találtam forrást; az aura_ kezdetű Nefarian-regisztrációk ellenőrzése is megtörtént. A fájlszintű függőségjelzés nem állítja, hogy a fájl összes spelle ugyanolyan függő.

Külön 33 kezdő portolási jelölt készült. Konkrét csapda: Wailing Souls 68899 fővarázslat,68871 gyermek-script-effekt; Shared Suffering 72368 fővarázslat, az azonos nevű másik rekord nem automatikus helyettesítő. Ezért nem helyes „minden boss spellID-ből véletlenül castolni”.

A záróellenőrzés az SQL-kiegészítést is feldolgozta: az EFFECTIVE-SPELL-CANDIDATES a 4563 DBC-jelölt és 185 SQL-only jelölt, összesen 4748 gyökér összevont indexe. A céladatban 4491 SQL spellrekord van; a vizsgált 4563 DBC-gyökérnél nincs SQL-felülírás, a SQL-kiegészítés viszont a triggerleszármazottakra is számíthat. Az összevont gráfban 761 gyökérnek van triggerleszármazottja,781-nek csatolt scriptje,22-nél ismételt út. Mind 654 egyedi érintett scriptnévhez van szöveges forrásmutató.

Három gyökér nyers triggergráfjában hiányzó ID látszik:44286→19229,62717/69409→4294967295. Ez nyers függőségjelzés, nem három bizonyítottan rossz bossmechanika: dummy/sentinel és scriptelt effekt esetén a handler dönt. A 44955 Nalorakk konstans csak deklarációként talált, a 97630 HexLord DK-képességtáblában is szerepel; mindkettő kizárt a DM engedélyezett poolból, amíg nincs igazolt runtime megfelelője.

Az összevont index is a SpellMgr hardcoded korrekciói/custom attribútumai előtti adatnézet. A negatív spell_script_names sorok első rankhoz kötését jelzi, a teljes ranköröklést és a tényleges runtime SpellInfo-t az egyedi jóváhagyás ellenőrzi. Az SQL-only mechanika kliensvizuálját is külön igazolni kell; szerveroldali létezésből nem következik teljes HD-klienses megjelenés. A korábbi 4563-as katalógus és 742/748/15 összesítése változatlanul a DBC-részhalmaz bizonyítéka, nem az összevont végösszeg.

## 5. Teljes mapkutatás

A MAP-MATRIX mind 77 bejegyzést tartalmazza: jelenlegi sorsolhatóság, instance script, található forrás, natív encounterek, DB ellenfél- és objektumszám, ajtó/gomb/csapda, VMAP/MMAP fájl jelenléte. A három forrás nélküli bejegyzés:44 unused Monastery,169 Emerald Dream,598 unused Sunwell Fix. Ezek nem hallgatólagosan támogatott játékterek.

Az Eye of Eternity esetén a v20 adatban nincs külön VMAP tree, ezért oda nem alkalmazható vakon ugyanaz a beltéri geometriai feltételezés. Scarlet Monastery és más többbejáratos map esetén a mapId nem azonos a szárnnyal/összefüggő útvonallal. Az encounter-adatokból valódi aréna- és haladási profil készítendő, nem egyszerű darabszám.

A környezeti viselkedés kategóriái: közönséges ajtó/gomb, bosskapu, nyomáskapcsoló/kar, ágyú/eszköz, trap/tűz, event-hullám, lift/transport, jármű/platform, teleporter, utility- és jutalomláda, környezeti helper. Ezek egy része általánosan kezelhető, más részéhez konkrét map-adapter szükséges. Az eredeti boss-scriptek visszakapcsolása nem helyettesíti ezt: az eredeti encounter és a generált encounter más állapotot képvisel.

## 6. Megőrzendő, korábban ellenőrzött alapok

- Mode/tier szétválasztás, entry gate és véges profile-validáció.
- Induláskori szint/iLvl snapshot; korlátozott gear multiplier.
- Privát instance, saját kötés, idegen bindingok tiszteletben tartása.
- Ownership map+instance+GUID; level/visual reassert, AP UnitMods normalizálás és rögzített fegyveridő.
- Ismételt halálhookok elleni credit/loot jelzők.
- Szint/iLvl lootkorlát a fallback ágakban is; emberi személyes completion reward.
- Eredeti visszatérési pont, ideiglenes out/in, üres instance időkeret, orphan bind recovery.
- Korábbi 6069 sikeres teszt,42 kötelező modulregresszió és 9 profile runtime-próba: a régi kiadás bizonyítéka, nem az új terv már elvégzett tesztje.

## 7. Upstream hibák kezelése

Az összes elérhető nyitott/lezárt issue és PR bekerült az UPSTREAM mellékletbe. A nyitott témák:

- #25 stuck combat: aggró/evade/helper/hazard/cleanup regressziócsomag része; nem tekintjük cím alapján minden esetben reprodukáltnak.
- #24 unkillable NPC: szemantikai poolszűrés+harci normalizálás; konkrét quest-NPC és aura eset ellenőrzése.
- #23 Kings stack: aktív expeditionben leválasztott, legacyben megoldandó.
- #22 config Buff warning: false-reporting elnyomása megvan, a konfiguráció szerződése továbbra is rendezendő.
- #16/#9 schema: jelenlegi id/CreatureImmunitiesId javítás és regresszió létezik; új migrációban nem vezethető vissza a régi séma.
- #17 összetett crashlista: a séma, iterator-élettartam, modellek, flag/gender és halál/loot útvonalak ellenőrzési listájához kapcsolva; más szerver állítását nem vesszük automatikusan saját reprodukciónak.
- #13 level revert: ownership védelem van, regresszió továbbra is kötelező.
- #12 individual progression: nincs ilyen modul a céltelepítésben; a DM belső phase/visibility szabályát ettől még explicitre kell tenni.
- #4 disable: új futamok tiltása és aktív futamok biztonságos lezárása külön policy; NPC láthatósága dokumentált legyen.

## 8. Bizonyítékok és korlátok

Források: a fenti pinned repók, module source index, LIVE-DM/ENCOUNTER-METADATA/CONFIG-USAGE mellékletek, eredeti v2 terv és korábbi privát tesztnaplók. Külső állításokhoz a core/API/DBC és upstream beszélgetések szolgálnak alapul, nem alternatív core-ra váltunk.

Az emblémák külső azonosító-ellenőrzése: [Emblem of Triumph](https://www.wowhead.com/wotlk/item=47241/emblem-of-triumph), [Emblem of Frost](https://www.wowhead.com/wotlk/item=49426/emblem-of-frost). A Classic játékszabályok nem válnak automatikusan a 3.3.5a DM jutalomszabályává; a céltelepítés saját tárgyadatait külön lekérdeztem.

Nem történt új build, live karakter/tárgy létrehozás, SQL adatváltoztatás vagy másik modul fejlesztése. A forráskutatás nem helyettesíti az új kód teljes útvonalas és HD-klienses ellenőrzését. Ezek konkrét elfogadási kapuk a VALIDATION dokumentumban, nem elhallgatott kutatási hiányok.
