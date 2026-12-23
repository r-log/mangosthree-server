# What the spell pipeline looks up by spell id (`spells/data/tables/`)

One header and one source per area; a lookup is a free function over a table sorted by spell id (`SortedBySpellId` checks it at compile time). A new row goes to the area whose question it answers; a header names only what its own declarations need, and an includer includes the areas whose functions it calls. `TableSupport.h` holds the row helpers the sources share and is included by no one else.

| Area | The question the lookups answer |
|---|---|
| `TargetingTables` | whom a spell reaches and how many: most targets, radius rules, taxi flyers, viewer displays, aura target limits, required area, chain jumps |
| `AuraRuleTables` | what an aura does when made and while held: charges, max stack, diminishing returns, holder aura state, duration limits, exclusive resistance sums, immunity masks |
| `DamageTables` | how damage lands: what breaks an aura, threshold damage, split damage cap, critical block, avoidance, damage done bonus, the shield spent first, saves from death |
| `HealTables` | how a heal is counted: done bonus, damage class of the heal rule, taken percent, Penance and Holy Shock spell pairs |
| `ProcTables` | what starts procs and what a proc casts for the rank of its aura |
| `CastRuleTables` | how a cast is read: overload copies, interrupt, the run speed marker |
| `SummonPetTables` | summons and pets: which summons assist or come first, pet passives, demon autocast, pet bar charms |
| `StackingTables` | which auras stack: spell specifics and stacking rules of each class, warrior stances, raid stat buffs, banes and curses |
| `PositivityTables` | which effects and auras count as positive or negative whatever their data says |
| `MovementTables` | how a jump or a charge moves |
| `ClassSpellTables` | one class spell or one item rule that fits no other area: Starfall, Disengage, Wyvern Sting, Blazing Speed, haste lockouts, Titan Grip, Threat of Thassarian, zero dispel |

The tests of each area are in `src/tests/game/spells/data/tables/<Area>TablesTest.cpp`; `SpellMgrTablesTest.cpp` holds the tests of the lookups `SpellMgr.h` owns.
