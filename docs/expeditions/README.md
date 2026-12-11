# Random Expeditions — research and roadmap

This directory keeps the accepted design, source research and implementation evidence for Dungeon Master.
The canonical plan and acceptance requirements remain the design baseline. The current source implements the
redesign; [the implementation inventory](dungeon-master-complete.IMPLEMENTATION.md) records each R01–R40
requirement and distinguishes automated/source evidence from remaining runtime and client checks.

The detailed documents are in Hungarian, matching the project discussion. The planned in-game UI remains English.

- [Implementation plan](dungeon-master-complete.PLAN.md)
- [40 requirements](dungeon-master-complete.REQUIREMENTS.md)
- [Research findings](dungeon-master-complete.RESEARCH.md)
- [Validation and acceptance](dungeon-master-complete.VALIDATION.md)
- [All 77 map entries](dungeon-master-complete.MAP-MATRIX.md)
- [Map-specific adapter roadmap](dungeon-master-complete.MAP-ADAPTERS.md)
- [Ability families and 33 initial port candidates](dungeon-master-complete.ABILITIES.md)
- [Pinned source references](dungeon-master-complete.SOURCES.md)

The research indexes 4,748 spell candidates (4,563 DBC-backed and 185 SQL-only). These are not an execution whitelist. Every enabled mechanic requires dependency, runtime, bot and client validation.

The roadmap includes full dungeon/raid layouts, configurable boss counts, 1–3 total phases, Fire/Frost/Shadow mechanics, working environment interactions, larger geometry-aware models, strict actor isolation and durable rewards. It also includes a configurable admission minimum level and level-80 emblem rewards: Party grants Triumph; Raid 10/25 grants Frost, with configurable amounts and eligibility.

Raw database exports, live configuration, character records and local test/runtime artifacts remain outside the repository. JSON filenames mentioned in the research refer to that local evidence package. No credentials or private keys belong in this documentation.
