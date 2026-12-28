# The social peer (`social/`)

The social peer: the groups (`Group`, with `GroupInstance.cpp`, `GroupMemberState.cpp` and the group references), the arena teams, the guilds with their banks and ranks (`Guild`, `GuildBank.cpp`, `GuildRank.cpp`, `GuildMgr`), the calendar, the GM tickets, the chat channels (`Channel`, `ChannelMgr`), the mail (`Mail`, `MassMailMgr`) and the dungeon finder (`LFGMgr` and its `LFG*` logic headers), with the notices each tells clients through (`*Notices`). Each topic has its folder:

| Directory | Topic |
|---|---|
| `arena/` | the arena teams |
| `calendar/` | the calendar |
| `channels/` | the chat channels |
| `friends/` | the friend and ignore lists of the online characters (`SocialMgr`); one character's list is `entities/player/social/SocialList` |
| `groups/` | the groups, their instances and member state |
| `guilds/` | the guilds, their banks and ranks |
| `lfg/` | the dungeon finder |
| `mail/` | the mail |
| `tickets/` | the GM tickets |

The registries of live objects are built and installed by the world as the session registry is:

| File | Holds |
|---|---|
| `GroupRegistry` | the world's groups by id, loaded from the character database at startup (`Load`, after `PackIds` renumbered their ids before the guid generators were seeded) and listed as they are formed or disbanded; disbands a party that has had no member online for five minutes (`Update`); reached through `sGroupRegistry`, which asserts when no registry is installed |
| `ArenaTeamRegistry` | the world's arena teams by id, loaded at startup (`Load`) and listed as they are created or disbanded, found by id, name or captain, and walked whole (`All`) by the weekly reset and a team's rank; reached through `sArenaTeamRegistry` |

The domain reaches them through the class headers it already includes: `groups/Group.h` includes `GroupRegistry.h` and `arena/ArenaTeam.h` includes `ArenaTeamRegistry.h`. A test that touches a group or a team installs its own registry (`src/tests/support/InstalledGroupRegistry.h`, `src/tests/support/InstalledArenaTeamRegistry.h`).
