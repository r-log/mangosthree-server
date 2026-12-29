# The architecture

What the code is, measured on this commit on 2026-12-23. Every number in the body comes from a command in the
appendix, and the gates in `src/tests/` hold the rules. Code comments and gate messages point at sections of this page
by number (sections 1, 2, 4, 6, 7 and 9), so the sections keep their numbers.

## 1. Layers and the include direction

A layer includes only what its row allows, and nothing includes upward. `proto` is the wire library near the bottom
that session and motion build on: session includes it 234 times, the motion layer 23 (8 from the kernel's writers,
15 from `movement/`), and `src/proto` itself includes only `src/shared`.

| Layer | Directories | May include |
|---|---|---|
| app | `src/mangosd/`; `src/game/app/` (`World`, `WorldConfig`, `GameEventScheduler`, `CharacterDatabaseCleaner`); `src/game/Harness/`; `src/game/AuctionHouseBot/` | everything |
| scripts | `src/scripts/`: `surface/` (what a script may call), `dispatch/` (the one implementation of the core's hook interface), `legacy/` (SD3); `src/scripts/commands/` (the commands, `Chat`, `CommandMgr`) and `src/scripts/dbscripts/` (`ScriptMgr`, `ScriptAction`). No new-content directory exists yet | everything below app |
| session | `src/game/session/`: `WorldSession`, `OpcodeTable`, `SessionRegistry`, the gateway, `handlers/<domain>/` (combat, connection, economy, entities, maps, pvp, social, spells) and `packets/<domain>/` (chat, combat, economy, entities, maps, pvp, quests, social, spells) | domain, data, motion, proto, persistence, foundation |
| domain | peers: `entities/`, a folder per kind of object (`object/`, `unit/`, `creature/`, `player/` and its twelve sub-folders, `item/`, `gameobject/`, `corpse/`) and `motion/`; `spells/` (`pipeline/`, `auras/`, `handlers/`, `hooks/`, `classes/<class>/`); `combat/`; `maps/` and `maps/grid/`; `ai/`; `social/`, a folder per topic (`arena/`, `calendar/`, `channels/`, `friends/`, `groups/`, `guilds/`, `lfg/`, `mail/`, `tickets/`); `pvp/battleground/`, `pvp/outdoor/`; `economy/` | data, motion, persistence, foundation (**not** proto) |
| data | `data/stores/` (the 43 stores), `data/records/` (the row types several of them share), `data/hooks/` (the interfaces), `data/dbc/` (the client data), `data/world/` (`ObjectMgr`, its loaders and the world tables), `spells/data/` (the spell tables, `SpellAuraDefines`) | persistence, foundation |
| motion | `src/motion/` (the kernel) and `src/motion/movement/` (splines and the movement record) | proto, foundation |
| proto | `src/proto/` (`WorldPacket`, `Opcodes`, the codecs in `wire/`) | foundation |
| persistence | `src/shared/Database/` (the driver) and `src/game/persistence/{characters,login,world}/` (repositories: namespaces of free functions over plain rows) | foundation |
| foundation | the rest of `src/shared/` (`ObjectGuid` in `Utilities/`, the game clock in `Time/`, the network engine in `net/`) | nothing |

`realmd` is a separate program on foundation and persistence. `src/tests/` may include anything. The interfaces in
`data/hooks/` are how lower layers reach upward without including: `ScriptHooks` (the core calls the scripts), `CommandHooks`
(the GM commands), `DbScriptHooks` (the database scripts), `BattleGroundHooks`, `OutdoorPvPHooks`, `GroupHooks` (a kill
or a heal tells pvp and groups), `WorldBroadcast`, `ServerControl`, `ResetSchedule`, `GameConfig` (the configuration,
read-only) and `TerrainFacts`; `mangosd` or `World` installs each.

**Today:** no include line goes against the table (`layers.py src against`: 0; `CheckLayout`: 0).

**Inside the domain tier.** The domain directories are peers and may include each other. Two seams are gated from
both sides, `entities/player` and `spells/aura`: each include into them from another directory, or from the seam's
own peer, is one line of `src/tests/layout_allow.txt`, keyed per includer file and header, and cannot grow. A line may
change its includer file in the PR that deletes the old one, within the same layer pair and header; a file that
reached a header only through a header a PR cuts may include it directly in that PR, listed with the reason
`reached through <header> before #<PR>`. Any other new edge is fixed, not listed. Every other cross line between
peers is counted by layer pair and reported, not gated: the peers are one tier (section 6), and their coupling is
reduced where the code is changed.

**Today:** 310 seam lines listed (into `entities/player`: spells 72, entities 68, social 46, pvp 41, maps 13, economy
10, combat 6, ai 3; into `spells/aura`: entities 27, spells 20, combat 2, ai 1, social 1) and 1,657 sideways lines,
the largest spells -> entities 784, entities -> maps 208, spells -> maps 104, spells -> combat 66, entities -> combat
52, entities -> social 49, entities -> spells 47, ai -> entities 43. The class scripts under `spells/classes/` are
most of spells -> entities.

**Which peers may know which.** The gate keeps the cross lines from growing; this table says which are the design.
A pair not listed is debt, and the domain tier splits into per-directory libraries along these rows only once the
unlisted pairs are gone.

| Peer | May include | Why |
|---|---|---|
| entities | spells (aura storage, cooldowns), combat, maps | a unit casts, fights and stands somewhere |
| spells | entities, combat, maps | a spell reads its caster and target, deals damage, finds targets on a map |
| combat | entities, spells | threat and damage read units and auras |
| maps | entities | a map holds objects; it never knows what they do |
| ai | entities, spells, combat, maps, motion | an AI reads everything a creature sees and asks for moves |
| social | entities | a group or a guild is made of players; no domain peer includes social |
| pvp | entities, social, maps, combat | a battleground is a map of groups fighting |
| economy | entities, social | an auction or a trade is between players |

The two largest unlisted pairs, entities -> social (49) and entities -> pvp (27), are the same shape of debt: a group
or a battleground tells the player, never the reverse; the player asks through a fact callback social supplies.

## 2. What each layer may know

The domain tier holds state and rules. It never builds a packet and never writes SQL: a manager returns facts, the
owner sends them, `persistence/` writes them.

Only session builds packets, in `session/packets/<domain>/` with proto's codecs. When a packet has to go out in the
middle of a domain call, the domain calls a typed fact callback at that statement, declared beside the owner (for
example a `std::function<void(Facts const&)>`), and session supplies the implementation. The domain therefore never
names session, `WorldPacket`, an opcode or a wire type; `CheckDomainPackets` (ctest `domain_packets`) refuses all of
them in a domain file, allow list none. The callbacks are installed where a player is created
(`session/packets/PlayerPacketSinks`, `InstallPlayerPacketSinks`) and where the world starts
(`session/ClientNotices`, `InstallClientNotices`); a unit that is not a player has none and tells nothing.

What is declared beside its owner today: 31 `*Fact` structs in `entities/player/PlayerClientFacts.h`, 3 beside
`RuneMgr`, 4 beside `CurrencyMgr`, 5 beside `ReputationMgr`, 2 beside `SocialList`, 3 beside `SpellCooldownMgr` and
1 beside `SpellModMgr`; and 18 `*Notices.h` headers in the domain (`CombatNotices`, `MapNotices`, `GroupNotices`,
`GuildNotices`, `SpellNotices`, `AuraNotices`, `MotionNotices` and the rest), each built by `session/packets/`.

`persistence/` makes every `CharacterDatabase.`, `WorldDatabase.` and `LoginDatabase.` call, and only it reads a
`QueryResult` or a `Field`.

**Today (packets):** 285 `WorldPacket data(` sites: session 276, scripts 6 (`commands/`), app 3 (`app/`),
the domain tier 0.

**Today (database):** 840 database calls, all in `persistence/` (839 in the 64 `.cpp` files of `src/game`, one in a
header). `CheckDatabaseCalls` keeps `src/game`, `src/scripts`, `src/shared` and `src/mangosd` at none outside
persistence and the driver; `CheckRowTypes` keeps the row types there; `CheckSyncDb` lists the blocking calls the
converted files may still make.

**Today (the managers):** the fourteen files `CheckManagerIsolation` lists (`QuestStatusMgr`, `QuestRewardRules`,
`TalentMgr`, `InventoryMgr`, `RuneMgr`, `GlyphMgr`, `PetMgr`, `SocialList`, `CurrencyMgr`, `ReputationMgr`,
`HonorMgr`, `SpellCooldownMgr`, `SpellModMgr` and `PlayerClientFacts.h`) never name `Player`, build no packet, call
no database and store no callback (`stored_callbacks`): each takes its reads as parameters and its rows from its
repository in `persistence/characters/`. `CheckStateOwnership` has ten rows (achievement, cooldown, currency, glyph,
honor, pet, reputation, rune, social, spellmod): the opcodes and tables of each are spelled only in the files its
row allows, which are the session's builders and the repositories, never the manager.

## 3. Shared versus player-only

`entities/player/` holds every state only a player has, in sub-folders by topic (`achievements/`, `combat/`,
`interaction/`, `inventory/`, `persistence/`, `pets/`, `pvp/`, `quests/`, `social/`, `spells/`, `talents/`,
`world/`); the domain directories hold what `Unit` shares. Reputation, currency, honor, runes, talents, glyphs,
quests, inventory, pets and achievements are therefore player managers under `entities/player/`. `SpellCooldownMgr`
and `SpellModMgr` are in `spells/`, held through `Unit` (`Unit::GetSpellMods`), though only players use them today.

| Today | Target |
|---|---|
| the player managers above, `AchievementMgr` in `entities/player/achievements/` | stay |
| `QuestCompletePacket` in `session/packets/quests/` (the builder of the player's quest-complete fact) | stays |
| `SpellCooldownMgr` in `spells/`; `Creature` has its own cooldown model (6 methods, `entities/creature/CreatureSpellCooldown.cpp`) | the creature fold is #600, on 4.3.4 evidence |
| `SocialMgr` (realm-wide, built by the world, holds no player's state) in `social/friends/`; `SocialList`, a player's own list, in `entities/player/social/` | stay |

**Today (`Unit`):** 418 member functions, grouped roughly by defining file and name: combat 97, movement 81, lifecycle
and update 75, stats and power 70, pets, charm and summons 57, spell casting 28, auras 6, visibility 4. Three parts
are classes of their own that a unit owns. `UnitAuras` (135 member functions, reached through `Unit::Auras()`) holds
the aura storage, the immunities, the diminishing returns and the proc walk; `UnitCombat` (110, reached through
`Unit::Combat()`) holds the attack state, the melee and spell hit rolls, the damage and healing formulas, the threat
and the combo points; `UnitCasting` (42, reached through `Unit::Casting()`) holds the current spells, the cooldowns
with the last potion, the dynamic objects and the game objects of its casts. Their code is in `entities/unit/`, and a
caller names the part: `unit_forwarders` keeps `Unit` from growing methods that only pass a call on. The threat
managers and the leaf math are in `combat/`, the movement shell in `entities/motion/` over the kernel. The other parts
are #601.

**Today (player-only code in `Unit`):** its 18 `Unit*.cpp` files hold no C-style cast to `Player` (the two
accessors that find the player behind a unit, `GetCharmerOrOwnerPlayerOrPlayerItself` and its const twin, use the
checked `ToPlayer()` and are the charm and ownership model's debt, #952) and 143 `TYPEID_PLAYER` tests. Of its 91
virtuals, 41 are overridden only by `Player`: questions `Unit` asks of a player with the non-player answer as the
default (`GetWeaponForAttack`, `GetRatingBonusValue`, `IsInWater`, `isGameMaster`, `RewardRage`, `KilledMonster`
and the rest), of which `SetSheath`, `Say`, `Uncharm` and `setFactionForRace` are named debt (#952, #601). What `Unit`
tells a player's own client, asks of its group or its items, it asks through the callbacks the player points it at
(`ClientCallbacks`, `GroupCallbacks`, `ItemCallbacks`); a pet's owner is asked the same way (`GetClientCallbacks`).

## 4. The finish line per layer: the layout gate matches this page

A layer is done when its gate enforces its rule on a clean clone, and finished when it is its own build target
(section 6): from then the linker enforces the include direction and the gate guards only what the linker cannot
see. Every layer is a target today. The counters below are **ratchets against regression, not finish lines**; each
is lowered in the change that cuts it. The layout, reach, method and class-logic gates fail below their ceiling too, so
a count and its ceiling move together; the downcast gates fail above theirs only.

| Ratchet | ctest | Today |
|---|---|---|
| method counts (`method_count.py --all --gate`) | `player_methods`, `unit_methods`, `unit_auras_methods`, `unit_combat_methods`, `unit_casting_methods`, `world_session_methods`, `object_mgr_methods` | Player 893, Unit 418, UnitAuras 135, UnitCombat 110, UnitCasting 42, WorldSession 150, ObjectMgr 233 |
| downcasts in `src/game` and `src/scripts/` without SD3 (`downcast_count.py`) | `player_downcasts`, `creature_downcasts`, `pet_downcasts`, `subtype_downcasts` | 0 C-style casts to Player, Creature or Pet, 0 type-test-then-cast sites |
| | `total_downcasts` | 514: the 512 calls of the checked `ToPlayer()`, `ToCreature()` and `ToPet()` plus the 2 `static_cast`s inside `ToPet`; a cast rewritten as a checked downcast leaves it where it was |
| | `static_downcasts`, `dynamic_downcasts`, `const_casts` | 2, 12 (the waypoint commands' and the harness's), 0 |
| class logic left in engine files (`class_logic.py`) | `class_logic` | legacy sites 66, legacy rows 1146, family mentions 171, icon compares 122, mask literals 134, family switches 29; `arms_<class>` (`case SPELLFAMILY_<CLASS>` arms outside `spells/classes/`): mage, warrior, warlock, priest and shaman 0, paladin 11, deathknight 14, rogue 18, hunter 20, druid 22 |
| seam edges (`layout_gate.py`) | `layout` | 310 listed, 0 against the table |
| legacy reach (`script_surface.py`) | `script_surface` | 16,137 lines over 440 legacy files in `src/tests/script_legacy_reach.txt`, which can only shrink |
| raw random draws (`raw_rand.py`) | `raw_rand` | 0 `rand()` draws in `src/game` and in `src/scripts/` outside SD3; one `srand`, `World.cpp`'s, kept for SD3's 21 draws |

| Layer | Rule | Gate |
|---|---|---|
| every file | lives in a directory named here; includes by path; only the edges section 1 allows | `CheckLayout` (`layout_gate.py --check` prints the count per bucket; `--generate` rewrites the list after a removal); `CheckIncludeCollisions`: no target's include directories serve one header name twice |
| proto, foundation | nothing above | `CheckProtoBoundary`: no database, world, session or Warden name in `src/proto`. Foundation has no gate (0 lines out) |
| motion | proto and foundation only | `CheckMotionBoundary`: the same, plus no entity, data, session or map include, and the kernel outside `movement/` may not log. `CheckMovementWriters`: the movement record is written only through its named operations, each from its own files. `CheckBlockedMasks`, `CheckMotionMasterShim` (legacy `MotionMaster` calls) |
| persistence | the only place a `*Database.` call is spelled and a row is read | `CheckDatabaseCalls`, `CheckRowTypes`, `CheckSyncDb` |
| data | no domain, session or scripts header | `CheckLayout`; `CheckHeaderReach`: a rule per header listing what its include closure may not reach (`Player.h`, `Unit.h`, `Object.h`, `Map.h`, `Group.h`, `Spell.h` reach neither `WorldPacket.h` nor `Opcodes.h`; the combat leaf headers reach no entity; the managers, the facts and `ResetSchedule.h` reach no `Player.h`, `WorldSession.h` or `ObjectMgr.h`; `Unit.h` reaches only `Mobility.h` of the kernel) |
| domain | no packet, opcode or wire word; the peers under the ratchet; the two seams; managers never name `Player` | `CheckLayout`, `CheckDomainPackets`, `CheckManagerIsolation`, `stored_callbacks`, `CheckHeaderReach`, `CheckSessionSeam` (four files make no session call: `SpellAuraPeriodic.cpp`, `SpellReports.cpp`, `UnitAuras.cpp`, `UnitVisibility.cpp`), `CheckSpatialBoundary` (the eleven entity hierarchy headers declare no position or distance member; that math lives outside them), `CheckStateOwnership`, `player_sinks` (every player creation installs the session's callbacks; the player's five callback pointers are set last and cleared last) |
| session | builds the packets; never includes scripts or app | `CheckLayout`; `CheckStateOwnership` (who may spell an opcode); `CheckOpcodeDenylist` (the 36 opcode names of `src/tests/opcode_denylist.txt`, whose values disagree with every 4.3.4 source, are built and dispatched by nothing) |
| scripts | new content reaches only the surface; legacy reaches the core only through the listed reach, which can only shrink | `CheckScriptSurface`: what the surface headers include, that a content object refers to no symbol of `world`, the harness libraries, `session`, `domain`, `data`, `persistence`, `shared`, `shared_db`, `proto`, `motion`, `terrain` or `mangos_crypto`, that nothing outside `legacy/` includes a legacy header, and the reach list; it refuses to pass when it finds no surface |
| the tick | no synchronous database acquisition under it (section 5) | `TickGuard` asserts in strict mode; `CheckAfterMapPhaseDrain` and `CheckTeamBuffDrain` pin the two drains; the Linux CI job builds with `MANGOS_STRICT_TICK=ON` and proves the four strict abort cases stand |
| the build | the CI workflows keep their proofs | `CheckBuildPolicy`: a Linux matrix entry builds without the precompiled header, CI runs the tests, each compiler cache holds at least one build (4 GB) and drops what the build did not use, the Docker cache exports only the toolchain layers at full depth, and the images are smoke-tested |

The rest of `src/tests/Check*.cmake` guards single facts (`CheckCryptoIsOurs`, `CheckAsmTwin`, `CheckClientMapId`,
`CheckHeadlessConsole`, `CheckVersionSources`, `CheckDormantWardenBoundary`, `CheckAbortCase`). Every gate includes
`GateGuards.cmake`: a gate that reads nothing fails, so a gate pointed at the wrong tree is never green. All 26 text
gates pass on this commit; the 6 abort cases and `script_surface` need built objects.

## 5. The threads, and who owns what

The layers say who may *include* what; this section says who may *touch* what at run time.

**One world thread owns the game.** `World::Update` (`app/World.cpp`) runs the tick under `TickGuard::Scope`, in
this order: the timed managers (mail, auctions, the auction bot, LFG); `SessionRegistry::Update`, which drains each
session's queue on this thread through a `WorldSessionFilter` until the first packet only a map's update may take;
`MapManager::Update`; the posts the map phase left for the world thread (`ApplyAfterMapPhasePosts`) and the aura
holders it left (`ApplyOffMapAuraUpdates`, a holder whose caster is a player on a map the updating thread did not
own, updated with the same time); the harness, battlegrounds and outdoor PvP; `UpdateResultQueue`, where every async
query's continuation runs (`persistence/DatabaseLifecycle`); the game events, the persistent map states and the
console's queued commands (`ProcessCliCommands`). Nothing else touches game state.

**Map workers own one world map at a time.** `MapManager::Update` opens the map phase (`MapPhase::Begin`), hands
each map to the `MapUpdater` pool (`MapUpdateThreads`, default 2; each worker a registered database client thread
through `DbThreadGuard`), waits at the barrier and closes the phase. `Map::Update` takes a `MapPhase::Scope`, so the
thread running it owns that map; a transport deck's update is nested inside the map it sails and owns both. A unit on
a deck is also owned by the update of the map its vessel sails (`MapPhase::OwnsUnitOn`): one world, one thread. Under
the harness's stepped clock (`WorldClock::IsStepped`), or with the pool off, the world thread updates the maps in
turn, which is what makes a harness run deterministic. A vessel crosses to another map only after the barrier, on
the world thread. In-world players' packets marked `PROCESS_THREADSAFE` or `PROCESS_INPLACE` (75 of the 447 bound
rows of `session/OpcodeTable.cpp`) are drained by the map's update (`Map::Update` calls each player's
`HandleMapInput`, a `MapSessionFilter`).

**Network threads own sockets, never game state.** The engine in `src/shared/net/` (`reactor/` for epoll and kqueue,
`iocp/`, `uring/`) sizes its pool by `hardware_concurrency()`, one `ClientConnection` per socket, and a decoded packet
crosses to the game through exactly one door, the session's `SessionMailbox`, drained by `SessionRegistry::Update`
and by the player's map. Sends go back through `proto::SessionLinks`. During account lookup and attach
(`session/WorldGateway.cpp`) the network thread runs the login queries synchronously and reads the configuration
(`sGameConfig.getConfig`, `SessionRegistry::PlayerSecurityLimit`); the new session is queued through
`SessionRegistry::Add` and listed on the world thread. The registry deletes a session only on the world thread, in
`Update`, in `List` when a reconnect replaces it, or at shutdown, never during a handler call. A handler borrows the
session by reference for one call and keeps nothing; work that finishes later captures ids and values only and finds
the session again by account and session id (`WorldSession::FindRequesterSession`, `FindRequesterPlayer`).

**Three database delay threads** (login, characters, world) run the async queries; their results wait until the
world thread calls `UpdateResultQueue`. **Three service threads** never touch the game: the console reader
(`mangosd/CliService`), the log's console writer (`shared/Log`) and the anti-freeze watchdog
(`mangosd/AntiFreezeService`), which aborts the process when the tick counter stops moving.

**Four locks between map threads are leaves:** the outdoor PvP zone player set (`ZonePlayerSet`), each map's team
buff queue (`TeamBuffQueue`), the capture point slider store (`CapturePointSliderStore`) and the world's after-phase
queue (`AfterMapPhaseQueue`). Each is taken under nothing on a map thread and calls nothing but its own container
while held, so no lock order through it can cycle. A team buff for a player on a map the calling thread does not own
is posted to that map's queue and applied by its own update, the first statement after its scope (`Map::ApplyTeamBuffs`,
pinned by `CheckTeamBuffDrain`); a message or a graveyard link raised during the phase is posted to the world's queue
and applied after the barrier (`World::ApplyAfterMapPhasePosts`, pinned by `CheckAfterMapPhaseDrain`).

**Ownership is asserted at two seams** (`MANGOS_DEBUG`), both by the one-world rule (`Unit::IsOwnedByThisThread`):
the movement kernel (`Unit::AssertMotionOwner`) and the spell seam (`Unit::AssertSpellSeamOwner`), run when a unit's
per-spell handler context is built: the six registry contexts of the `Unit` sites (`UnitAuraProcHandlerHandlers.h`,
`UnitSpellBonusHandlers.h`) and the script hook contexts of `spells/hooks/`. In a `MANGOS_DEBUG` build the same
check also stands at the entry points that change a unit: `Spell::SpellStart`, `cast` and `finish` (the caster),
`Aura::ApplyModifier` and `SpellAuraHolder`'s add, remove and `Update` (the target). The `SpellMgr` sites only read
spell data and are not checked. The game draws from the seeded `RNG` only:
`CheckRawRand` holds `src/game` and the scripts other than SD3 at 0 C library draws; SD3's 21 `rand()` draws (10 files) still use it, seeded by
`World.cpp`'s one `srand`, which on Windows seeds the main thread only.

## 6. Build targets

One static library per layer, linked in the direction of section 1's table, so an include against the rule does not
compile-and-pass, it fails to link. `CheckLayout` guards what the linker cannot see: the edges below `proto` (the
domain's exclusion of proto, kept by `CheckDomainPackets`) and the peers inside the domain tier.

| Layer | Target | Links |
|---|---|---|
| foundation | `shared` (with `Time/` and `net/`), `mangos_crypto`, `terrain`, `geometry` (interface) | `Threads`, `utf8`, `mangos_crypto`; `terrain` links `geometry` |
| persistence | `shared_db` (the driver), `persistence` (the repositories) | `shared` and MySQL; `shared_db` |
| proto | `proto` | `shared`, `mangos_crypto` |
| motion | `motion` (with `movement/`) | `proto` |
| data | `data` (`data/` whole, `spells/data/`), no precompiled header | `persistence` |
| domain | `domain` (the domain directories whole; `pchdomain.h`) | `data`, `persistence`, `terrain`, `geometry`, `shared_db`, `motion`, Detour, zlib; `proto` comes through `motion` |
| session | `session` (`pchsession.h`) | `domain`, `proto` |
| scripts | `scripts` (`src/scripts/dispatch/`, `surface/`, `src/scripts/commands/`, `src/scripts/dbscripts/`; `pchscripts.h`); `scripts_legacy` (SD3, optional) | `session`; `scripts_legacy` links `scripts` |
| app | `world` (`app/`, `AuctionHouseBot/`, the harness core; `pchworld.h`) and one `harness_<folder>` per folder of `Harness/scenarios/` (eight today: engine, mage, paladin, priest, shaman, shared, warlock, warrior) | `scripts`, `session`, `domain`, `data`, `persistence`, `terrain`, `geometry`, `shared_db`, `proto`, `motion`, Detour, zlib; each `harness_<folder>` links `world` and `world` links it (both private, `LINK_INTERFACE_MULTIPLICITY 3` for GNU ld), because one archive of every scenario passed MSVC's 4 GB limit |
| app | `mangosd` | `world`, `proto`, `scripts`, and `scripts_legacy` when SD3 is built; it installs the dispatcher's hooks |
| tests | `mangos_tests` | `world`, `scripts`, `motion`, `proto`, `shared_db` |

`world` does not link `scripts_legacy` (a `src/tests/CMakeLists.txt` guard): the core calls the scripts through
`data/hooks/ScriptHooks.h`, and `mangosd` hands each hook to SD3. Every target holds its directories whole through
`file(GLOB)`; no target lists a source by name. Two lists are generated at configure time by `write_source_file_list`
in `src/game/CMakeLists.txt`: `HarnessScenarioFiles.inc` (every `Scenarios<Topic>.cpp` under `Harness/`, whose
`Register<Topic>Scenarios` `Harness.cpp` calls) and one `<Class>ScriptFiles.inc` per class folder (section 9), so a
new scenario or mechanic file edits no list. Configure stops on a class test or scenario file left at the old flat
place (`src/tests/`, `Harness/`).

Lines of `.h`/`.cpp` by layer (`layers.py src files`): scripts 261k (SD3 most of it), app 226k (the harness scenarios
most of it), tests 180k, spells 111k, entities 107k, data 58k, session 53k, foundation 27k, persistence 27k, social
22k, maps 21k, pvp 19k, motion 11k, combat 9k, proto 8k, ai 8k, realmd 5k, economy 3k. `src/game` is 656,844 lines.

**Includes name the path from the library root.** A target's own include directories are library roots, never folders inside one
(`src/game`, `src/shared`, `src/proto`, `src/motion`, `src/scripts` and so on), so an include reads
`"entities/player/Player.h"` and shows the layer it reaches into; a header in the includer's own directory may be named
bare. `src/tests/tools/include_paths.py --check` (ctest `include_paths`) holds the rule, and `--apply` rewrites a line
that breaks it.

**The rule for splitting.** A layer becomes its own target in the PR that brings its upward edges to zero, never
before: a library with an upward include does not link, so the split *is* that layer's finish line. The domain tier
is one library because its peers have cycles (entities <-> spells, entities <-> maps); it splits per directory only
if a cycle is cut on purpose, along section 1's peer table.

## 7. Not decided

| Question | State |
|---|---|
| `AuctionHouseBot/` (2 source files, a non-blizzlike feature) | **Kept:** optional, off by default, app. A harness family that needs a quiet auction house disables it in the configuration |
| The script surface: what scripts call on the core | **Decided.** Scripts are a layer of their own under `src/scripts/`: the surface (views over handles and strong ids, implemented on the core), the dispatcher (the one implementation of `data/hooks/ScriptHooks.h`), and SD3 as legacy. A new script includes only the surface and its object file refers to no symbol another project library defines; `CheckScriptSurface` checks both. Legacy reaches the core through the listed reach, which can only shrink and is deleted with the last legacy file. The surface sits in the scripts layer because it builds gossip menus and vendor lists, which are the session's. Each family lands whole, with tests, when the first new script needs it |
| Where new scripts live | **Open.** No content directory exists under `src/scripts/`; it is made, with its target, by the first new-content PR |
| Per-directory domain libraries | **Open** until the unlisted peer pairs of section 1 are at zero |
| `Creature`'s cooldown model folding into `SpellCooldownMgr` | **Open** (#600): a behaviour change, on 4.3.4 evidence |
| The parts still in `Unit` itself (movement, stats, pets and charm); the charm and ownership model; the ownership check at the other spell sites; the `ObjectMgr` facade | **Open**, listed in #601 and #952 |

## 8. Divergences

No row is open against the layer table: the domain tier includes no proto, builds no packet and calls no database;
`World.h`, `ScriptMgr.h` and `Chat.h` are included by nothing below their layers; `data/` reaches no domain; every
layer is its own target; the dissolved directories (`Object/`, `WorldHandlers/`, `Server/`, `References/`,
`MotionGenerators/`, `Tools/`) are gone, each file in the directory of its layer; every opcode handler outside the
login's `CharacterHandler.cpp` is a static of a handler class in `session/handlers/<domain>/`, bound through
`OpcodeThunk<&Class::HandleX>`, owning nothing. What was left is debt with a number: #600 (creature cooldowns),
#601 (`Unit` in parts), #952 (the rest of the architecture list, section 7) and the ratchets of section 4.

## 9. Rules for code from here on

The layers are finished. These rules keep them that way while the content and the class campaigns change the code;
each is applied to the code a PR touches, never as a sweep of its own.

- **No new globals.** The 78 `s<Name>` singletons stay as they are. A new manager or store belongs to the object
  that uses it, or is handed to it.
- **`ObjectMgr` is the data entry point, and it does not grow.** Its method count only goes down
  (`object_mgr_methods`). A new world table gets its own store in `data/stores/`.
- **`Player` and `Unit` grow only through their managers.** New player or unit features go into a class the object
  owns, as talents, inventory, currencies, reputation, honor, pets, runes, glyphs, quest status, cooldowns and spell
  modifiers already do, never into new members on `Player` or `Unit`. Their method ratchets only go down, and a class
  campaign moves what it touches.
- **Ownership.** New and changed code holds what it owns by value or in a `std::unique_ptr`, and refers to another
  world object by its guid, looked up when it is used, never by a pointer kept across updates.
- **Class spell code is grouped by class, one directory each, and placed by the client's data.** A class's scripts
  live under `spells/classes/<class>/`, lower-case in the spelling of `SPELLFAMILY_` (`mage/`, `paladin/`, `priest/`,
  `shaman/`, `warlock/`, `warrior/`, `deathknight/` today): one class-wide file and header (`Paladin.cpp`,
  `Paladin.h`, declaring `uint32 RegisterPaladinScripts(SpellHandlerRegistry&)` and the class's helpers in
  `namespace Paladin`), and one file per mechanic (a talent, or a baseline spell, with the auras, buffs and procs that
  exist only for it) in the spec folder the client's data names: a talent's talent tree, a baseline spell's skill line
  (`holy/`, `protection/`, `retribution/`); a class's pets in `<class>/pets/`, the shaman's totems in `totems/`.
  `src/game/CMakeLists.txt` writes `<Class>ScriptFiles.inc` from every `.cpp` under the class folder but the
  class-wide file, and `<Class>.cpp` declares and calls each `<Class>::Register<Mechanic>` from it, so a new mechanic
  file needs no line anywhere else (a mechanic's file name is unique within its class). `RegisterClassScripts`
  (`spells/handlers/SpellHandlerRegistry.cpp`) calls each class's registration after the generic handlers, when
  `SpellHandlerRegistry::Game()` is built at boot. A script is a free function in an anonymous namespace, registered
  by spell id on one of the 25 hooks of `spells/hooks/` (`design/spell-script-hooks.md`); it includes neither
  `entities/player/` nor `spells/auras/`, asks the holder through `AuraHandle` and the player through `Unit`'s
  virtuals, and keeps per-aura state in the holder's script word. A behaviour is placed by one rule, in this order: client data, an engine
  mechanic, a shared engine helper beside its mechanic (`combat/`, `spells/`), a class script; code is never copied
  between classes.
- **A mechanic more than one class has lives once, in `spells/classes/shared/`** (`Vengeance`, `LustLockout`,
  `ResistanceBuffs` today), registered by `RegisterSharedScripts` (`shared/Shared.cpp`) like a class, tested in
  `src/tests/game/spells/classes/shared/` and proven in `Harness/scenarios/shared/`.
- **Each class campaign** starts by moving its class's registry rows there, then its arms of the engine's family
  switches; a legacy site of `spells/handlers/SpellHandlerRegistry.h` is deleted with its last row and its default,
  and `class_logic` ratchets the legacy sites, rows, switches and class literals in engine files down. A class is
  finished when its `arms_<class>` counter reads 0 and stays gated there: mage, warrior, warlock, priest and shaman
  today. `spells/handlers/` keeps the hook-type files for spells that belong to no class: items, creatures and
  quests, whose rows move in the content campaigns.
- **A unit test stands at the path of what it tests.** A test of `src/<dir>/<Name>.h` is
  `src/tests/<dir>/<Name>Test.cpp`, held by `CheckLayout`; the few tests with no single subject are listed with their
  reasons in `src/tests/test_layout_allow.txt`, and the shared helpers are in `src/tests/support/`.
- **A class's tests and scenarios mirror its scripts.**
  `src/tests/game/spells/classes/<class>/<spec>/<Class><Mechanic>Test.cpp` tests
  `spells/classes/<class>/<spec>/<Mechanic>.cpp`, and
  `src/game/Harness/scenarios/<class>/<spec>/Scenarios<Class><Mechanic>.cpp` holds its scenarios: one file each per
  mechanic, the class prefix kept so test and topic names stay unique across classes. A class spell with no mechanic
  file is placed by the same client data and named after the spell; tests and scenarios of the class-wide file or of
  the engine's handling of the class sit in the class folder. Helpers shared by a class's files live once, in
  `<Class>TestHelpers.h` and `<Class>ScenarioHelpers.h` in the class folder; the fixtures every class uses
  (`Harness/StagedCasterScenario.h` and the like) stay in `Harness/`. CMake finds the files by name (`*Test.cpp`,
  `Scenarios*.cpp`), each scenario folder builds as `harness_<folder>`, and configure stops on a class test or
  scenario file left at the old flat place.
- **The client's files are the source of truth for the data the client reads.** A value the 4.3.4 client takes from
  its own DBC or DB2 files comes from those files on the server too. The world database holds only what the client
  does not have: server-only fields, records the client lacks, and, for the item DB2 tables the client can be told
  about, the overrides `hotfix_data` lists (`data/stores/HotfixStore`).
- **The domain peers may include each other.** The layout gate counts those includes by layer pair and does not
  gate them (section 4); the layer rules and the two seams stay gated. Coupling between peers is reduced where code
  is changed.
- **The rest of the architecture list (#952) waits for the code it concerns:** each item is fixed by the content PR
  that changes that code.

## 10. Build cost

**Reach** of a header is the number of translation units (TUs, one compiled `.cpp` of one target) that rebuild when the
header changes: every TU whose include closure holds it, and, with the precompiled header on (the gcc, aarch64 and MSVC
jobs), every TU of a target whose precompiled header closure holds it. The clang job builds without precompiled
headers and sees fewer. The model holds 2,785 TUs, the union of the platforms (a Linux build compiles 2,781 of them;
the rest are the Windows and `io_uring` sources), and about 1,200 headers exist. A header edit rebuilds its whole reach, and
the compiler cache cannot help: every one of those TUs sees changed input.

| Header | Reach | Header | Reach |
|---|---|---|---|
| `shared/Platform/Define.h` | 2,713 | `entities/unit/Unit.h` | 1,994 |
| `shared/Utilities/Errors.h` | 2,497 | `entities/creature/Creature.h` | 1,548 |
| `shared/Utilities/ByteBuffer.h` | 2,327 | `data/dbc/DBCStores.h` | 1,542 |
| `data/dbc/SharedDefines.h` | 2,314 | `entities/player/Player.h` | 1,426 |
| `entities/object/Object.h` | 2,030 | `maps/Map.h` | 1,123 |
| `entities/unit/UnitAuras.h` | 1,308 | `spells/auras/SpellAuras.h` | 844 |
| `entities/unit/UnitCombat.h` | 754 | `spells/data/SpellMgr.h` | 664 |
| `entities/unit/UnitCasting.h` | 636 | | |

116 headers reach more than 600 TUs; `src/tests/build_cost.txt` lists them all, with the closure size of each of the
five precompiled headers (11, 12, 11, 29 and 113 files: domain, scripts, world, session, legacy scripts), the
include count of the three umbrella headers (`SpellScenario.h` 23, `StagedCasterScenario.h` 4, `precompiled.h` 23) and
the TU count the file was written at.

**What a miss costs.** A cold compile of one TU takes 1.1 s (legacy scripts, persistence) to 3.0 s (scripts) of CPU, 1.4 s
in `domain` and 1.8 s in `mangos_tests`, so a header of reach 2,000 costs about 2,800 CPU seconds, most of the 3,900 a
cold full build spends compiling (about 7 minutes of wall time). A warm build of a change inside one `.cpp` takes 0.1 to
0.2 minutes. Over 90 days of merges, a merge rebuilt a median of 1,092 TUs and a mean of 884, and 53% of merges rebuilt
more than 600.

**The rule.** A hot header's reach only goes down, and a comment edit to a hot header is a content change: it rebuilds
the whole reach like any other edit, so design text goes to this directory and not to the header. The gate
(`build_cost`, `reach_gate.py --check`) enforces it with limits that allow for the tree growing:

- a reach passes between `row - slack` and `row + slack + growth`, where `slack = max(12, 2% of the row)` and `growth`
  is the number of TUs in the tree now minus the `tus` row. A new `.cpp` can raise a header's reach by at most one, so
  new files alone, however many, never fail the gate; an include added to a header that existing files reach does.
  Without the slack one new `.cpp` that includes `Unit.h` would move about 200 rows by one and every PR would rewrite
  the file;
- what the limits let through is a leak no larger than the slack plus the growth since the file was last written, and
  rewriting the file takes that allowance back. A failure prints the three parts and how to find the include
  (`--direct` on the header, `--measure` on its includers);
- a header over 600 with no row fails above `600 + slack + growth`, and a row whose header is gone, or at or under
  `600 - slack`, must be removed. The closure sizes of the precompiled headers and the include counts of the umbrellas
  are exact, and `tus` is never a failure.

`reach_gate.py --generate` lowers rows and writes the new `tus`; it never raises a row on its own: a new row is the
measured value, but no more than the old row plus the growth (a header with no row counts as 600), and every row that
stays below the measure is printed. `--generate --raise` writes the measured values and prints each raise, which is
how a header joins the table or a deliberate rise is recorded. The diff of the file in a PR is the proof of a cut.

**Measuring.** The numbers come from the source tree and a table of the targets in the script (their include
directories in CMake's order, their precompiled headers, the tests taken from the tree), never from a build directory,
so they are the same on every platform:

- `python src/tests/tools/reach_gate.py --measure Unit.h Player.h`: the exact reach of the named headers (a bare name
  works when it is unique); without names, every row of the file.
- `python src/tests/tools/reach_gate.py --direct SpellScenario.h`: the files that include a header directly.
- `python src/tests/tools/reach_gate.py --check --build <build dir>`: also compares the table with that build's
  `compile_commands.json`: the compiled files, the include directories in order and which targets use a precompiled
  header. A target in the build that the table does not know, or a source under `src/` that no target of the table
  compiles, is a failure; a build without precompiled headers skips only that comparison.

An `#include` that resolves to nothing and is not a standard, system, third-party or generated header is an error, a
`.cpp` in a folder no target of the table covers is an error, and so is a source in the script's tables that is not in
the tree, so a typo or a new folder cannot hide a reach. A new test needs no edit: every `.cpp` under `src/tests` is
a test source.

## Appendix: how each number was measured

From the repository root, with Python 3 and a POSIX shell. `layers.py` is the script below; its `RULES` table is
section 1's directory table as code. Today's values are in parentheses.

- Edges (section 1): `python layers.py src against` (0); `python layers.py src edges | grep -E 'proto'` (session ->
  proto 234, motion -> proto 23, app -> proto 238, scripts -> proto 10, proto -> proto 82 and proto -> foundation 54,
  nothing else from proto);
  `grep -hE '#\s*include\s*"(wire/[A-Za-z]+\.h|WorldPacket\.h|Opcodes\.h)"' src/motion/*.h src/motion/*.cpp | wc -l`
  (8) and the same over `src/motion/movement/*` (15).
- The seams and the sideways lines: `python src/tests/tools/layout_gate.py --check --root .` (310 seam edges listed,
  1,657 sideways, 0 against), which prints both per layer pair. `python layers.py src sideways` (1,879) counts every
  include between two different peers: the 1,657 plus the 222 seam lines that cross peers; it leaves out the 88 seam
  lines from a peer into its own seam (entities -> `entities/player` 68, spells -> `spells/aura` 20).
- Packets and the database (section 2): `python layers.py src packets` (285: session 276, scripts 6, app 3) and
  `python layers.py src db` (840, all persistence). For game `.cpp` only:
  `grep -rhoE '\b(Character|World|Login)Database\.' --include=*.cpp src/game | wc -l` (839), with `-l` for the
  files (64). The facts: `grep -cE '^\s*struct\s+\w+Fact\b' <header>` per header named in section 2; the notices:
  `git ls-files 'src/game/**/*Notices.h' | wc -l` (19, one of them the session's
  `ClientNotices.h`). The stores: `grep -hoE '^\s*(class|struct)\s+\w+Store\b' src/game/data/stores/*.h | sort -u | wc -l` (43).
- Method counts (section 4): `python src/tests/tools/method_count.py --class <C> --header <C.h> --all` for Player
  (`entities/player/Player.h`, 893), Unit (`entities/unit/Unit.h`, 418), UnitAuras (`entities/unit/UnitAuras.h`, 135),
  UnitCombat (`entities/unit/UnitCombat.h`, 110), UnitCasting (`entities/unit/UnitCasting.h`, 42),
  WorldSession (`session/WorldSession.h`, 150) and ObjectMgr (`data/world/ObjectMgr.h`, 233). Downcasts: `python
  src/tests/tools/downcast_count.py src/game src/scripts/{commands,dbscripts,dispatch,surface}` (every counter of the table). Class logic: `python
  src/tests/tools/class_logic.py --root . --measure` (the sixteen counters). The gate values are the `--gate`
  arguments of `src/tests/CMakeLists.txt`, and equal the measured ones.
- Unit's families (section 3):
  `python src/tests/tools/method_count.py --class Unit --header src/game/entities/unit/Unit.h --all --list | python layers.py src unit`.
  The player-only code, with
  `F=$(git ls-files 'src/game/**/Unit*.cpp')` (18 files): `grep -ohE '\(\s*Player\s*\*\s*\)\s*this|static_cast<\s*Player\s*\*\s*>\s*\(\s*this' $F | wc -l` (0)
  and `grep -ohE 'GetTypeId\(\)\s*[!=]=\s*TYPEID_PLAYER' $F | wc -l` (143). The player-only virtuals are the
  `virtual` lines of the `--all --list` output whose name `Player.h` declares again and none of `Creature.h`,
  `Pet.h`, `Totem.h`, `TemporarySummon.h` or `Vehicle.h` does, where only a unit's declaration counts:
  `Vehicle.h`'s `GetTransport` is `TransportInfo`'s (41 of 91). Creature cooldowns:
  `grep -cE '^\w.*Creature::\w+\(' src/game/entities/creature/CreatureSpellCooldown.cpp` (6).
- The threads (section 5): the tick's order is `World::Update` (`app/World.cpp`) read top to bottom; the map split is
  `MapManager::Update` (`maps/MapManager.cpp`); the thread starts are
  `grep -rnE "std::thread|StartConsoleThread|HaltDelayThread" src/mangosd src/game src/shared` (the map pool in
  `maps/MapUpdater.cpp`, the delay threads in `persistence/DatabaseLifecycle.cpp` and `shared/Database/`, the console
  reader and the watchdog in `mangosd/`, the console writer in `shared/Log/`, the pools in `shared/net/`); the
  map-phase rows are
  `grep -E '^\s*OPCODE\(' src/game/session/OpcodeTable.cpp | grep -vE 'Handle_(ServerSide|NULL|EarlyProccess|Deprecated)\b' | grep -cE 'PROCESS_(THREADSAFE|INPLACE)'`
  (75; without the last filter, 447 bound rows). Raw generators: `python src/tests/tools/raw_rand.py --root . --list`
  (0 draws, one `srand`, `World.cpp:278`) and `grep -rnE '\brand\s*\(' src/scripts/legacy | grep -vE 'urand|irand|frand'`
  (20 lines, 21 draws, 10 files). The strict-mode proof is the "Check strict tick mode is armed" step of
  `.github/workflows/core_linux_build.yml`.
- The build targets (section 6): `grep -rnE "^\s*add_(library|executable)" --include=CMakeLists.txt src` and each
  target's `target_link_libraries`; the generated lists are `write_source_file_list` in `src/game/CMakeLists.txt`;
  the harness libraries are the folders of `src/game/Harness/scenarios/` with a `.cpp` under them. Lines per layer:
  `python layers.py src files`, summing `wc -l` per file by layer; `src/game`:
  `git ls-files 'src/game/*.cpp' 'src/game/*.h' | xargs cat | wc -l` (656,844).
- The singletons (section 9):
  `grep -rhoE '#define\s+s[A-Z]\w+' --include=*.h src/game src/shared src/scripts src/proto src/motion | sort -u | wc -l` (78).
  The class layout: `git ls-files src/game/spells/classes src/tests/game/spells/classes src/game/Harness/scenarios`, read by folder;
  the hooks: `grep -hE '^struct \w+Hook\b' src/game/spells/hooks/*Hook.h | wc -l` (25).
- The gates: every `src/tests/Check*.cmake` runs as `cmake -DSOURCE_ROOT=<root> [-D<GATE>_PYTHON=<python>] -P <gate>`
  (the `-D` names are in `src/tests/CMakeLists.txt`); the Python gates as their ctest lines say.

<details><summary>layers.py</summary>

```python
#!/usr/bin/env python3
# layers.py <src> files|edges|against|sideways|packets|db|unit  -- design/architecture.md's measurements.
# Every file under src/ gets its target layer (first matching rule wins); an #include resolves relative
# to the includer first, then by path suffix over the tree (system and dep headers are skipped).
import os, re, sys, collections
RULES = [
 (r'^(tools|genrev)/|^game/pch', None), (r'^tests/', 'tests'), (r'^realmd/', 'realmd'), (r'^mangosd/', 'app'),
 (r'^shared/Database/|^game/persistence/', 'persistence'),
 (r'^shared/', 'foundation'), (r'^proto/', 'proto'), (r'^motion/', 'motion'),
 (r'^scripts/', 'scripts'),
 (r'^game/(Harness|AuctionHouseBot|app)/', 'app'),
 (r'^game/session/', 'session'),
 (r'^game/data/|^game/spells/data/', 'data'),
 (r'^game/spells/', 'spells'),
 (r'^game/combat/', 'combat'),
 (r'^game/maps/', 'maps'),
 (r'^game/ai/', 'ai'),
 (r'^game/social/', 'social'),
 (r'^game/pvp/', 'pvp'),
 (r'^game/economy/', 'economy'),
 (r'^game/entities/', 'entities')]
DOMAIN = {'entities', 'spells', 'combat', 'maps', 'ai', 'social', 'pvp', 'economy'}
ORDER = ['app', 'scripts', 'session', 'domain', 'data', 'motion', 'proto', 'persistence', 'foundation']
MAY = {l: set(ORDER[i + 1:]) for i, l in enumerate(ORDER)}          # a layer may include every layer below it,
MAY['domain'] -= {'proto'}; MAY['data'] -= {'motion', 'proto'}         # except: no packets below session,
MAY['motion'] -= {'persistence'}; MAY['proto'] -= {'persistence'}      # and the two wire libraries stay pure
def layer(p): return next((l for rx, l in RULES if re.search(rx, p)), 'UNMAPPED')
def tier(l): return 'domain' if l in DOMAIN else l
def files(root):
    return sorted(os.path.relpath(os.path.join(d, f), root).replace(os.sep, '/') for d, _, fs in os.walk(root)
                  for f in fs if f.endswith(('.h', '.hpp', '.cpp', '.inl', '.inc')))
def lines(root, f): return open(os.path.join(root, f), encoding='utf-8', errors='replace')
def includes(root):
    idx = collections.defaultdict(list)
    for f in files(root): idx[os.path.basename(f).lower()].append(f)
    for f in (f for f in files(root) if layer(f)):
        for ln in lines(root, f):
            m = re.match(r'\s*#\s*include\s*["<]([^">]+)[">]', ln)
            if not m: continue
            n = m.group(1).replace(chr(92), '/')
            c = [x for x in idx[os.path.basename(n).lower()] if x.lower().endswith(n.lower().lstrip('./'))]
            rel = os.path.normpath(os.path.join(os.path.dirname(f), n)).replace(os.sep, '/')
            same = [x for x in c if x.split('/')[0] == f.split('/')[0]]
            if c: yield f, (rel if rel in c else (same or c)[0])
def main():
    root, mode = sys.argv[1], sys.argv[2]
    if mode == 'files':
        for f in files(root):
            if layer(f): print(layer(f), f)
    elif mode in ('edges', 'against', 'sideways'):
        n, ex, eg = collections.Counter(), collections.defaultdict(collections.Counter), collections.defaultdict(list)
        for f, t in includes(root):
            a, b = layer(f), layer(t)
            if not b or b == 'tests' or a in ('tests', 'realmd'): continue
            ta, tb = tier(a), tier(b)
            if mode == 'edges': key, bad = (a, b), not (ta == tb or tb in MAY[ta])
            elif mode == 'against': key, bad = (ta, tb), not (ta == tb or tb in MAY[ta])
            else: key, bad = (a, b), ta == tb == 'domain' and a != b
            if mode == 'edges' or bad:
                n[key] += 1; ex[key][os.path.basename(t) if mode != 'edges' else f] += 1
                if f not in eg[key]: eg[key].append(f)
        for k, v in sorted(n.items(), key=lambda x: -x[1]):
            print(f'{k[0]:11} -> {k[1]:11} {v:5}', ', '.join(f'{h} {c}' for h, c in ex[k].most_common(3 if mode == 'edges' else 5)),
                  '' if mode == 'edges' else '| e.g. ' + ', '.join(eg[k][:3]))
        print('TOTAL', sum(n.values()))
    elif mode in ('packets', 'db'):
        rx = re.compile(r'WorldPacket\s+data\s*\(' if mode == 'packets' else r'\b(Character|World|Login)Database\.')
        n = collections.Counter()
        for f in files(root):
            if not layer(f) or f.startswith(('tests/', 'realmd/')): continue
            k = sum(len(rx.findall(ln)) for ln in lines(root, f) if not ln.lstrip().startswith(('//', '*', '/*')))
            if k: n[(layer(f), 'scripts/legacy' if f.startswith('scripts/legacy') else f.rsplit('/', 1)[0])] += k
        for (l, d), v in sorted(n.items(), key=lambda x: -x[1]): print(v, l, d)
        by = collections.Counter()
        for (l, _), v in n.items(): by[l] += v
        print('TOTAL', sum(by.values()), dict(by.most_common()))
    elif mode == 'unit':   # stdin: method_count.py --class Unit --header <Unit.h> --all --list
        defs = collections.defaultdict(set)
        for f in files(root):
            if f.startswith('game/') and f.endswith('.cpp'):
                for m in re.finditer(r'\bUnit::(~?\w+)\s*\(', ''.join(lines(root, f))): defs[m.group(1)].add(f.rsplit('/', 1)[-1])
        byfile = {'UnitSpeed': 'movement', 'UnitPower': 'stats and power',
                  'UnitStatModifier': 'stats and power', 'StatSystem': 'stats and power', 'UnitVisibility': 'visibility',
                  **{x: 'combat' for x in ('UnitHostility', 'UnitDiminishing')}}
        pat = [('auras', r'Aura|Holder|Dispel|Immun|Proc|Charges'), ('spell casting', r'Spell|Cast|Channel|Interrupt|Cooldown|School'),
               ('combat', r'Attack|Combat|Victim|Damage|Melee|Threat|Hostil|Hit|Crit|Dodge|Parry|Block|Resist|Absorb|Evade|Kill|Deal|Weapon|Armor|Heal|Taunt|Death|Dead|Alive|Friendly|Faction|Reaction|Enemy|PvP|Combo|Duel|Target'),
               ('movement', r'Move|Speed|Fall|Jump|Root|Fly|Swim|Walk|Mount|Motion|Position|Orient|Knock|Teleport|Stop|Fear|Confus|Flee|Transport|Vehicle|Stun|Possess|Control|Spline|Levitat|Hover|Water|Taxi|Follow|Chase|Latch|Distance|Stand|Sheath|Mobility'),
               ('stats and power', r'Stat|Power|Health|Mana|Energy|Rage|Level|Regen|Resistance|Modifier|Create|Display|Scale|Bounding|Class|Race|Gender'),
               ('pets, charm, summons', r'Pet|Owner|Charm|Minion|Guardian|Totem|Summon|Creator|Critter|Master')]
        fam = collections.Counter()
        for ln in sys.stdin:
            if 'not counted' in ln or not re.match(r'\S+:\d+:', ln): continue
            m = re.search(r'(~?\w+)\s*\(', ln.split(': ', 1)[1].split('{')[0]); name = m.group(1) if m else '?'
            f = next((byfile[x[:-4]] for x in sorted(defs[name]) if x[:-4] in byfile), None)
            fam[f or next((k for k, rx in pat if re.search(rx, name)), 'lifecycle, update, other')] += 1
        print(sum(fam.values()), dict(fam.most_common()))
main()
```
</details>
