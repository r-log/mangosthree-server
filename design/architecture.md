# The target architecture

Measured on master 0bbab743b and decided by the maintainer on 2026-09-28. A **Today:** line marks where the tree
differs from the target. Section 8 lists each divergence with the phase that closes it. Every number comes from a
command in the appendix. Sections 5 and 6 (the threads, the build targets) were added on 2026-09-29, measured on
master 7b6a481ce. Sections 1, 6 and 8 and the appendix were re-measured at the end of phase 7, on master fb9ad91ac.

## 1. Layers and the include direction

A layer includes only what its row allows, and nothing includes upward. The chain
`proto -> session -> entities/spells/combat/maps -> motion` is the path a packet takes, not the include direction:
proto is the wire library near the bottom that session and motion build on. The tree agrees: `src/proto` includes
only `src/shared`; session includes it 226 times (116 before phase 6 moved the builders into `session/packets/`), the motion layer 23 times (8 from the kernel's writers, 15 from
`movement/`).

| Layer | Directories in the target | May include |
|---|---|---|
| app | `mangosd/`, `app/` (the world tick, `World`, with its configuration, the game event scheduler and the character database cleaner), `Harness/` | everything |
| scripts | `scripts/` (#83): `surface/`, what a script may call; `dispatch/`, the one implementation of the hook interface in `data/` through which the core reaches the scripts; `content/`, the new scripts; `legacy/`, SD3. `ChatCommands/` (the commands, with `Chat` and `CommandMgr`) and `dbscripts/` (`ScriptMgr` and `ScriptAction`) | everything below app; a file in `content/` only the surface |
| session | `session/`: `WorldSession`, `OpcodeTable`, gateway, `handlers/<domain>/` and `handlers/connection/` (each origin file beside its handler class, the battleground list's sender in `handlers/pvp/`), `packets/<domain>/`, the message builders split from `Chat` | domain, data, motion, proto, persistence, foundation |
| domain | peers: `entities/` (the player's achievements in `entities/player/achievements/`, the unit's motion shell in `entities/motion/`), `spells/`, `combat/`, `maps/` (maps), `ai/`, `social/`, `pvp/battleground/` and `pvp/outdoor/` (pvp), `economy/` | data, motion, persistence, foundation (**not** proto) |
| data | `data/`: the stores, among them `ObjectMgr`'s, and the interfaces below, directly in it; the client data (the DBC and DB2 stores, `SharedDefines`) in `data/dbc/`; the world tables (`ObjectMgr` and its loaders, the item prototypes, the loot store, `QuestDef`, pools, events) in `data/world/`; the spell tables and the aura vocabulary (`SpellAuraDefines`) in `spells/data/`; the read-only configuration interface (#143), the script hook interface (`ScriptHooks`, what the core calls on the script library, #83), the command hook interface (`CommandHooks`, what the core asks of the GM command system, #83), the database script hook interface (`DbScriptHooks`, what the domain asks of the database script engine, #83), the world broadcast the world installs (`WorldBroadcast`, what the code below the world tells every client in it, #143), the server control the world installs (`ServerControl`, the operator's handle on the server and the process's stop request, #143), the reset schedule the world installs (`ResetSchedule`, when the periodic resets next happen, #143) | persistence, foundation |
| motion | `src/motion` (the kernel) and `src/motion/movement/` (splines and the movement record) | proto, foundation |
| proto | `src/proto` (the wire: `WorldPacket`, `Opcodes`, codecs) | foundation |
| persistence | `src/shared/Database` (the driver), `persistence/<domain>/` (repositories: namespaces of free functions that return plain rows) | foundation |
| foundation | the rest of `src/shared` (`ObjectGuid`, a value type, in `Utilities/`, and the game clock in `Time/`) | nothing |

`realmd` is a separate program and uses only foundation and persistence. `tests` may include anything.
`AuctionHouseBot/` is app: it is kept (the 2026-09-28 decision, section 7), off by default, and reaches the domain only through `World`'s timer and one chat command.

These directories **dissolved** (phase 7, #711-#716); each file went to the directory of its layer:
- `Object/` (139 files): 65 to `entities/`, 32 to `data/world/` (`ObjectMgr` and its parts, the item prototypes and
  the loot store), 2 to `data/` (`CharacterCache`), 24 to `ai/`, 10 to `social/`, 4 to `economy/` and 2 to
  `combat/`; `ObjectGuid` was already in `src/shared/Utilities`.
- `WorldHandlers/` (135 files): 24 to `session/` (the handler origin files beside their classes in
  `session/handlers/<domain>/`, `LFGPackets` in `session/packets/social/`, `AccountMgr`), 43 to `maps/`, 26 to
  `social/`, 6 to `ChatCommands/` (`Chat`, `CommandMgr`), 5 to `dbscripts/` (`ScriptMgr`, `ScriptAction`), 12 to
  `data/world/`, 4 to `economy/`, 4 to `entities/` (the player's menus, `GossipDef`, and the object update
  accumulator, `UpdateData`), 4 to `entities/player/achievements/` and 7 to `app/`.
- `Server/` (26 files): 11 to `session/`, 14 to `data/dbc/` and `GameGlobals` to `persistence/`. `References/`: 3 to
  `maps/`, 3 to `social/`; the threat managers are in `combat/`. `Tools/` is gone: the player dump is in `session/`,
  the character database cleaner in `app/`, beside `World`, which calls it, and `Language.h` in `data/`.
- `MotionGenerators/` (the unit's shell over the kernel, 15 files with its README) is `entities/motion/`.
- By name elsewhere: `BattleGround/BattleGroundHandler.cpp` went to `session/handlers/pvp/` and `SpellAuraDefines.h`
  to `spells/data/`.

**Today:** no include line goes against the table.

The domain directories are peers. Include lines that cross between them are allowed, but they cannot spread: they are
a `CheckLayout` ratchet, keyed per includer directory, includer peer and header. The peer is the coupling unit; the
directory stood in for it while `Object/`, `WorldHandlers/` and `References/` held several peers, and since they
dissolved (phase 7) each directory holds one, so the key is in effect directory and header. A new file of a listed peer in a listed directory that includes a listed header adds no key, so
a file can split inside its directory; a new key fails. Only two seams are gated, `entities/player` and
`spells/aura`, from both sides: an include into either from another peer directory and from the seam's own peer
(`entities/Unit.cpp` -> `Player.h`, 34 lines; the 2026-09-28 decision)
is listed per includer file and header and cannot grow, and so is an include against the table. Such a line may
change its includer file in the PR that deletes the old one or removes the include from it, only within the same layer pair and header; a change of
layer pair or header is a new edge. A file that reached a header only through a header a PR cuts may include it directly in that
PR: the line is listed with the reason `reached through <header> before #<PR>`, and the PR shows that the file's include closure
reached the header at the parent commit. Any other new edge is fixed, not listed.

**Today:** 904 such lines, the largest being spells -> entities 179, entities -> maps 172, -> social 45, -> spells 32
and -> pvp 28, spells -> maps 76 and pvp -> entities 63 (849 when this page was first measured; phase 7's moves left
the count as it was).

**Which peers may know which (decided 2026-10-02).** The ratchet above keeps the cross lines from growing; it does
not say which of them are the design and which are debt. This table does. A pair not listed is debt: its ratchet
aims at zero, and the domain tier splits into per-directory libraries along these rows once the unlisted pairs are
gone, not before (section 6 splits the tier as one library first).

| Peer | May include | Why |
|---|---|---|
| entities | spells (the aura storage and the cooldown facts), combat (what a unit's attack loop needs), maps (where it stands) | a unit is a thing in the world that casts, fights and stands somewhere |
| spells | entities, combat, maps | a spell reads its caster and target, deals its damage, and finds its targets on a map |
| combat | entities, spells | threat and damage read units and auras |
| maps | entities | a map holds objects; it never knows what they do |
| ai | entities, spells, combat, maps, motion | an AI reads everything a creature can see and asks for moves; nothing includes ai but scripts and session |
| social | entities | a group or a guild is made of players; nothing in the domain includes social (session does) |
| pvp | entities, social, maps, combat | a battleground is a map of groups fighting |
| economy | entities, social | an auction or a trade is between players |

Two consequences. `entities -> social` (45 lines today, the largest after maps; 336 when this was decided) is debt: a player asks its group
through a fact callback declared beside the player and supplied by social, the shape the group update flags cluster
waits for. And `entities -> pvp` (28; 188 then) is the same shape: a battleground tells the player, not the reverse.

## 2. What each layer may know

Entities, and the whole domain tier, hold state and rules. They never build a packet and never write SQL. A manager
returns facts, the owner sends them, and `persistence/` writes them.

Only session builds packets, using `session/packets/<domain>/` together with proto's codecs. When a packet has to go
out in the middle of a domain call, the domain calls a typed fact callback at the old statement, so the packet keeps
its place in the order. The callback's type is declared in the domain, beside the manager, for example a
`std::function<void(Facts const&)>`. Session supplies the implementation, which builds the packet and sends it. The
domain therefore never names session or `WorldPacket`.

`persistence/` makes every `CharacterDatabase.`, `WorldDatabase.` and `LoginDatabase.` call.

**Today (packets):** 285 `WorldPacket data(` sites: session 275, the domain tier none, scripts 7,
app 3. What a player's own client is
told when its swing is out of reach or faces away, its attack or its auto-repeat spell is cancelled, its pet is set,
its pet action bar is cleared, its stand state changes, it is credited honor for a kill, it completes a quest or it
is sent a system message are ten typed facts declared beside `Player` (`PlayerClientFacts.h`); a rune converted, the runes resynchronised and rune power added are
three declared beside `RuneMgr`; a currency's count changed, its week limit, the weekly reset and every currency are
four declared beside `CurrencyMgr`; the forced reactions, the changed standings, the reputation table, a faction made
visible and a faction's at-war flag are five declared beside `ReputationMgr`; the contact list and a contact's change
are two declared beside `PlayerSocial` (`SocialList.h`). All twenty-four are built into packets by
`session/packets/combat/`, `spells/`, `entities/`, `quests/` and `chat/` and sent through the callbacks `InstallPlayerPacketSinks` installs where a player is created.

**Today (database):** none of the 857 calls is outside persistence; every layer reaches the databases
through the repositories in `persistence/`. Game `.cpp` files hold 856 calls in 65 files.

**Today (entities, the manager audit):**
- No manager builds packets. `CurrencyMgr`, `ReputationMgr` and `SocialList`/`PlayerSocial` report their four, five
  and one client notices as typed facts that `session/packets/entities/` builds.
- None calls the database.
- All twelve are clean: `InventoryMgr`, `PlayerPetCache`, `QuestRewardRules`, `HonorMgr`, which reports a kill's honor
  credit as a typed fact that `session/packets/entities/` builds into its packet, `PetMgr` (the clear of the pet
  action bar is a fact of the player's own client), `RuneMgr`, which reports its three rune facts the same way, and
  `ReputationMgr`, `CurrencyMgr`, `SocialList`, `GlyphMgr`, `TalentMgr` and `QuestStatusMgr`, whose rows their
  repositories read and write (`persistence/characters/`).
- In `spells/`, `SpellCooldownMgr` calls no database and builds no packet: its rows go through its repository
  (`persistence/characters/spells/`), and it reports a cooldown event and the clear of every cooldown as typed facts,
  which `session/packets/spells/` builds into the two packets.
- `QuestCompletePacket` builds the quest-complete fact the player reports, in `session/packets/quests/`. The
  owner-side `SocialMgr`, which the world builds with the player registry it finds characters in, reports each
  friend status fact to the own client of each player it goes to, and `session/packets/entities/` builds the packet.
- `CheckStateOwnership`'s cooldown, honor, pet, rune, currency, reputation and social rows allow the opcodes to the
  session's builders, not to the managers; `SocialList.cpp` keeps a debug log line that names its contact list's. The cooldown row holds `SMSG_COOLDOWN_EVENT`
  and the whole-map `SMSG_CLEAR_COOLDOWNS` only: `SMSG_SPELL_COOLDOWN` and `SMSG_ITEM_COOLDOWN` are the cast's and the
  item's notices, the one-spell clear stays with `Player::SendClearCooldown`, nothing builds `SMSG_MODIFY_COOLDOWN` or
  `SMSG_COOLDOWN_CHEAT`, and a builder of `SMSG_MODIFY_COOLDOWN` for a character's spell joins the row. The pet row
  holds `SMSG_PET_SPELLS`: its empty-guid form, which clears the client's pet action bar, and the action bar of a
  possessed unit are the session's builders' (`session/packets/entities/PetActionBarPacket`, from the player's facts),
  and the same opcode's other full forms, the spell bars of the pet and of a charmed unit, are the owner's
  (`PlayerPet.cpp`); no other `PET`
  opcode is on the row. The row names no table:
  the stable-slot count is a column of the character row, and the five pet tables are written by the pet code and
  mirrored by `PlayerPetCache`, which writes none of them.

Each manager is fixed when its domain is next touched.

**The D4k manager shape is incomplete, not wrong.** The maintainer agreed on 2026-09-28. D4k already gave every
manager what this page asks for: state of its own, no `Player`, reads passed in as parameters, writes made through
call-scoped callbacks, per-row loads, and a test that runs without a `Player`. The packet and the SQL stayed inside
the managers so that the harness record could prove each move verbatim. Each of them already sits behind one narrow
seam: the sink parameter, and `LoadRow`/`Save(guid)`. The fix is therefore a move, not a redesign.

The smallest correction per manager:
- **Packets:** the builder becomes a free function in `session/packets/<domain>`, in the shape `QuestCompletePacket`
  already has. The sink parameter becomes the typed fact callback described above.
- **Database:** the row decoding and the SQL move to `persistence/characters/<domain>`. `LoadRow` takes a plain row,
  and the save reads the manager's state by const reference.

Each correction is one PR per manager, with the harness record byte-identical. A body that moves between files with
different includes is not byte-identical if an unqualified call to an overloaded function binds a different overload
in its new file (on libstdc++, `cos` on a `float` binds `cosf` under `<math.h>` and `cos(double)` under `<cmath>`
alone).

## 3. Shared versus player-only

entities/player/ holds every state only a player has; the domain directories (spells/, combat/, ...) hold what Unit
shares. Reputation, currency, honor, runes and achievements therefore stay in entities/player/. SpellCooldownMgr lives
in spells/ on Unit (Creature has a different cooldown model today).

| Today | Target |
|---|---|
| `QuestStatusMgr`, `QuestRewardRules`, `TalentMgr`, `GlyphMgr`, `InventoryMgr`, `PetMgr`, `PlayerPetCache`, `SocialList`, `ReputationMgr`, `CurrencyMgr`, `HonorMgr`, `RuneMgr` (all in `entities/player/`) | stay |
| `AchievementMgr` (`entities/player/achievements/`, #716) | stays |
| `QuestCompletePacket` (`session/packets/quests/`, the builder of the player's quest-complete fact) | stays |
| `SpellCooldownMgr` | `spells/`, held by `Unit`. **Today:** `Creature` has a different cooldown model (6 methods, `entities/CreatureSpellCooldown.cpp`). |
| `SocialMgr` (realm-wide, built by the world with the player registry, tells every friend lister about a status change; it holds no player's state; under `entities/player/` today) | `social/` (#497: its move lists 15 new keys) |

**Today (`Unit`, 673 member functions, grouped roughly by defining file and name):** combat 189, auras 113, spell
casting 73, lifecycle and update 82, movement 83, stats and power 72, pets/charm/summons 57, visibility 4. The target
puts combat in `combat/`, auras and casting in `spells/` and movement in the motion shell; the rest stays on `Unit`.
The families become component classes `Unit` owns in #601.

**Today (player-only code in `Unit`):** Unit's 16 files hold no C-style casts: row 24's accessor asks `ToPlayer()`, and the durability a hit
done costs the attacker and an item's combat spells go through the item callbacks the player installs (`ItemCallbacks`); they hold 178
`TYPEID_PLAYER` tests; 43 virtuals are overridden only by `Player` (`IsInWater`, `IsUnderWater`, `ProhibitSpellSchool`, `SetSheath`,
`Uncharm`; the combat stats `Unit` asks a player for: `GetMeleeRollExpertiseReduction`,
`GetMeleeSpellExpertiseReduction`, `CalculateMinMaxDamage`, `GetArmorPenetrationPct`, `GetBaseSpellPowerBonus`;
the weapon an attack uses, the item equipped in a slot and a
combat rating's bonus: `GetWeaponForAttack`, `GetEquippedItem`, `GetRatingBonusValue`; what `Mount` and `Unmount` ask of a mounting player:
`UnsummonPetTemporaryIfAny`, `ResummonPetTemporaryUnSummonedIfAny`, `InArena`, `GetCollisionHeight`; and what the
visibility, targeting and aura checks ask of a player: `isGameMaster`, `IsLoading`, `IsLoggingOut`, `GetTransport`,
`GetDrunkValue`; `GetReputationRank`, what the proc handlers ask of a player's reputation;
the combo points `ProcDamageAndSpellFor` and the reactive timers award or clear on a
warrior: `AddComboPoints`, `ClearComboPoints`; the rage `DealDamage` rewards a player's hit: `RewardRage`; the
kill credit and the honor-or-experience test `JustKilledCreature` and the proc checks ask of a player:
`KilledMonster`, `isHonorOrXPTarget`; the faction a player returns to and the ghost run speed the battleground
sets: `setFactionForRace`, `InBattleGround`; what two one-off procs ask of a player: `Say`,
`GetSelectionGuid`; whether a death knight's blood runes are all on cooldown, Blade
Barrier's test: `IsBaseRuneSlotsOnCooldown`; the passive spells a player's new aura state casts,
`ModifyAuraState`'s loop: `CastPassiveSpellsForAuraState`; the
account security level the GM visibility rule and a pet's talent reset compare: `GetAccountSecurityLevel`; whether a player is
moving, the auto-repeat update's test: `isMoving`; the client's control of its own movement, taken and returned by fear and
confuse: `SetClientControl`; a player's short teleport on its own map, `NearTeleportTo`'s player arm:
`TeleportNear`; the damage a player's hit credits to its battleground score and its achievements,
`DealDamage`'s player arm: `CreditDamageDealt`; what `CalculateSpellDamage` reads of a player, whether an
armor specialization spell fits it, its combo points and its combo target: `FitArmorSpecializationRules`,
`GetComboPoints`, `GetComboTargetGuid`; each with the non-player answer as `Unit`'s default). The 43 are 7 motion
answers (#81), 31 questions with the non-player answer as the default, and 5 named debt: `ProhibitSpellSchool` (#600),
`SetSheath` and `Say` (#497), `Uncharm` (row 24) and `setFactionForRace` (#601). The item the proc handlers ask for by
guid (`GetItemByGuid`) is no virtual: `Unit` asks the player's item callbacks for it.
What `Unit` tells a player's own client (its attack or auto-repeat spell cancelled, its pet's guid, its stand state,
a changed melee swing error, the possess action bar, the pet action bar removed) and what a possession does to its
camera, it reports through the client callbacks the player points it at; a unit that is not a player has none and
tells nothing. What a pet tells its owner's client (its mode, its learned and removed spells, its action feedback,
its sound and its hostile reaction) goes through its owner's client callbacks (`GetClientCallbacks`), and an owner
that is not a player has none. `RemovePet` is `Unit`'s own. What `Unit` asks of a player's group, whether another player sees it
through its stealth (`IsGroupVisibleFor`) and a random raid member near it for Prayer of Mending
(`GetNextRandomRaidMember`), it asks through the group callbacks; the group answers (`Group.cpp`). The cooldowns a cast, an aura, a proc or the end of combat start or end are
`Unit`'s too (`AddSpellAndCategoryCooldowns`, `SendCooldownEvent`, `RemoveSpellCooldown`,
`RemoveSpellCategoryCooldown`, `UpdatePotionCooldown`): `Unit` keeps them in its manager through the cooldown
callbacks a player points it at, and a unit that is not a player does nothing.
The aura bodies live in `spells/auras/`, beside the aura storage (`spells/AuraContainer.h`).
The combat bodies, the threat managers and the leaf math live in `combat/`. A kill and a heal tell battlegrounds,
outdoor PvP and groups through the hooks in `data/` (`BattleGroundHooks`, `OutdoorPvPHooks`, `GroupHooks`), which
mangosd installs, and a dungeon records the kill credited to a player itself (`DungeonMap::CreditCreatureKill`).

## 4. The finish line per layer: the layout gate matches this page

A layer is done when its gate enforces its rule on a clean clone, and it is finished when it is its own build target
(section 6): from that day the linker enforces the include direction and the gate only guards what the linker cannot
see. The counters are **ratchets against regression only, not finish lines**: the method counts (ctest `player_methods`, `unit_methods`, `world_session_methods` and `object_mgr_methods`, `method_count.py --all --gate` at Player 900, Unit 675, WorldSession 150, ObjectMgr 233, lowered in the PR that cuts them), R1, M1,
the downcast counts (ctest `player_downcasts`, `creature_downcasts` and `pet_downcasts`, `downcast_count.py --gate` at
0 C-style casts in `src/game`; ctest `total_downcasts` at 518, the
C-style casts, the `static_cast`s and the calls of the checked downcasts `ToPlayer()`, `ToCreature()` and `ToPet()`
together, so a cast rewritten as a checked downcast leaves it where it was and a new downcast of any kind but
`dynamic_cast` fails it; ctest `static_downcasts` at 2, the two inside `ToPet`, which test `IsPet()` first; ctest
`dynamic_downcasts` at 12, the waypoint commands' six that ask whether a creature is a
waypoint marker and the harness's six that ask for its own AI or summon; ctest `const_casts` at 0),
the database-call count, and ctest `manager_isolation`, which also holds the managers and the stores (its manager
list, every file directly in `data/`, `SpellMgr` and `SocialMgr`) at no singleton reference but their own accessor: a
manager or a store takes its dependencies in the constructor, or the read as a parameter.

| Layer | Rule | Gate |
|---|---|---|
| every file | lives in a directory named here; includes by path; only the edges section 1 allows | `CheckLayout`, built (#179). It ratchets from the measured edges listed in `layout_allow.txt`; `layout_gate.py --check` prints the count per bucket. Edges against the rule or into a gated seam are keyed per includer file and header; a line may change its includer file in the PR that deletes the old one or removes the include from it, only within the same layer pair and header, and a change of layer pair or header is a new edge. Sideways edges, between two domain peers, are counted in its summary by layer pair and are not gated: the peers are one tier, and their coupling is reduced where the code is changed. The rules name directories only. A file can split inside its directory. An edge leaves its allow-list in the PR that removes it, and a new one fails. `CheckIncludeCollisions` (#174) keeps the include directories of each target from serving one spelling twice. |
| proto, foundation | nothing above | `CheckProtoBoundary` (holds, 0 lines out). Foundation has no gate yet (0 lines out). |
| motion | proto and foundation only | `CheckMotionBoundary`. It holds for `src/motion`, `movement/` included, and only the kernel outside `movement/` may not log. A unit's movement record has one owner: `CheckMovementWriters` (private to `Unit`, written only through its named operations, each from its own files). |
| persistence | the only place a `*Database.` call is spelled and a result or a field is read | `CheckDatabaseCalls`: no `CharacterDatabase`, `WorldDatabase` or `LoginDatabase` call in `src/game`, `src/scripts`, `src/shared` or `src/mangosd` outside persistence and the driver; `CheckRowTypes`: no `QueryResult`, `QueryNamedResult` or `Field` there; `CheckSyncDb`: the blocking calls in the files it lists |
| data | no domain, session or scripts header | `CheckLayout`; a `CheckHeaderReach` row for `ObjectMgr.h`, and one per store header, which reaches no `ObjectMgr.h`, entity, session, world, database or packet header |
| domain | no `WorldPacket.h`, `Opcodes.h`, `WorldSession.h` or `*Database.`; no wire bytes; the directories are peers under the ratchet; gated seams `entities/player` and `spells/aura`; managers never name `Player` | `CheckLayout`, `CheckDomainPackets` (no packet by value, no opcode name, and no wire word: `ByteBuffer`, `ByteBufferException`, the packed guid names or `ByteBuffer.h`), `CheckManagerIsolation`, `CheckHeaderReach`, `CheckSessionSeam`, `CheckSpatialBoundary`, `CheckBlockedMasks`; `CheckStateOwnership` re-pointed at the session and persistence files |
| session | builds the packets; never includes scripts or app | `CheckLayout`; `CheckStateOwnership` (who may spell an opcode) |
| scripts | new content reaches only the surface; legacy reaches the core only through its compatibility layer, listed line by line, which can only shrink | `CheckMotionMasterShim` (legacy `MotionMaster` calls); `CheckScriptSurface`: what new content and the surface headers include, the core symbols content objects refer to, and that nothing outside legacy includes a legacy header, and the legacy reach, one line per legacy file, kind and core name in `src/tests/script_legacy_reach.txt`, which can only shrink (15,220 lines over 440 files at the start, #83) |

## 5. The threads, and who owns what

The layers say who may *include* what; this section says who may *touch* what at run time. The model is already
in the tree, and most of it is already enforced. It is written here because it is the part of the architecture
that is correct and invisible.

**One world thread owns the game.** `World::Update` runs the tick under `TickGuard::Scope`, in this order: the
timed managers (mail, auctions, the auction bot, LFG), then `SessionRegistry::Update` (each session's queued packets are
handled here, on this thread, outside any map, until the first one only a map's update may take (a
`PROCESS_THREADSAFE` packet of a player in the world): the session rule below),
then `MapManager::Update`, then the posts the map phase left for the world thread (`ApplyAfterMapPhasePosts`) and the aura holder updates it left (`ApplyOffMapAuraUpdates`), then the harness, battlegrounds and
outdoor PvP, then `ProcessResultQueue` for the three databases (every async query's continuation runs here), then the
console's queued commands. Nothing else touches game state.

**Map workers own one world map at a time.** `MapManager::Update` opens the map phase (`MapPhase::Begin`), hands
every world map to the `MapUpdater` pool (`MapUpdateThreads`, default 2; each worker is a registered MySQL client
thread through `DbThreadGuard`), blocks at the barrier (`wait`), and closes the phase. `Map::Update` takes a
`MapPhase::Scope`, so the thread running it owns that map; a transport deck's update is nested inside the map it
sails and takes its own scope, which owns the deck and the map whose update it interrupted, and on return the thread
owns that map alone again. A unit on a deck is also owned by the update of the map its vessel sails
(`MapPhase::OwnsUnitOn`): a world map and the decks of the vessels sailing it are one world, updated on one thread.
With the pool off, or under the harness's stepped clock, the world thread updates the maps in turn, one scope at a
time, which is what makes a harness run deterministic. A vessel that reaches the end of a map decides so on that map's
thread and *crosses* only after the barrier, on the world thread, because the destination may be updating on another
core.

**Network threads own sockets, never game state.** `net::Server` (epoll, kqueue, IOCP or io_uring behind one facade)
runs one poller per worker (on Windows the workers share one completion port), one `ClientConnection` per socket (a
client in the world holds two, its two streams), and a decoded packet crosses to the game through exactly one door:
the session's `SessionMailbox`, a locked queue drained by `SessionRegistry::Update` and by the update of the player's map. Sends
go the other way through the session's `proto::SessionLinks`, which routes each opcode to one of the two streams.
During account lookup and attach the network thread runs the login and character queries synchronously and reads
world configuration (`sGameConfig.getConfig`, `sSessionRegistry.PlayerSecurityLimit` and the session constructor's locale reads,
`WorldGateway.cpp:101-317`), and the login request crosses to the world as a struct handed to `Attach` and queued
through `SessionRegistry::Add` (`SessionRegistry.cpp:106-111`), never as a packet, which is why the rule holds.

**Three database delay threads** (login, characters, world) execute the async queries; their results wait in the
`SqlResultQueue` until the world thread calls `ProcessResultQueue`. **Three service threads** never touch the game:
the console reader queues commands for the world thread, the log's console writer, and the anti-freeze watchdog,
which aborts the process when the tick counter stops moving.

**Four locks between map threads are leaves.** A script's outdoor PvP zone player set (`ZonePlayerSet`), each map's
team-buff queue (`TeamBuffQueue`), the capture-point slider store (`CapturePointSliderStore`) and the world's
after-phase queue (`AfterMapPhaseQueue`) each guard game state reached from more than one map thread. Each is taken
under nothing on a map thread, and nothing is called while it is held but its own container, so no lock order through
it can cycle; each has a test that holds it and shows its operations pending. Three locks held across game code can
be held when one of the four is taken. Two are the queue locks, both held on the world thread outside the map phase:
the console command queue's, across each console command in `World::ProcessCliCommands`, and the session-add queue's,
across `SessionRegistry::List` in `SessionRegistry::Update`. A leaf reached from code the world thread runs can be taken
under either (the zone player set, the slider store); a leaf taken only inside a map's update or in `World::Update`
itself never is (the team-buff queue, the after-phase queue). The third is the map manager's lock, held while
`MapManager::CreateMap` builds an instance and loads its active objects and while `MapManager::DeleteInstance`
unloads one; it sits above a leaf only through a capture point on an instance map, of which the shipped data has
none.

| Rule | Enforced by |
|---|---|
| Game state is touched by the world thread, or by the worker whose scope owns the map. A deck's scope also owns the map whose update it interrupted, and a unit on a deck is also owned by the update of the map its vessel sails: one world, one thread. A unit on any other map is not | `MapPhase::Owns`, and for a unit `Unit::IsOwnedByThisThread` through `MapPhase::OwnsUnitOn` (counted process-wide, asserted under `MANGOS_DEBUG`), at two places: the movement kernel (`Unit::AssertMotionOwner`) and the spell seam (`Unit::AssertSpellSeamOwner`, run when each of the six registry contexts of a `Unit` site is built: `DummyAuraProcContext`, `HasteAuraProcContext`, `ProcTriggerSpellAuraProcContext`, `SpellDamageTakenContext`, `SpellHealingDoneContext` and `MeleeDamageTakenContext`) |
| Session handlers run on the world thread in `SessionRegistry::Update`, outside the map phase, or on the thread updating the player's map: `Map::Update` drains each in-world player's queue through `MapSessionFilter` under the map phase, on a map worker when the pool runs and, when no worker pool runs, on the world thread, which updates the maps itself, map by map, under the map phase (`MapManager.cpp:318`, `:333-341`), taking the rows marked `PROCESS_THREADSAFE` and `PROCESS_INPLACE`, 73 of the 437 bound rows (attack swing, attack stop and sheathing among them). Each drain stops at the first packet its filter refuses, so a `PROCESS_THREADSAFE` row of an in-world player runs only on the map's thread, and a `PROCESS_INPLACE` row on whichever drain reaches it (`SessionRegistry.cpp:413`, `Map.cpp:919-928`, `WorldSession.cpp:210-269`, `LockedQueue.h:82-99`) | not yet built: `CheckSessionSeam` checks four named files for session calls and no threading |
| No synchronous database acquisition under the tick | `TickGuard` (strict mode asserts; the CI job proves the four strict cases stand) and `CheckSyncDb` |
| Packets cross from the network only through `SessionMailbox` | the `proto` boundary: `IClientLink` / `IWorldGateway` |
| A map never writes into another map during the phase, except within one world: a world map and the decks of the vessels sailing it write into each other, on that map's thread | transport crossings run after the barrier; a team buff for a player on a map the calling thread does not own is posted to that map's `TeamBuffQueue` and applied by that map's own update, the first statement after its `MapPhase::Scope` (`Map::ApplyTeamBuffs`, pinned by `CheckTeamBuffDrain`), and a deck's update owns the map it interrupted, so a buff for a player there is applied at once; a defense or zone-under-attack message and a missing graveyard link raised during the phase are posted to the world's `AfterMapPhaseQueue` and applied by the world thread after the barrier, the statement after `sMapMgr.Update` (`World::ApplyAfterMapPhasePosts`, pinned by `CheckAfterMapPhaseDrain`); an aura holder whose caster is a player on another map is updated by the world thread right after them (`World::ApplyOffMapAuraUpdates`, pinned by the same gate) |
| State every map thread can reach (outdoor PvP's scripts) is touched under a leaf lock, as an atomic, or after the barrier | the zone player set and the capture-point slider store are leaf locks; Eastern Plaguelands' tower counts are atomics, each read once by the script's zone-entry override; the team buffs and the after-phase posts are the routes of the row above. A caller that bypasses a route or reads a count twice passes every test: review holds them |
| A harness run is deterministic | the stepped clock runs every map inline, in order, on one thread |

**Today:**
- An aura holder whose caster is a player on a map the updating thread does not own waits for the world thread:
  the target's map posts the holder's update (`OffMapAuraUpdates`, declared beside `MapPhase`), and `World` runs it
  after the map phase with the same time, expiry included (`World::ApplyOffMapAuraUpdates`, the statement after the
  after-phase posts, pinned by `CheckAfterMapPhaseDrain`). A periodic tick and an aura's per-second cost check that
  the thread owns their caster at the spell seam; harness scenario 939 runs an aura whose caster changed map, with no
  violation (#599).
- Ownership is checked at two seams, the movement kernel (`Unit::AssertMotionOwner`) and the spell seam
  (`Unit::AssertSpellSeamOwner`), where a unit's per-spell handlers enter the registry: each of the 11 dispatches of
  a `Unit` site builds one of the six contexts that hold the unit, and building it checks the unit. Both checks
  count by the one-world rule (`Unit::IsOwnedByThisThread`): a world map and the
  decks of the vessels sailing it are updated on one thread, each deck's update nested inside the world map's, so the
  update of either owns the units of both. Every other touch is counted: a unit on another world map or an instance
  and, once a vessel has crossed to another map, a unit on the map it left, touched from its deck's update, or a unit
  on its deck, touched from that map's update. Every other part of a map's state (its grids, its object stores, the
  spell and aura code outside those 11 dispatches) relies on the phase structure and on nobody reaching across.
- The network pool is sized by `hardware_concurrency()` (`net/reactor/ReactorServer.cpp:110`), not by the
  configuration. `Network.Threads` said otherwise and was read by no source file; it was removed from
  `mangosd.conf.dist.in` on 2026-09-29. `Network.OutKBuff`, `Network.OutUBuff` and `Network.TcpNodelay` were read by
  no source file either and are removed too; the engine sets its own socket options.
- The game draws from the seeded `RNG` only: its 7 C library `rand()` draws moved to it, and `CheckRawRand` holds
  `src/game` at 0 draws and one `srand`, `World.cpp`'s. SD3 is the exception until #83: its 21 `rand()` draws (20
  lines in 10 script files) still use the C library. On Windows the UCRT keeps `rand()` state per thread, so
  `World.cpp:242`'s `srand` seeds only the main thread, and SD3's draws on the pooled map workers
  (`MapUpdateThreads` 2) come from an unseeded per-thread stream (seed 1, the same on every worker and every boot);
  on glibc they share one stream, seeded from the wall clock by that `srand`.

## 6. Build targets

The include direction is enforced by a grep gate (`CheckLayout`). The end state enforces it with the linker: one
static library per layer, linked in the direction of section 1's table, so an include against the rule does not
compile-and-pass, it fails to link. A library cannot lie about its dependencies.

**Today:** all nine layers are targets.

| Layer | Target today | Links |
|---|---|---|
| foundation | `shared` (with the game clock, `Time/`), `mangos_crypto`, `terrain`, `geometry` | `Threads`, `utf8`; crypto stands alone |
| persistence (driver) | `shared_db` | `shared`, MySQL |
| persistence (repositories: `persistence/`, with `GameGlobals`, the database globals) | `persistence` | `shared_db` |
| proto | `proto` | `shared`, `mangos_crypto` |
| motion | `motion` (with `movement/`) | `proto` |
| data (`data/`, `data/dbc/`, `data/world/` and `spells/data/`) | `data`, no precompiled header | `persistence` |
| domain (the domain directories of section 1, each whole) | `domain`, its own precompiled header (`pchdomain.h`) | `data`, `persistence`, `terrain`, `geometry`, `proto`, `motion`, Detour and zlib |
| session (`session/`) | `session`, its own precompiled header (`pchsession.h`), the player dump (`session/PlayerDump`) among it | `domain` and what it links |
| app (`app/`: the world tick, `WorldConfig`, the game event scheduler and the character database cleaner `World` calls; the harness and the auction bot) | `world`, its own precompiled header (`pchworld.h`), with the harness core and the auction bot; each folder of `Harness/scenarios/` is a static library of its own, `harness_<folder>`, that `world` links and that links `world` (a Windows archive cannot pass 4 GB) | `scripts` and what it links |
| scripts (the dispatcher and the surface in `src/scripts/`, the chat commands with `Chat` and `CommandMgr` in `src/game/ChatCommands/`, and `ScriptMgr` and `ScriptAction` in `src/game/dbscripts/`) | `scripts`, its own precompiled header (`pchscripts.h`) | `session` and what it links |
| scripts (SD3, `src/scripts/legacy/`) | `scripts_legacy` | `scripts` |
| app | `mangosd` | `world`, `proto`, `scripts`, whose dispatcher it installs, and `scripts_legacy` when SD3 is built |
| tests | `mangos_tests` | `world` (and through it `scripts`, `session`, `domain` and `data`), `scripts`, `motion`, `proto` |

The layer boundaries the linker checks today are the ones around `motion` and `proto`, `data`, `domain`, `session`
and `scripts`: a file of one of those layers that calls into a layer above it does not link on the Linux runners,
where `world` comes before `scripts`, `scripts` before `session`, `session` before `domain` and `domain` before `data`
on the link line. No include line goes against the rule in section 1. The last ones, domain -> proto, were
invisible to the linker (`proto` is a target below), so `CheckDomainPackets` keeps them at zero. `world` does not link
`scripts_legacy`: the core calls the scripts through the hook interface (`data/ScriptHooks.h`), and `mangosd` installs
the dispatcher at start-up, which hands each hook to SD3 when SD3 is built.

The sizes, by target layer (from `layers.py files`, lines of `.h`/`.cpp`): scripts 260k (SD3, the dispatcher, the
surface, `ChatCommands` and `dbscripts`), entities 94k, spells 61k, data 56k, session 52k, app 37k (with the harness),
persistence 27k (with the driver), social 22k, maps 20k, pvp 19k, combat 11k, ai 7k, economy 3k.

**The rule for splitting.** A layer becomes its own target in the PR that brings its upward edges to zero, never
before: a library with an upward include does not link, so the split *is* that layer's finish line, and it cannot be
faked. The domain tier splits as one library first (its directories are peers with cycles: entities <-> spells
179 / 32) and into per-directory libraries only if a cycle is ever cut on purpose. The order follows section 8:

1. `data`: done (phase 5): row 5 is closed and `data` is a target.
2. `domain`: done (phase 5): row 2 is closed and `domain` is a target. Row 1 (domain -> proto) is closed (phase 6). It was
   not upward for the linker, `proto` being a target below `domain`, and `proto` is not among the domain's links:
   it comes through `motion`.
3. `session`: done (phase 5): its `World.h` and script edges went in #143 and #83, and `session` is a target.
4. `scripts`: done (phase 5): the `scripts` target holds the dispatcher (#83), the surface, the chat commands,
   `Chat`, `CommandMgr`, `ScriptMgr` and `ScriptAction`, in `src/game/ChatCommands/` and `src/game/dbscripts/` since
   phase 7; the chat commands reach the auction bot through `AuctionBotControl` and the events and the harness through
   `data/ServerControl`. Their move into `src/scripts/` (two directory renames) comes with the first new-content PR,
   when the gates that key on their paths learn `src/scripts`. New scripts build in `scripts_content`, which links only
   `scripts` and has no precompiled header. SD3 builds as `scripts_legacy` from `src/scripts/legacy/`, optional as now,
   and the dispatcher hands it each hook. The core reaches SD3 only through the hook interface (#83).
5. `app`: done (phase 5): `World`, `WorldConfig`, the game event scheduler, the harness and the auction bot build as
   the `world` library, which `mangosd` and the tests link; `game` no longer exists.

Each split PR moved the layer's sources into the new target (a `file(GLOB)` for each directory the layer holds
whole; since phase 7 every layer holds its directories whole, and no target lists a file by name), gave it its own
precompiled header or none, and deleted that layer's rows from `layout_allow.txt`. `mangos_tests` links every
target, as it links three today.

## 7. Not decided

| Question | Options |
|---|---|
| `AuctionHouseBot/` (2 files; a non-blizzlike feature) | **Kept** (decided 2026-09-28): optional, off by default, measured as app. Not a decoupling concern; a harness family that needs a quiet auction house disables it in the configuration rather than removing it. |
| The script surface (#83), what scripts call on the core | **Decided 2026-10-29.** Scripts are a layer of their own under `src/scripts/`: the surface, which is what a script may call, as views over handles and strong ids implemented on the core; the dispatcher, the one implementation of the core's hook interface; new content; and the old SD3 library as legacy. A new script includes only the surface, and its object file refers to no symbol another project library defines; a gate checks both and refuses to pass when it finds no surface. Legacy reaches the core through a compatibility layer listed line by line that can only shrink, and is deleted with the last legacy file. Scripts hold handles across ticks and bind a view once per hook. Movement verbs join the surface when the kernel owns every movement flag; per-spell behaviour belongs to the spell registry. The surface sits in the scripts layer because it builds gossip menus and vendor lists, which are the session's, and nothing below scripts includes it. Each family lands whole, with tests, when the first new script needs it; the authoring model is built after the finish line. Only content that cannot exist in 4.3.4 is deleted: the Classic Zul'Gurub raid scripts went; Zul'Aman, the empty placeholders and every script tied to 4.3.4 content stay. |

## 8. Divergences

This page resolved four earlier questions: the proto arrow; #76's layout rule, replaced by the ratchet in section 4;
where reputation, currency, honor and runes live; and the rule for the domain tier.

Every row is closed (phase 7). Rows 12 and 24 moved to #497 with their text, as did `Unit` built of parts (#601,
named in row 13 and section 3); #497 lists what was left for after the epic.

| # | Today, against the target | Closed by |
|---|---|---|
| 1 | domain -> proto: none; the domain tier builds no packet (`layers.py src packets`). `CheckDomainPackets` (`src/tests/tools/domain_packets.py`) keeps it so, with no allow list: no domain file and not the domain's precompiled header includes a proto header, names a `WorldPacket` by value or names an opcode. `Unit.h`, `Player.h`, `Object.h`, `Map.h`, `Group.h` and `Spell.h` reach neither `WorldPacket.h` nor `Opcodes.h` (`CheckHeaderReach`). The domain reads and writes no wire bytes either (phase 7, wire words 55 -> 0): `CheckDomainPackets` also refuses `ByteBuffer`, `ByteBufferException`, the packed guid names and `ByteBuffer.h` in a domain file. A unit hands the session its movement record as a value (`Unit::WireMovementInfo`), written with the motion layer's `MovementInfo::Write`; the session writes the taxi mask (`session/packets/entities/TaxiPackets`), the character list entry (`session/packets/entities/CharacterEnumPacket`), the loot window (`session/packets/economy/LootPackets`) and a cast's targets (`session/packets/spells/CastTargetsPacket`); an object update is a list of values (`UpdateBlock`, `UpdateValues`, with the movement captured as `entities/MovementUpdate`), captured at the statements that built it and written by `session/packets/entities/UpdateObjectPacket`; and a guid is packed on demand (`ObjectGuid::WriteAsPacked`). A speaker's chat tells the clients that hear it through `entities/ChatNotices` (a creature's say, yell, emote and localized text, a player's say, yell, emote, whisper and the automatic reply it gets), built by `session/packets/chat/ChatPackets`; the speaker keeps the range, the team and the listeners. A player's achievements tell clients through `AchievementNotices` (declared in `AchievementMgr.h`: the achievement chat, the achievement earned, a criteria's progress, the deletions and every achievement), built by `session/packets/entities/AchievementPackets`; the manager keeps who hears (the guild's members and the players in range), and the inspect answer and the realm first are the session's own sends. A unit's movement tells clients through `entities/MotionNotices` (the change to the client that moves it, the spline and an acknowledged change to the units around it, the heartbeat and the monster moves), built by `session/packets/entities/MotionPackets` with the motion writers; the unit keeps who moves it and counts the changes no packet was built for. A world object shows the clients around it through `entities/WorldObjectNotices` (its animations, sounds and music, a unit's emote, power, mount and vehicle, a creature's reaction and a building's damage) and tells one player's client what concerns only it (a spirit healer's timer, a page text, a fishing result, a barber's chair, an item's time and gems, an object destroyed, a pet's cooldowns and a vehicle aura cancelled), built by `session/packets/entities/WorldObjectPackets`. A player's fights, deaths and duels tell its client through `entities/player/combat/PlayerCombatNotices` (the swing errors, the combo points, the ghost, the spirit healer on the minimap, the corpse delay and the duel's bounds, end, winner and countdown), built by `session/packets/entities/PlayerCombatPackets`. A player's quests tell its client through `entities/player/quests/QuestNotices` (a full log, an event objective done, a failure, a timer run out, an invalid quest, a share's offer and result, a kill credited and the quest givers' statuses), built by `session/packets/quests/QuestPackets`. A player's spells tell its client through `entities/player/spells/PlayerSpellNotices` (its spell book, its action bars, its proficiencies, an item's cooldown, a cleared cooldown, its pet's and its charm's spells, a failed taming, an involuntary talent reset and the talent reset prompts), built by `session/packets/entities/PlayerSpellPackets`; a school's lockout goes through the world object notices' cooldown list. A player's bags, loot, mail and purchases tell its client through `entities/player/inventory/InventoryNotices` (its equipment sets, an item received, an equip, buy or sell failure, the loot window and its changes, a mail result, new mail and an item bought), built by `session/packets/entities/InventoryPackets`; an item received goes to the group when the player shares it. A player's place in the world tells its client through `entities/player/world/PlayerWorldNotices` (its difficulties, its instances' resets, binds and saves, its mirror timers, the environment's damage and its drunkenness to the units around it, a new taxi path, the raid-group reminder and its battleground statistics), built by `session/packets/entities/PlayerWorldPackets`; the durability lost at a fall's death is the client fact a killing blow already reports. What a player tells its own client about itself goes through `entities/player/PlayerNotices` (its transfers between maps, its experience and levels, its cinematics, its login state, its titles and its charters), built by `session/packets/entities/PlayerPackets`. The writers of a player's talents, of its pet's and of its equipment for an inspection, and of a charm's action bar, are the session's (`session/packets/entities/TalentPackets`, `PetActionBarPacket`'s `WriteActionBar`); the player still repairs a stored talent group count above the maximum when it sends its own talents. The auction house selects the auctions a list shows (`CollectBidderItems`, `CollectOwnerItems`, `CollectPendingSales` and the search's `SelectAuctionItems`), and the session writes them (`session/packets/economy/AuctionPackets`). A cast packet's targets, and what it carries after them, the trajectory or the archaeology weights, the session reads (`session/handlers/spells/CastTargetsReader`) and hands to `SpellCastTargets`' setters and `SpellCastTargets::SetTrajectory`. The battleground and outdoor PvP scripts add their world states to a `data/WorldStates` list, and a player's initial and changed world states are facts of its own client, built by `session/packets/maps/`. The battlegrounds tell clients through `BattleGroundNotices`, whose builders are in `session/packets/pvp/`; the battleground's messages and yells go through them too, built in each player's locale for the players `BattleGround::BroadcastWorker` finds. The pvp peer includes nothing of proto. A fight tells the units around it through `combat/CombatNotices` (the melee swing and its start and stop, the spell damage, heal, miss, resist, periodic and damage shield logs, and a threat list's changes), whose builders are in `session/packets/combat/`. A map tells its players through `maps/MapNotices` (the permanent instance bind, the encounter frame, the weather, the map-wide sound and a creature's yell to the whole map), whose builders are in `session/packets/maps/`; who hears is still the map's own send to its players. The per-locale chat cache is the session's (`session/packets/chat/LocalizedPackets`), and the maps peer includes nothing of proto. An arena team tells its members through `social/ArenaTeamNotices` (its stats and its events), and the session builds its roster, query, stats, inspect and calendar list in `session/packets/social/`. A group tells its members through `social/GroupNotices` (its leader, roster, raid markers and target icons, its loot rolls and master loot list, a member's stats and the ready check), and the party member stats packet left the session port for `session/packets/social/GroupPackets`. A guild tells its members through `social/GuildNotices` (its events and its guild and officer chat; the guild keeps who may speak and who listens), and the session builds its roster, query, ranks, event log and calendar list; the guild bank tells a viewer its changed slots and its members a tab's text through the same notices, and the session builds its content, tabs, money and logs (`session/packets/social/GuildBankPackets`). A chat channel makes each of its notices a `ChannelNotice` value and tells its members through `social/ChannelNotices` (its notices, its member and user lists and its messages), built by `session/packets/social/ChannelPackets`. The social peer includes nothing of proto. A spell's cast tells its caster and the units around it through `spells/pipeline/SpellNotices` (its failure, start, go, effect log, interruption, channel and resurrect offer); the cast classifies its go targets and computes its heal prediction, and `session/packets/spells/SpellCastPackets` builds the packets; the cast's pushback is a spell notice too. A spell's effects tell clients through `spells/pipeline/SpellEffectNotices` (the kill, dispel and steal logs, a failed dispel, a cleared target, a duel request, a totem, a learned taxi node and a new home), built by `session/packets/spells/SpellEffectPackets`. A unit's auras tell clients through `spells/auras/AuraNotices` (an aura's change, and the visible auras a player is shown when it comes to see the unit, `Unit::SendVisibleAurasTo`), built by `session/packets/spells/AuraPackets`. The spells peer includes nothing of proto. `Player::SetClientControl`, reached from `Unit` as an override, tells its own client the control update and the active mover as two client facts (`ControlUpdateFact`, `ActiveMoverFact`, built by `session/packets/entities/ClientControlPackets`) at the statements that sent them; the grant and the revoke of its session's mover authority on a `Unit*` stay the port's (`GrantMover`, `RevokeMover`); its time sync request is a client fact too (`TimeSyncRequestFact`) | closed (phase 6; the wire bytes in phase 7) |
| 2 | domain -> session: 0 lines. A player holds its session through `entities/player/PlayerSession`, which the world session implements; code above the domain reaches the world session's own members through `SessionOf`. The dungeon finder, the ticket manager, the auction house, the calendar, the battlegrounds, the fights, the maps, the arena teams, the groups, the guilds, the chat channels, a spell's cast, its effects, the auras, the speakers' chat, the achievements, a unit's movement, what a world object shows and a player's fights, quests, spells, inventory, place in the world and own state tell clients through notices declared beside each (`LfgNotices`, `TicketNotices`, `AuctionNotices`, `CalendarNotices`, `BattleGroundNotices`, `CombatNotices`, `MapNotices`, `ArenaTeamNotices`, `GroupNotices`, `GuildNotices`, `ChannelNotices`, `SpellNotices`, `SpellEffectNotices`, `AuraNotices`, `ChatNotices`, `AchievementNotices`, `MotionNotices`, `WorldObjectNotices`, `PlayerCombatNotices`, `QuestNotices`, `PlayerSpellNotices`, `InventoryNotices`, `PlayerWorldNotices`, `PlayerNotices`), and a player's menus (`GossipDef`, entities) through `GossipNotices`, all of which the session installs (`InstallClientNotices`). The object updates the domain accumulates (`UpdateData`, entities) go out through the port's `SendUpdateObjects`, which the session builds (`session/packets/entities/UpdateObjectPacket`) | closed (phase 5) |
| 3 | `World.h` is included by nothing below app. `GameConfig` holds the configuration whole (the data path, the force-loaded maps and the `.mmap` switch included), `session/SessionRegistry` the sessions, `data/WorldBroadcast` what is told every client, `data/ServerControl` the operator's handle (a game event's start and stop and the GM harness's runs among it) and the stop request, and `data/ResetSchedule` the periodic reset times; a guid generator that runs out calls the overflow handler the world installs (`ObjectGuid.h`), and a character delete refreshes the realm character count itself. The layout gate holds it: a new line fails | closed (#143) |
| 4 | `ScriptMgr.h` and `Chat.h` included below scripts 0 times (`Chat.h` 23 times when #83 began): a map runs its database script steps and the domain starts its events through `data/DbScriptHooks`, which `mangosd` installs; the session builds the chat packets and system messages, the domain tells its chat through its notices, which the session builds and reports a player's system messages as a client fact, and the GM commands are reached through `data/CommandHooks` | closed (#83; the domain's chat packets became facts with row 1, phase 6) |
| 5 | data -> domain: 0 lines. The runtimes moved beside their peers (`PoolSpawner`, `CreatureLinkingHolder`, `GameEventScheduler`, `PlayerConditions`, `SpellRules`), the tables stayed (`PoolManager`, `CreatureLinkingMgr`, `GameEventMgr`, `LootStore`), and the data layer asks the domain through installed facts (`TerrainFacts`) and subjects (`DisableSubject`). `data` is its own target. `data/` holds 43 stores (its README lists them), each a container and its lookups that names no entity, session, packet or database type and is tested with no database; every `ObjectMgr` table is held in them (or in `KeyedRecordStore`s), the creature class level stats last, with their loader's fix, and `ObjectMgr` keeps the loaders and forwards its getters | closed (phase 5; the store moves in phase 7) |
| 6 | `src/motion/movement/` includes nothing above motion (0 lines) | closed (#81): `CheckMotionBoundary` covers `src/motion`, `movement/` included |
| 7 | `PlayerDump` is in `session/` and `CharacterDatabaseCleaner` beside `World`, the layers they build in, and `Language.h` in `data/`; `ObjectGuid` is in `src/shared/Utilities` and names a player through the resolver the world installs | closed (phase 6) |
| 8 | 0 database calls outside persistence | closed: `CheckDatabaseCalls` keeps it at 0 |
| 9 | **Entities, Today:** no manager builds packets (`CurrencyMgr`'s four, `ReputationMgr`'s five and `SocialList`/`PlayerSocial`'s contact list are typed facts built by `session/packets/entities/`); none calls the database; all twelve are clean (`InventoryMgr`, `PlayerPetCache`, `QuestRewardRules`, `HonorMgr`, whose kill's honor credit is a typed fact built by `session/packets/entities/`, `PetMgr`, the clear of the pet action bar now a fact of the player's own client, `RuneMgr`, whose three rune facts the same directory builds, and `ReputationMgr`, `CurrencyMgr`, `SocialList`, `GlyphMgr`, `TalentMgr` and `QuestStatusMgr`, whose rows their repositories in `persistence/characters/` read and write). **Spells, Today:** `SpellCooldownMgr` calls no database (its rows go through its repository in `persistence/characters/spells/`) and builds no packet: its cooldown event and clear of every cooldown are typed facts, built into packets by `session/packets/spells/` and sent through the callbacks the session installs where a player is created. `SpellModMgr` builds no packet and calls no database: its modifier change is a typed fact built by `session/packets/spells/` | closed (#144 for the database: no manager calls it, each is tested from plain rows and its repository over the fake connection; the rest measured in phase 7: the fourteen managers name no opcode but in one comment, call no database and name no packet type, `WorldPacket`, `ByteBuffer` or `PackedGuid`) |
| 10 | `CheckStateOwnership`'s achievement row: the session builds its owner's packets (`session/packets/entities/AchievementPackets`), as it builds the other managers'; `QuestCompletePacket` is in `session/packets/quests/` and builds the player's quest-complete fact | closed (phase 6) |
| 11 | `Player` forwarders for quests, talents and inventory: no pure forwarder is left; the 23 `Player` methods that still call the three managers supply inputs the managers do not hold | closed (#78, measured in phase 7) |
| 12 | `SpellCooldownMgr` is in `spells/` and held by `Unit`, but only players use it (the type guards at its `Unit` call sites stay), and `Creature` has its own cooldown model (scenario 938); the spell modifiers' manager, `SpellModMgr`, is in `spells/`, owned by `Player`, `Unit` holding a pointer | moved to #497 (phase 7): the Creature fold, a behaviour change, in #600 on 4.3.4 evidence |
| 13 | `Unit`: 0 C-style casts (row 24's accessors ask `ToPlayer()`), 178 player type tests, 43 Player-only virtuals: 7 motion answers (#81), 31 questions `Unit` asks of a player with the non-player answer as the default, 5 named debt (`ProhibitSpellSchool` #600; `SetSheath`, `Say` #497; `Uncharm` row 24; `setFactionForRace` #601) | closed (#186) at this boundary; the debt moves with its issues |
| 14 | Unit's combat bodies are in `combat/`; `entities/Unit.cpp` keeps `CanAttackByItself` (a vehicle-control question), the random target selection (targeting), the PvP flags (entity state) and `ApplyAttackTimePercentMod` (a stat modifier) | closed (#186) |
| 15 | `Object/`, `WorldHandlers/`, `Server/`, `References/` and `MotionGenerators/` are gone (section 1 records where each file went). `data/` holds the stores and the interfaces, with the client data in `data/dbc/` and the world tables in `data/world/`; `ai/`, `social/`, `economy/` and `maps/` hold their peers, and `pvp/battleground/` and `pvp/outdoor/` pvp's; `session/` holds its core, the builders under `session/packets/` and every handler class with its origin file under `session/handlers/<domain>/`; the app layer is `app/` and the database scripts are `dbscripts/`. Every target holds its directories whole | closed (phase 7, #711-#716) |
| 16 | `AchievementMgr` is in `entities/player/achievements/` (#716); `SocialMgr` stays under `entities/player/` | closed (phase 7); `SocialMgr`'s move to `social/` is in #497 |
| 17 | 2,356 cross lines inside the domain tier have no ratchet yet | built (#179); re-keyed per includer directory, peer and header on 2026-09-29 |
| 18 | No `CheckLayout`, and no gate for `*Database.` outside persistence | built (#179) (the ratchet; sideways edges counted, not gated, since 2026-11-02); the database gate built (`CheckDatabaseCalls`, #144) |
| 19 | Thread ownership is checked at the movement kernel and at the spell seam, both by the one-world rule (`Unit::IsOwnedByThisThread`: `MapPhase::Owns` for the unit's map and, for a unit on a deck, for the map its vessel sails too): each of the six registry contexts of a `Unit` site holds the unit and checks it when built (`Unit::AssertSpellSeamOwner`), so all 11 dispatches of a `Unit` site check the unit they run for; the `Aura`, `SpellAuraHolder`, `Spell` and `SpellMgr` sites are not checked | closed (the `Unit` sites; the other sites' check is in #497) |
| 20 | `Network.OutKBuff`, `Network.OutUBuff` and `Network.TcpNodelay`, which no source file read, are gone from `mangosd.conf.dist.in`, as `Network.Threads` is. The engine sets its own socket options: the reactor and io_uring servers set `TCP_NODELAY`, the Windows IOCP server sets none (a behaviour question for the owner) | closed (#143) |
| 21 | 7 raw `rand()` draws in 5 `src/game` files, seeded by `World.cpp`'s `srand`, share one generator across the map workers | closed on 2026-09-30 by D11's named change: the 7 draws use the seeded `RNG`, and `CheckRawRand` keeps `src/game` at 0 draws. The one generator held on glibc only: the Windows UCRT keeps `rand()` state per thread, so `World.cpp:242`'s `srand` seeded the main thread and the pooled map workers drew from an unseeded stream (seed 1). The `srand` stays for glibc, where SD3's draws share its wall-clock-seeded stream; #83 removes it with SD3's draws and drops the gate's allowance to 0 |
| 22 | every layer is its own target (`data`, `domain`, `session`, `scripts`, `world`, below them `motion`, `proto`, `persistence` and `shared`), and the linker checks each boundary | closed (phase 5) |
| 23 | `game` and `mangosscript` (now `scripts_legacy`) linked each other | closed: the core calls the scripts through the hook interface (#83), `world` does not link `scripts_legacy` (a `src/tests/CMakeLists.txt` guard), and `mangosd` links it and installs its hooks |
| 24 | `Unit`: two downcasts of `this` to the player, closed by the successor the next column names. They are the two accessors, `GetCharmerOrOwnerPlayerOrPlayerItself` and its const twin (`Unit.cpp:1684`, `:1700`), which stay as counted downcasts, the checked `ToPlayer()`: their 53 callers ask one question, "which player gets credit or control for this unit", and its answer becomes a fact on the charm and ownership model. The spell-mod owner is closed: spell computations read the player's spell modifiers through `Unit::GetSpellMods`, the getter of the holder in `spells/SpellModMgr`, and `GetSpellModOwner` is gone. | moved to #497 (phase 7): the charm and ownership model's own peer (`social/` or `entities/creature/`) |
| 25 | **Session handlers.** Before the first handler moved, `WorldSession` declared 418 `Handle*` members (589 methods) and the opcode table bound 372 of them through a pointer to a `WorldSession` member, from 36 files: 34 in `WorldHandlers/`, `BattleGround/BattleGroundHandler.cpp` and `Server/WorldSession.cpp`. **The target:** `session/handlers/<domain>/`, one stateless class per origin file in the domain's directory (combat's, made from two files, and pvp's, the class of both the arena team and the battleground files, two exceptions, and the miscellaneous handlers a third, split by topic into their domains' classes) with static entry points, each `static void HandleX(WorldSession& session, WorldPacket& packet)`; the table stores `void (*)(WorldSession&, WorldPacket&)`, the address of the named template `OpcodeThunk<&Class::HandleX>`; status and processing stay table metadata. **Who owns what:** the table and its thunks are code: they own nothing and live as long as the program. The session registry `World` holds (`session/SessionRegistry`) owns every client session and deletes it only on the world thread, in `SessionRegistry::Update` (`SessionRegistry.cpp:417`, and `:124`, `:144` in `List` at its top) or at shutdown (`SessionRegistry.cpp:54`, `:59`), never during a handler call; a session owns its player. A handler borrows the session by reference for one call, on the world thread or on the map worker that owns the player's map (section 5), and keeps nothing: no data member, no static variable but a prepared statement's cached id (`static SqlStatementID`), no session or player pointer in anything that outlives the call. The player pointer is taken fresh after any call that can log out; the two such calls are `LogoutPlayer` (the logout request, `WorldSession::HandleLogoutRequestOpcode`) and `PlayerRegistry::Kick` (`PlayerRegistry.cpp:79`, reached from account deletion). Work that finishes later captures ids and values only, never a session or player pointer, and finds what it needs again when it runs by those ids, or by ids a query keyed on them returns: the requester by its account id and session id through `WorldSession::FindRequesterSession` (`CharacterHandler.cpp:89-98`; the petition query's continuation makes the same check inline) or, with the guid checked too, `WorldSession::FindRequesterPlayer` (`:119`), which drop the answer when a reconnect has replaced the session (`SessionRegistry.cpp:132-146`), and any other player by guid through the player registry, a charter's owner by the owner guid the decline's query reads. | the table seam (no handler moves), done; then combat (`CombatHandlers`: the five handlers and `SendAttackStop`, WorldSession 589 -> 583), done; then economy's vendor file (`VendorHandlers`: the eight vendor and bank handlers, `SendListInventory` and `CheckBanker` staying on `WorldSession` in the origin file, WorldSession 555 -> 547), done; then pvp's arena team file (`PvpHandlers`: the eleven arena team handlers, `SendArenaTeamCommandResult` and `SendNotInArenaTeamPacket` staying on `WorldSession` in the origin file, WorldSession 547 -> 536), done; then pvp's battleground file into the same class (`PvpHandlers`: the sixteen battleground handlers, `SendBattlegGroundList` staying on `WorldSession` in the origin file, WorldSession 536 -> 520), done, and with it pvp; then economy's loot file (`LootHandlers`: the five loot handlers, `DoLootRelease` staying on `WorldSession` in the origin file, WorldSession 520 -> 515), done; then economy's auction file (`AuctionHandlers`: the eight auction house handlers, `GetCheckedAuctionHouseForAuctioneer` and `SendAuctionCancelledToBidderMail` as its private statics, the six auction senders staying on `WorldSession` in the origin file, `SendAuctionCommandResult` and `SendAuctionRemovedNotification` among them as packet senders whose callers all moved, WorldSession 515 -> 505), done; then economy's trade file (`TradeHandlers`: the ten trade handlers, `moveItems` as its private static, `SendTradeStatus`, `SendUpdateTrade` and `SendCancelTrade` staying on `WorldSession` in the origin file as packet senders that code outside the file also calls, the class `Player`'s friend for the six writes of the player's trade data, which has no setter, WorldSession 505 -> 494), done; then entities' skill file (`SkillHandlers`: the four talent and skill handlers, no member staying on `WorldSession`, the origin file deleted, WorldSession 494 -> 490), done; then entities' enchant file (`EnchantHandlers`: the three wrap, socket and temporary enchantment handlers, `SendEnchantmentLog` and `SendItemEnchantTimeUpdate` staying on `WorldSession` in the origin file as packet senders that code outside the file calls, WorldSession 490 -> 487), done; then entities' pet file, its command half (`PetHandlers`: the five pet command handlers, the name query, rename, abandon, talent and critter handlers and the two pet name senders staying on `WorldSession` in the origin file, WorldSession 487 -> 482), done; then entities' pet file, its second half into the same class (`PetHandlers`: the name query, rename, abandon, the two pet talent handlers and the critter dismissal, `SendPetNameQuery` and `SendPetNameInvalid` staying on `WorldSession` in the origin file as packet senders whose callers all moved, WorldSession 482 -> 476), done, and with it the pet file; then social's LFG file (`LfgHandlers`: the nine Dungeon Finder handlers, the twelve Dungeon Finder senders staying on `WorldSession` in the origin file as packet senders, ten of them called by the LFG manager and `SendLfgPlayerLockInfo` and `SendLfgPartyLockInfo` by the class alone, WorldSession 476 -> 467), done; then social's contact list file (`ContactHandlers`: the six contact list handlers, `CompleteAddFriend` and `CompleteAddIgnore` as its private statics, no member staying on `WorldSession`, the origin file deleted, WorldSession 467 -> 459), done; then social's GM ticket file (`TicketHandlers`: the seven ticket handlers, the two ticket senders `SendGMTicketGetTicket` and `SendGMTicketStatusUpdate` staying on `WorldSession` in the origin file as packet senders, both also called by the ticket manager, WorldSession 459 -> 452), done; then social's petition file, its signing, offer and turn-in half (`PetitionHandlers`: the show-signatures, sign, offer and turn-in handlers, their five continuations as its private statics and `QueuePetitionSignHolder` and `PetitionSignOutcome`, which the petition tests drive, as its public statics, the file-local slot enums and holder queue moving with them, the charter purchase, rename, decline, query and list request handlers, `SendPetitionShowList`, `SendPetitionQueryOpcode` and `SendPetitionQueryCallback` staying on `WorldSession` in the origin file, WorldSession 452 -> 441), done; then social's petition file, its second half into the same class (`PetitionHandlers`: the charter purchase, query, rename, decline and list request handlers, `QueuePetitionBuyRead`, which the petition tests drive, as a public static and the purchase, rename and decline continuations as private statics, `SendPetitionShowList` staying on `WorldSession` in the origin file as a packet sender the petitioner's gossip also calls, and `SendPetitionQueryOpcode` with its callback `SendPetitionQueryCallback` staying as the query the removal of a character's charter signatures (`Player::RemovePetitionsAndSigns`) also calls, WorldSession 441 -> 432), done, and with it the petition file; then social's chat channel file (`ChannelHandlers`: the seventeen chat channel handlers, no member staying on `WorldSession`, the origin file deleted, WorldSession 432 -> 415), done; then social's voice chat file (`VoiceChatHandlers`: the three voice chat handlers, no member staying on `WorldSession`, the origin file deleted, WorldSession 415 -> 412), done; then the connection's warden file (`WardenHandlers`: the Warden data drain, no member staying on `WorldSession`, the origin file deleted, WorldSession 412 -> 411), done; then entities' taxi file (`TaxiHandlers`: the five flight master handlers, the five taxi senders staying on `WorldSession` in the origin file as packet senders, `SendTaxiStatus` called by the class alone and `SendTaxiMenu`, `SendDoFlight`, `SendLearnNewTaxiNode` and `SendActivateTaxiReply` also by the flight master's gossip and the player's flight, WorldSession 411 -> 406), done; then social's chat file (`ChatHandlers`: the five chat handlers, `processChatmessageFurtherAfterSecurityChecks` as its private static and the text emote's builder moving with them, `SendPlayerNotFoundNotice` and `SendWrongFactionNotice` staying on `WorldSession` in the origin file as packet senders whose callers all moved, WorldSession 406 -> 400), done; then entities' query file (`QueryHandlers`: the ten query handlers, the name query's three senders and `SendQueryTimeResponse` staying on `WorldSession` in the origin file as packet senders, the last also called by the ticket handlers, WorldSession 400 -> 390), done; then entities' item file (`ItemHandlers`: the ten inventory and reforge handlers, `SendItemDb2Reply`, `SendItemSparseDb2Reply` and `SendReforgeResult` staying on `WorldSession` in the origin file as packet senders, the first two also called by the hotfix request, WorldSession 390 -> 380), done; then social's mail file (`MailHandlers`: the nine mail handlers, `MailSendRequest` and `QueueSendMailboxCountRead`, which the mail tests use, as public members and `CheckMailBox`, the send's continuation and `ProcessSendMail` as private statics, no member staying on `WorldSession`, the origin file deleted, WorldSession 380 -> 367), done; then entities' NPC file (`NpcHandlers`: the twelve NPC service handlers, `CheckStableMaster` as its private static and the stable's result codes moving with them, the NPC senders staying on `WorldSession` in the origin file as packet senders, most of them also called by the gossip, the chat commands or the scripts, WorldSession 367 -> 354), done; then entities' quest file (`QuestHandlers`: the thirteen quest handlers, `CanInteractWithQuestGiver` as its private static, `getDialogStatus` staying on `WorldSession` in the origin file, which the player's quest giver updates also call, WorldSession 354 -> 340), done; then social's calendar file (`CalendarHandlers`: the sixteen calendar handlers, `CalendarInviteRequest`, `ResolveCalendarInvitee` and `QueueCalendarInviteIgnoreRead`, which the calendar tests use, as public members and the invite's continuation and `FinishCalendarEventInvite` as private statics, `CalendarMgr`'s senders staying in the origin file, no member staying on `WorldSession`, WorldSession 340 -> 320), done; then entities' character file (`CharacterHandlers`: the eleven character screen and character handlers, `CharCreateRequest` and the three staging statics, which the character tests use, as public members and the create checks and the five continuations as private statics, the login, `HandlePlayerLoginOpcode` and `HandlePlayerLogin`, staying on `WorldSession` in the origin file with the logout, since it sets the session's loading state and seats the player it creates, and `FindRequesterSession`, `FindRequesterPlayer` and the list's sender `HandleCharEnum` staying with it, WorldSession 320 -> 302), done; then entities' character customize file (`CharacterCustomizeHandlers`: the ten customization and client-settings handlers, `CharCustomizeRequest` and `QueueCharCustomizeReads`, which the character tests use, as public members and the rename's and the customize's continuations as private statics, no member staying on `WorldSession`, the origin file deleted, WorldSession 302 -> 289), done; then social's group file (`GroupHandlers`: the twenty-five group handlers, the role change's builder moving with them, `SendPartyResult` and `SendGroupInvite` staying on `WorldSession` in the origin file as packet senders, and `BuildPartyMemberStatsChangedPacket` with them until the group's notices took it to `session/packets/social/` (WorldSession 152 -> 151), WorldSession 289 -> 264), done; then social's guild file (`GuildHandlers`: the thirty-five guild and guild bank handlers, `SendGuildCommandResult` and `SendSaveGuildEmblem` staying on `WorldSession` in the origin file as packet senders, the first also called by the guild charter's turn-in, WorldSession 264 -> 229), done; then the misc files, split by topic: maps' class (`MapHandlers`: the zone change, the area trigger and the world teleport of `MiscHandler.cpp`, and the instance reset and the dungeon and raid difficulty of `MiscHandlerInstance.cpp`, which is deleted, WorldSession 229 -> 223), done; then entities' death class (`DeathHandlers`: the five death and resurrection handlers of `MiscHandler.cpp`, WorldSession 223 -> 218), done; then entities' player class (`PlayerHandlers`: the fourteen handlers of `MiscHandler.cpp` about the player's own settings and the players it inspects, `SendLoadCUFProfiles` staying on `WorldSession` as the profiles' sender, WorldSession 218 -> 204), done; then the pet information request of `MiscHandler.cpp` into entities' pet class (`PetHandlers`, its body empty, WorldSession 204 -> 203), done; then the failed object update of `MiscHandler.cpp` into entities' query class (`QueryHandlers`, answered with the object's create block again, WorldSession 203 -> 202), done; then social's who class (`WhoHandlers`: the who list and the whois of `MiscHandler.cpp`, the whois continuation its private static, WorldSession 202 -> 199), done; then the bug report and the spam complaint of `MiscHandler.cpp` into social's ticket class (`TicketHandlers`, WorldSession 199 -> 197), done; then the PvP flag's toggle of `MiscHandler.cpp` into pvp's class (`PvpHandlers`, WorldSession 197 -> 196), done; then connection's client class (`ClientHandlers`: the account data, realm split, UI time, hotfix and taxi benchmark handlers of `MiscHandler.cpp`, `SendItemDb2Reply` and `SendItemSparseDb2Reply` staying on `WorldSession` as the hotfix's senders, WorldSession 196 -> 189), done; then the rest of `MiscHandler.cpp`, which is deleted, staying on `WorldSession`: the logout request and cancel and the time-sync reply into `WorldSession.cpp` (now `session/WorldSession.cpp`) beside the ping and the keep-alive, as the session's own, `SendLoadCUFProfiles` beside the account data times, and the skipped move time into `MovementHandler.cpp` with the movement handlers, done; then spells' file (`SpellHandlers`, new `session/handlers/spells/`: the fifteen item use, game object use, cast, cancel, totem, self-resurrection, spell click and mirror image handlers, the wrapped item's staging static public, which the item tests drive, and its continuation private, no member staying on `WorldSession`, the origin file deleted, WorldSession 189 -> 172), done; then entities' movement file (`MovementHandlers`: the nine movement handlers, the mover relocation public, which the harness drives, the movement status check private, `CountAck` public on `WorldSession` beside the ack totals, the far teleport's landing staying on `WorldSession` in `WorldSession.cpp`, which the session itself calls, the origin file deleted, WorldSession 172 -> 161), done; then entities' vehicle file (`VehicleHandlers`: the eight vehicle handlers, no member staying on `WorldSession`, the origin file deleted, WorldSession 161 -> 153), done; every opcode handler outside the login's `CharacterHandler.cpp` is a handler class's static, and #121 closed at this end state on 2026-10-31; the store moves took `ObjectMgr`'s remaining tables in phase 7 (row 5) |

## 9. Rules for code from here on

The layers above are finished. These rules keep them that way while the content and the class campaigns change
the code; each one is applied to the code a PR touches, never as a sweep of its own.

- **No new globals.** The 78 `s<Name>` singletons stay as they are. A new manager or store belongs to the object
  that uses it, or is handed to it.
- **`ObjectMgr` is the data entry point, and it does not grow.** Its method count only goes down (the
  `object_mgr_methods` ratchet). A new world table gets its own store in `data/`.
- **`Player` and `Unit` grow only through their managers.** New player or unit features go into a class the
  object owns, as the talents, inventory, currencies, reputation, honor, pets, runes, glyphs, quest status,
  cooldowns and spell modifiers already do (`TalentMgr`, `InventoryMgr`, `SpellModMgr` and the rest), never into
  new members on `Player` or `Unit`. Their method ratchets only go down, and a class campaign moves what it touches.
- **Ownership.** New and changed code holds what it owns by value or in a `std::unique_ptr`, and refers to another
  world object by its guid, looked up when it is used, never by a pointer kept across updates.
- **Class spell code is grouped by class, one directory each.** A class's scripts live under
  `spells/classes/<class>/`, lower-case in the order and spelling of `SPELLFAMILY_`: one class-wide file (`Mage.cpp`)
  and one header (`Mage.h`) declaring `uint32 RegisterMageScripts(SpellHandlerRegistry&)`, which
  `SpellHandlerRegistry::Game()` calls after the generic handlers, and one file per mechanic (a talent, or a baseline
  spell, with the auras, buffs and procs that exist only for it) in the spec folder the client's data names
  (`arcane/`, `fire/`, `frost/`): a talent's talent tree, a baseline spell's skill line. `src/game/CMakeLists.txt`
  lists a class's mechanic files at configure time and the class-wide file registers each of them, so a new one needs
  no line anywhere else. A script is a free function in an anonymous namespace, registered by spell id on one of the
  named hooks of `spells/SpellScriptHooks.h`; it includes neither `entities/player/` nor `spells/auras/`, asks the
  holder through `AuraHandle` and the player through `Unit`'s virtuals, and keeps per-aura state in the holder's
  script word. A behaviour is placed by one rule, in this order: client data, an engine mechanic, a shared engine
  helper beside its mechanic (`combat/`, `spells/`), a class script; code is never copied between classes. Each class
  campaign starts by moving its class's registry rows there, then its arms of the engine's family switches; a legacy
  site of `spells/handlers/SpellHandlerRegistry.h` is deleted with its last row and its default, and ctest
  `class_logic` (`src/tests/tools/class_logic.py`) ratchets the legacy sites, rows, family switches and class literals
  in engine files down; it also counts each class family's `case SPELLFAMILY_<CLASS>` arms outside
  `spells/classes/` (`arms_<class>`), and a class campaign is finished when its counter reads 0. `spells/handlers/`
  keeps the hook-type files for spells that belong to no class: items, creatures and quests, whose rows move in the
  content campaigns.
- **A class's tests and scenarios mirror its scripts.** `src/tests/spells/<class>/<spec>/<Class><Mechanic>Test.cpp`
  tests the mechanic file `spells/classes/<class>/<spec>/<Mechanic>.cpp`, and
  `src/game/Harness/scenarios/<class>/<spec>/Scenarios<Class><Mechanic>.cpp` holds its scenarios: one file each per
  mechanic, the class prefix kept so test and topic names stay unique across classes. A class spell with no mechanic
  file is placed by the same client data and named after the spell; tests and scenarios of the class-wide file or of
  the engine's handling of the class sit in the class folder. Helpers shared by a class's files live once, in
  `<Class>TestHelpers.h` and `<Class>ScenarioHelpers.h` in the class folder; the harness fixtures every class uses
  (`StagedCasterScenario.h` and the like) stay in `Harness/`. CMake finds the files by name, so a new one edits no
  list, and configure stops on a class test or scenario file left at the old flat place.
- **The client's files are the source of truth for the data the client reads.** A value the 4.3.4 client takes
  from its own DBC or DB2 files comes from those files on the server too. The world database holds only what the
  client does not have: server-only fields, records the client lacks, and, for the five item DB2 tables the client
  can be told about, overrides that `hotfix_data` lists. Items move first; each other table follows in a PR of its
  own.
- **The domain peers may include each other.** The layout gate counts those includes by layer pair and does not
  gate them (section 4); the layer rules and the two seams stay gated. Coupling between peers is reduced where code
  is changed.
- **The rest of #497's architecture list waits for the code it concerns:** the bare-name includes, `entities/` by
  kind, the move of `SocialMgr`, the `ObjectMgr` facade, `Unit` in parts and the domain's `WorldPacket` hand-offs
  are each fixed by the content PR that changes that code.

## Appendix: how each number was measured

From the repository root, with Python 3 and Git Bash. `layers.py` is the script below. Its `RULES` table is
section 1's directory table, written as code: `AuctionHouseBot/` is app (kept, section 7).

- Where the files went (section 1): `git diff -M50% --name-status 971010a00 <the wave's last merge> -- src/game`,
  each renamed file of a dissolved directory counted by its new directory (971010a00 is master before #711).
- The edge tables: `python layers.py src against` (305, with the headers and the includers),
  `python layers.py src sideways` (2,357) and `python layers.py src edges` (every layer pair).
- Packets and the database: `python layers.py src packets` (404 by layer and directory) and `python layers.py src db`
  (1,006). For game `.cpp` only:
  `grep -rhoE '\b(Character|World|Login)Database\.' --include=*.cpp src/game | wc -l` (994), with `-l` for the files
  (127).
- Proto: `python layers.py src edges | grep -E '^(proto|session +-> proto|motion +-> proto)'` (proto -> proto and
  foundation only; session 116; motion 23), split by
  `grep -hE '#\s*include\s*"(wire/[A-Za-z]+\.h|WorldPacket\.h|Opcodes\.h)"' src/motion/* | wc -l` (8) and the
  same over `src/motion/movement/*` (15).
- The manager audit, per manager `M`:
  `cat M.h M.cpp | grep -v '^\s*//' | grep -oE 'SMSG_[A-Z_]+' | sort -u` (opcodes built) and
  `cat M.h M.cpp | grep -cE '\b(Character|World|Login)Database\.'` (database lines).
- Method counts:
  `python src/tests/tools/method_count.py --class <C> --header <C.h> --all` for Player (`entities/player/Player.h`),
  Unit (`entities/Unit.h`), WorldSession (`session/WorldSession.h`) and ObjectMgr (`data/world/ObjectMgr.h`).
- Unit's families:
  `python src/tests/tools/method_count.py --class Unit --header src/game/entities/Unit.h --all --list | python layers.py src unit`.
- The player-only leaks, with
  `F="src/game/entities/Unit*.cpp src/game/combat/Unit*.cpp src/game/spells/auras/Unit*.cpp src/game/spells/pipeline/Unit*.cpp"`:
  `grep -ohE '\(\s*Player\s*\*\s*\)\s*this|static_cast<\s*Player\s*\*\s*>\s*\(\s*this' $F | wc -l` (3) and
  `grep -ohE 'GetTypeId\(\)\s*[!=]=\s*TYPEID_PLAYER' $F | wc -l` (194).
  The Player-only virtuals are the `virtual` lines of the `--all --list` output whose name is declared again in
  `Player.h` and in none of `Creature.h`, `Pet.h`, `Totem.h`, `TemporarySummon.h` or `Vehicle.h`, where only a
  unit's declaration counts: `Vehicle.h`'s `GetTransport` is `TransportInfo`'s (45 of 74).
- Creature cooldowns: `grep -nE '^\w.*Creature::\w+\(' src/game/entities/CreatureSpellCooldown.cpp` (6).
- The threads (section 5): the tick's order is `World::Update` (`app/World.cpp:976`, the `TickGuard::Scope` at the top of its
  body) read top to bottom; the map split is `MapManager::Update` (`maps/MapManager.cpp:307`);
  the thread starts are `grep -rnE "std::thread|StartConsoleThread|HaltDelayThread" src/mangosd src/game src/shared`
  (the map pool in `maps/MapUpdater.cpp`, the CLI reader and the watchdog in `mangosd/`, the console writer in
  `shared/Log`, one delay thread per database); the network pool's size is `net/reactor/ReactorServer.cpp:110`;
  the map-phase rows are
  `grep -E '^\s*OPCODE\(' src/game/session/OpcodeTable.cpp | grep -vE 'Handle_(ServerSide|NULL|EarlyProccess|Deprecated)\b' | grep -cE 'PROCESS_(THREADSAFE|INPLACE)'`
  (73; without the last filter, 437 bound rows);
  `grep -rl "Network\.\(OutKBuff\|OutUBuff\|TcpNodelay\)" src` finds nothing; the strict-mode proof is the
  "Check strict tick mode is armed" step of `core_linux_build.yml`. Raw generators:
  `python src/tests/tools/raw_rand.py --list` (0 draws in `src/game`, one `srand` in `World.cpp`; comments and literals
  excluded) and `grep -rnE '\brand\s*\(' src/scripts/legacy | grep -vE 'urand|irand'` (20 lines, 21 draws).
- The session handlers (section 8, row 25): `Handle*` members are the `--all --list` lines of WorldSession matching
  `\bHandle\w*\s*\(` (418); the bound handlers are
  `grep -E '^\s*OPCODE\(' src/game/session/OpcodeTable.cpp | grep -oE 'WorldSession::\w+' | grep -vE '::Handle_(ServerSide|NULL|EarlyProccess|Deprecated)$' | sort -u > bound.txt`
  (372), and the files defining them
  `grep -rlE '^\w.*\bWorldSession::\w+\s*\(' src/game --include=*.cpp | while read f; do grep -oE '^\w.*\bWorldSession::\w+\s*\(' "$f" | grep -oE 'WorldSession::\w+' | grep -qxFf bound.txt && echo "$f"; done`
  (36 before the first handler moved, 34 of them then in `WorldHandlers/`).
- The build targets (section 6): `grep -rnE "^\s*add_(library|executable)" --include=CMakeLists.txt src` and each
  target's `target_link_libraries`; which target builds which file is the globs of
  `src/game/CMakeLists.txt` and `src/scripts/CMakeLists.txt`; the size of `src/game` is
  `find src/game -name '*.cpp' -o -name '*.h' | xargs cat | wc -l` (399,004). Lines per target layer:
  `python layers.py src files`, summing `wc -l` per file by layer.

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
 (r'^scripts/|^game/(ChatCommands|dbscripts)/', 'scripts'),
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
        byfile = {'UnitAura': 'auras', 'UnitAuraProcHandler': 'auras', 'UnitSpellBonus': 'spell casting',
                  'UnitDynObject': 'spell casting', 'UnitSpeed': 'movement', 'UnitPower': 'stats and power',
                  'UnitStatModifier': 'stats and power', 'StatSystem': 'stats and power', 'UnitVisibility': 'visibility',
                  **{x: 'combat' for x in ('UnitCombat', 'UnitDamage', 'UnitMeleeDamage', 'UnitThreat', 'UnitHostility', 'UnitDiminishing')}}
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
