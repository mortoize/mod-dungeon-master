# Képességcsaládok és kezdő portolási jelöltek

A teljes gépi jegyzék 4563 különböző, DBC-ben létező hivatkozást tartalmaz. Ez nem végrehajtási whitelist. A következő 33 bejegyzés konkrét portolási céljelölt, az alapoktól a külön adaptert igénylő családokig. A jóváhagyás része a célzás, triggerlánc, caster típusa, teljes függőség, skálázás, ellenjáték, botreakció és runtime próba.

Az SQL-kiegészítést is tartalmazó végső EFFECTIVE-SPELL-CANDIDATES index 4748 jelöltet ad:4563 DBC+185 SQL-only. Egyik sem automatikusan engedélyezett; a SpellMgr korrekciói/rank-scriptjei és a kliensvizuál is része az egyedi jóváhagyásnak. A 33-as táblázat tudatos kezdő portlista, nem az összes feltárt jelölt leszűkítése vagy a teljes pool előzetes engedélyezése.

| ID | Név | Forrásfájl | Script/trigger függőség | Előzetes besorolás |
|---:|---|---|---|---|
| 47773 | Firebomb | boss_magus_telestra.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 56908 | Flame Breath | boss_sartharion.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 28794 | Rain of Fire | boss_faerlina.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 71785 | Conflagration | icecrown_citadel.cpp | triggerlánc | adapter/funkcionális függőségvizsgálat |
| 66681 | Flaming Cinder | boss_koralon.cpp | spell_voa_flaming_cinder | adapter/funkcionális függőségvizsgálat |
| 62680 | Flame Jets | boss_ignis.cpp | triggerlánc | adapter/funkcionális függőségvizsgálat |
| 61924 | Lava Burst | boss_hodir.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 66879 | Burning Bite | boss_northrend_beasts.cpp | triggerlánc | adapter/funkcionális függőségvizsgálat |
| 28478 | Frostbolt | boss_kelthuzad.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 47772 | Ice Nova | boss_magus_telestra.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 62597 | Frost Nova | boss_thorim.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 48094 | Intense Cold | boss_keristrasza.cpp | triggerlánc | adapter/funkcionális függőségvizsgálat |
| 49034 | Blizzard | boss_novos.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 27808 | Frost Blast | boss_kelthuzad.cpp | spell_kelthuzad_frost_blast | adapter/funkcionális függőségvizsgálat |
| 62478 | Frozen Blows | boss_hodir.cpp | triggerlánc | adapter/funkcionális függőségvizsgálat |
| 62188 | Biting Cold | boss_hodir.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 66021 | Icy Touch | boss_faction_champions.cpp | triggerlánc | adapter/funkcionális függőségvizsgálat |
| 68982 | Phantom Blast | boss_devourer_of_souls.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 27810 | Shadow Fissure | boss_kelthuzad.cpp | nincs közvetlen script/DBC-trigger jelzés | adapter/funkcionális függőségvizsgálat |
| 62659 | Shadow Crash | boss_general_vezax.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 57942 | Shadow Bolt Volley | boss_herald_volazj.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 71001 | Death and Decay | boss_lady_deathwhisper.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 68820 | Well of Souls | boss_devourer_of_souls.cpp | triggerlánc | adapter/funkcionális függőségvizsgálat |
| 68899 | Wailing Souls | boss_devourer_of_souls.cpp | triggerlánc | adapter/funkcionális függőségvizsgálat |
| 72368 | Shared Suffering | boss_marwyn.cpp | spell_hor_shared_suffering_aura | adapter/funkcionális függőségvizsgálat |
| 64450 | Summon Unleashed Dark Matter | boss_algalon_the_observer.cpp | nincs közvetlen script/DBC-trigger jelzés | adapter/funkcionális függőségvizsgálat |
| 16856 | Mortal Strike | boss_bjarngrim.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 15578 | Whirlwind | boss_thorim.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 72149 | Shockwave | boss_the_lich_king.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 53509 | Pound | boss_anubarak.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 50827 | Ground Slam | boss_krystallus.cpp | triggerlánc | adapter/funkcionális függőségvizsgálat |
| 15284 | Cleave | boss_icecrown_gunship_battle.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |
| 8599 | Enrage | boss_ossirian.cpp | nincs közvetlen script/DBC-trigger jelzés | egyszerű struktúra; harci próba szükséges |

## Kötelező különbségek

- Azonos nevű rank/trigger/visual nem feltétlenül a boss által ténylegesen castolt fő spell.
- Wailing Souls fővarázslat 68899;68871 script-effect gyermek, nem önálló kész mechanika.
- Shared Suffering fővarázslat 72368; azonos nevű gyermekváltozatok nem helyettesítik automatikusan.
- Sapphiron Blizzardjához a summon/helper életciklus is szükséges, nem elég egy spellID.
- Intense Cold/Biting Cold és mozgáskorlátozás együtt külön kompatibilitási szabályt igényel.
- Frost Blast: külső segítségre szoruló befagyasztás solo módban tiltott vagy más ellenjátékú változat szükséges.
- Raid/Heroic native SpellScript nem támaszkodhat a generált nehézség helyett a map natív normal/heroic állapotára.
- A jelenlegi alap három iskola Fire/Frost/Shadow; a teljes leltár minden schoolt tartalmaz. A motor school-maskot kezeljen, a többi iskola engedélyezése profilfüggő.
- Átvett mechanika/kód esetén forráscommit és eredeti szerző jóváírása szükséges.
