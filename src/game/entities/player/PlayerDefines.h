/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

#ifndef MANGOS_H_PLAYERDEFINES
#define MANGOS_H_PLAYERDEFINES

#include <cstddef>
#include <ctime>
#include <map>
#include <unordered_map>
#include "Platform/Define.h"
#include "data/PlayerCreateInfo.h"

class Player;

#define PLAYER_MAX_SKILLS           128

#define PLAYER_MAX_DAILY_QUESTS     25

#define PLAYER_EXPLORED_ZONES_SIZE  156

enum PlayerFlags
{
    PLAYER_FLAGS_NONE                   = 0x00000000,
    PLAYER_FLAGS_GROUP_LEADER           = 0x00000001,
    PLAYER_FLAGS_AFK                    = 0x00000002,
    PLAYER_FLAGS_DND                    = 0x00000004,
    PLAYER_FLAGS_GM                     = 0x00000008,
    PLAYER_FLAGS_GHOST                  = 0x00000010,
    PLAYER_FLAGS_RESTING                = 0x00000020,
    PLAYER_FLAGS_SANCTUARY              = 0x00000040,
    PLAYER_FLAGS_UNK8                   = 0x00000080,       // pre-3.0.3 PLAYER_FLAGS_FFA_PVP flag for FFA PVP state
    PLAYER_FLAGS_CONTESTED_PVP          = 0x00000100,       // Player has been involved in a PvP combat and will be attacked by contested guards
    PLAYER_FLAGS_IN_PVP                 = 0x00000200,
    PLAYER_FLAGS_HIDE_HELM              = 0x00000400,
    PLAYER_FLAGS_HIDE_CLOAK             = 0x00000800,
    PLAYER_FLAGS_PARTIAL_PLAY_TIME      = 0x00001000,       // played long time
    PLAYER_FLAGS_NO_PLAY_TIME           = 0x00002000,       // played too long time
    PLAYER_FLAGS_IS_OUT_OF_BOUNDS       = 0x00004000,       // Lua_IsOutOfBounds
    PLAYER_FLAGS_DEVELOPER              = 0x00008000,       // <Dev> chat tag, name prefix
    PLAYER_FLAGS_ENABLE_LOW_LEVEL_RAID  = 0x00010000,       // triggers lua event EVENT_ENABLE_LOW_LEVEL_RAID
    PLAYER_FLAGS_TAXI_BENCHMARK         = 0x00020000,       // taxi benchmark mode (on/off) (2.0.1)
    PLAYER_FLAGS_PVP_TIMER              = 0x00040000,       // 3.0.2, pvp timer active (after you disable pvp manually)
    PLAYER_FLAGS_COMMENTATOR            = 0x00080000,
    PLAYER_FLAGS_UNK21                  = 0x00100000,
    PLAYER_FLAGS_UNK22                  = 0x00200000,
    PLAYER_FLAGS_COMMENTATOR_UBER       = 0x00400000,       // something like COMMENTATOR_CAN_USE_INSTANCE_COMMAND
    PLAYER_FLAGS_UNK24                  = 0x00800000,       // EVENT_SPELL_UPDATE_USABLE and EVENT_UPDATE_SHAPESHIFT_USABLE, disabled all abilitys on tab except autoattack
    PLAYER_FLAGS_UNK25                  = 0x01000000,       // EVENT_SPELL_UPDATE_USABLE and EVENT_UPDATE_SHAPESHIFT_USABLE, disabled all melee ability on tab include autoattack
    PLAYER_FLAGS_XP_USER_DISABLED       = 0x02000000,
    PLAYER_FLAGS_UNK27                  = 0x04000000,
    PLAYER_FLAGS_AUTO_DECLINE_GUILDS    = 0x08000000,       // Automatically declines guild invites
    PLAYER_FLAGS_GUILD_LEVELING_ENABLED = 0x10000000,       // Lua_GetGuildLevelEnabled() - enables guild leveling related UI
    PLAYER_FLAGS_VOID_STORAGE_UNLOCKED  = 0x20000000,       // unlocks void storage
    PLAYER_FLAGS_UNK30                  = 0x40000000,
    PLAYER_FLAGS_UNK31                  = 0x80000000,
};

// Used for PLAYER__FIELD_KNOWN_TITLES field (uint64), (1<<bit_index) without (-1)
// Can't use enum for uint64 values
#define PLAYER_TITLE_DISABLED              UI64LIT(0x0000000000000000)
#define PLAYER_TITLE_NONE                  UI64LIT(0x0000000000000001)
#define PLAYER_TITLE_PRIVATE               UI64LIT(0x0000000000000002) // 1
#define PLAYER_TITLE_CORPORAL              UI64LIT(0x0000000000000004) // 2
#define PLAYER_TITLE_SERGEANT_A            UI64LIT(0x0000000000000008) // 3
#define PLAYER_TITLE_MASTER_SERGEANT       UI64LIT(0x0000000000000010) // 4
#define PLAYER_TITLE_SERGEANT_MAJOR        UI64LIT(0x0000000000000020) // 5
#define PLAYER_TITLE_KNIGHT                UI64LIT(0x0000000000000040) // 6
#define PLAYER_TITLE_KNIGHT_LIEUTENANT     UI64LIT(0x0000000000000080) // 7
#define PLAYER_TITLE_KNIGHT_CAPTAIN        UI64LIT(0x0000000000000100) // 8
#define PLAYER_TITLE_KNIGHT_CHAMPION       UI64LIT(0x0000000000000200) // 9
#define PLAYER_TITLE_LIEUTENANT_COMMANDER  UI64LIT(0x0000000000000400) // 10
#define PLAYER_TITLE_COMMANDER             UI64LIT(0x0000000000000800) // 11
#define PLAYER_TITLE_MARSHAL               UI64LIT(0x0000000000001000) // 12
#define PLAYER_TITLE_FIELD_MARSHAL         UI64LIT(0x0000000000002000) // 13
#define PLAYER_TITLE_GRAND_MARSHAL         UI64LIT(0x0000000000004000) // 14
#define PLAYER_TITLE_SCOUT                 UI64LIT(0x0000000000008000) // 15
#define PLAYER_TITLE_GRUNT                 UI64LIT(0x0000000000010000) // 16
#define PLAYER_TITLE_SERGEANT_H            UI64LIT(0x0000000000020000) // 17
#define PLAYER_TITLE_SENIOR_SERGEANT       UI64LIT(0x0000000000040000) // 18
#define PLAYER_TITLE_FIRST_SERGEANT        UI64LIT(0x0000000000080000) // 19
#define PLAYER_TITLE_STONE_GUARD           UI64LIT(0x0000000000100000) // 20
#define PLAYER_TITLE_BLOOD_GUARD           UI64LIT(0x0000000000200000) // 21
#define PLAYER_TITLE_LEGIONNAIRE           UI64LIT(0x0000000000400000) // 22
#define PLAYER_TITLE_CENTURION             UI64LIT(0x0000000000800000) // 23
#define PLAYER_TITLE_CHAMPION              UI64LIT(0x0000000001000000) // 24
#define PLAYER_TITLE_LIEUTENANT_GENERAL    UI64LIT(0x0000000002000000) // 25
#define PLAYER_TITLE_GENERAL               UI64LIT(0x0000000004000000) // 26
#define PLAYER_TITLE_WARLORD               UI64LIT(0x0000000008000000) // 27
#define PLAYER_TITLE_HIGH_WARLORD          UI64LIT(0x0000000010000000) // 28
#define PLAYER_TITLE_GLADIATOR             UI64LIT(0x0000000020000000) // 29
#define PLAYER_TITLE_DUELIST               UI64LIT(0x0000000040000000) // 30
#define PLAYER_TITLE_RIVAL                 UI64LIT(0x0000000080000000) // 31
#define PLAYER_TITLE_CHALLENGER            UI64LIT(0x0000000100000000) // 32
#define PLAYER_TITLE_SCARAB_LORD           UI64LIT(0x0000000200000000) // 33
#define PLAYER_TITLE_CONQUEROR             UI64LIT(0x0000000400000000) // 34
#define PLAYER_TITLE_JUSTICAR              UI64LIT(0x0000000800000000) // 35
#define PLAYER_TITLE_CHAMPION_OF_THE_NAARU UI64LIT(0x0000001000000000) // 36
#define PLAYER_TITLE_MERCILESS_GLADIATOR   UI64LIT(0x0000002000000000) // 37
#define PLAYER_TITLE_OF_THE_SHATTERED_SUN  UI64LIT(0x0000004000000000) // 38
#define PLAYER_TITLE_HAND_OF_ADAL          UI64LIT(0x0000008000000000) // 39
#define PLAYER_TITLE_VENGEFUL_GLADIATOR    UI64LIT(0x0000010000000000) // 40

#define KNOWN_TITLES_SIZE       4

#define MAX_TITLE_INDEX         (KNOWN_TITLES_SIZE*64)      // 3 uint64 fields

// used in (PLAYER_FIELD_BYTES, 0) byte values
enum PlayerFieldByteFlags
{
    PLAYER_FIELD_BYTE_TRACK_STEALTHED   = 0x02, // Track stealthed units
    PLAYER_FIELD_BYTE_RELEASE_TIMER     = 0x08, // Display time till auto release spirit
    PLAYER_FIELD_BYTE_NO_RELEASE_WINDOW = 0x10  // Display no "release spirit" window at all
};

// used in byte (PLAYER_FIELD_BYTES2,3) values
enum PlayerFieldByte2Flags
{
    PLAYER_FIELD_BYTE2_NONE              = 0x00, // No flags
    PLAYER_FIELD_BYTE2_DETECT_AMORE_0    = 0x02, // SPELL_AURA_DETECT_AMORE, not used as value and maybe not related to, but used in code as base for mask apply
    PLAYER_FIELD_BYTE2_DETECT_AMORE_1    = 0x04, // SPELL_AURA_DETECT_AMORE value 1
    PLAYER_FIELD_BYTE2_DETECT_AMORE_2    = 0x08, // SPELL_AURA_DETECT_AMORE value 2
    PLAYER_FIELD_BYTE2_DETECT_AMORE_3    = 0x10, // SPELL_AURA_DETECT_AMORE value 3
    PLAYER_FIELD_BYTE2_STEALTH           = 0x20, // Stealth mode
    PLAYER_FIELD_BYTE2_INVISIBILITY_GLOW = 0x40  // Invisibility glow effect
};

// 2^n values for player extra flags
enum PlayerExtraFlags
{
    // GM abilities
    PLAYER_EXTRA_GM_ON              = 0x0001, // GM mode on
    PLAYER_EXTRA_GM_ACCEPT_TICKETS  = 0x0002, // GM accepts tickets
    PLAYER_EXTRA_ACCEPT_WHISPERS    = 0x0004, // Accept whispers
    PLAYER_EXTRA_TAXICHEAT          = 0x0008, // Taxi cheat mode
    PLAYER_EXTRA_GM_INVISIBLE       = 0x0010, // GM invisible mode
    PLAYER_EXTRA_GM_CHAT            = 0x0020, // Show GM badge in chat messages
    PLAYER_EXTRA_AUCTION_NEUTRAL    = 0x0040, // Neutral auction access
    PLAYER_EXTRA_AUCTION_ENEMY      = 0x0080, // Enemy auction access, overwrites PLAYER_EXTRA_AUCTION_NEUTRAL

    // Other states
    PLAYER_EXTRA_PVP_DEATH          = 0x0100  // Store PvP death status until corpse creation
};

// 2^n values for at login flags
enum AtLoginFlags
{
    AT_LOGIN_NONE                 = 0x00,
    AT_LOGIN_RENAME               = 0x01,
    AT_LOGIN_RESET_SPELLS         = 0x02,
    AT_LOGIN_RESET_TALENTS        = 0x04,
    AT_LOGIN_CUSTOMIZE            = 0x08,
    AT_LOGIN_RESET_PET_TALENTS    = 0x10,
    AT_LOGIN_FIRST                = 0x20,
};

// Played time indices
enum PlayedTimeIndex
{
    PLAYED_TIME_TOTAL           = 0, // Total played time
    PLAYED_TIME_LEVEL           = 1  // Played time at current level
};

#define MAX_PLAYED_TIME_INDEX   2

// Delayed operations for players
enum PlayerDelayedOperations
{
    DELAYED_SAVE_PLAYER         = 0x01,
    DELAYED_RESURRECT_PLAYER    = 0x02,
    DELAYED_SPELL_CAST_DESERTER = 0x04,
    DELAYED_BG_MOUNT_RESTORE    = 0x08,                     ///< Flag to restore mount state after teleport from BG
    DELAYED_BG_TAXI_RESTORE     = 0x10,                     ///< Flag to restore taxi state after teleport from BG
    DELAYED_END
};

// Player summoning auto-decline time (in seconds)
#define MAX_PLAYER_SUMMON_DELAY (2*MINUTE)

#define MAX_MONEY_AMOUNT        (UI64LIT(9999999999))    // from wowpedia

/**
 * @brief Player underwater state enumeration
 *
 * 2^n internal values, they are never sent to the client.
 */
enum PlayerUnderwaterState
{
    UNDERWATER_NONE = 0x00,        ///< Not underwater
    UNDERWATER_INWATER = 0x01,     ///< In water (terrain type is water and player is afflicted by it)
    UNDERWATER_INLAVA = 0x02,      ///< In lava (terrain type is lava and player is afflicted by it)
    UNDERWATER_INSLIME = 0x04,     ///< In slime (terrain type is slime and player is afflicted by it)
    UNDERWATER_INDARKWATER = 0x08, ///< In dark water (terrain type is dark water and player is afflicted by it)

    UNDERWATER_EXIST_TIMERS = 0x10 ///< Underwater timers exist
};

enum DrunkenState
{
    DRUNKEN_SOBER               = 0,
    DRUNKEN_TIPSY               = 1,
    DRUNKEN_DRUNK               = 2,
    DRUNKEN_SMASHED             = 3
};

#define MAX_DRUNKEN             4

// Mirror timer types
enum MirrorTimerType
{
    FATIGUE_TIMER               = 0,
    BREATH_TIMER                = 1,
    FIRE_TIMER                  = 2
};

#define MAX_TIMERS              3

#define DISABLED_MIRROR_TIMER   -1

// Types of environmental damages
enum EnviromentalDamage
{
    DAMAGE_EXHAUSTED            = 0, // Exhausted damage
    DAMAGE_DROWNING             = 1, // Drowning damage
    DAMAGE_FALL                 = 2, // Fall damage
    DAMAGE_LAVA                 = 3, // Lava damage
    DAMAGE_SLIME                = 4, // Slime damage
    DAMAGE_FIRE                 = 5, // Fire damage
    DAMAGE_FALL_TO_VOID         = 6  // Custom case for fall without durability loss
};

// Rest types
enum RestType
{
    REST_TYPE_NO                = 0, // No rest
    REST_TYPE_IN_TAVERN         = 1, // Resting in a tavern
    REST_TYPE_IN_CITY           = 2  // Resting in a city
};

// Enum to represent player rest states
enum PlayerRestState
{
    REST_STATE_RESTED           = 0x01, // Player is rested
    REST_STATE_NORMAL           = 0x02, // Player is in a normal state
    REST_STATE_RAF_LINKED       = 0x04  // Exact use unknown
};

// Offsets for quest slots
enum QuestSlotOffsets
{
    QUEST_ID_OFFSET             = 0,
    QUEST_STATE_OFFSET          = 1,
    QUEST_COUNTS_OFFSET         = 2,                        // 2 and 3
    QUEST_TIME_OFFSET           = 4
};

#define MAX_QUEST_OFFSET 5

// State mask for quest slots
enum QuestSlotStateMask
{
    QUEST_STATE_NONE            = 0x0000, // No state
    QUEST_STATE_COMPLETE        = 0x0001, // Quest complete
    QUEST_STATE_FAIL            = 0x0002  // Quest failed
};

// Sources of reputation
enum ReputationSource
{
    REPUTATION_SOURCE_KILL,   // Reputation from kills
    REPUTATION_SOURCE_QUEST,  // Reputation from quests
    REPUTATION_SOURCE_SPELL   // Reputation from spells
};

// PLAYER_FIELD_ARENA_TEAM_INFO_1_1 offsets
enum ArenaTeamInfoType
{
    ARENA_TEAM_ID               = 0,
    ARENA_TEAM_TYPE             = 1,                        // new in 3.2 - team type?
    ARENA_TEAM_MEMBER           = 2,                        // 0 - captain, 1 - member
    ARENA_TEAM_GAMES_WEEK       = 3,
    ARENA_TEAM_GAMES_SEASON     = 4,
    ARENA_TEAM_WINS_SEASON      = 5,
    ARENA_TEAM_PERSONAL_RATING  = 6,
    ARENA_TEAM_END              = 7
};

/**
 * @brief Trainer spell state enumeration
 */
enum TrainerSpellState
{
    TRAINER_SPELL_GRAY           = 0,
    TRAINER_SPELL_GREEN          = 1,
    TRAINER_SPELL_RED            = 2,
    TRAINER_SPELL_GREEN_DISABLED = 10 ///< Green disabled (custom value, not sent to client: formally green but learn not allowed)
};

// Structure to hold duel info
struct DuelInfo
{
    DuelInfo() : initiator(NULL), opponent(NULL), startTimer(0), startTime(0), outOfBound(0) {}

    Player* initiator; // Initiator player
    Player* opponent;  // Opponent player
    time_t startTimer; // Start timer
    time_t startTime;  // Start time
    time_t outOfBound; // Out of bound timer
};

// Duel completion types
enum DuelCompleteType
{
    DUEL_INTERRUPTED            = 0, // Duel interrupted
    DUEL_WON                    = 1, // Duel won
    DUEL_FLED                   = 2  // Duel fled
};

// States for skill updates
enum SkillUpdateState
{
    SKILL_UNCHANGED             = 0, // Skill unchanged
    SKILL_CHANGED               = 1, // Skill changed
    SKILL_NEW                   = 2, // New skill
    SKILL_DELETED               = 3  // Skill deleted
};

// Structure to hold skill status data
struct SkillStatusData
{
    SkillStatusData(uint8 _pos, SkillUpdateState _uState) : pos(_pos), uState(_uState) {}

    uint8 pos;              // Position of the skill
    SkillUpdateState uState; // Update state of the skill
};

typedef std::unordered_map<uint32, SkillStatusData> SkillStatusMap;

/**
 * @brief Action button update state enumeration
 */
enum ActionButtonUpdateState
{
    ACTIONBUTTON_UNCHANGED = 0, ///< Button unchanged
    ACTIONBUTTON_CHANGED = 1,   ///< Button changed
    ACTIONBUTTON_NEW = 2,       ///< New button
    ACTIONBUTTON_DELETED        = 3
};

// Structure to hold action button information
struct ActionButton
{
    ActionButton() : packedData(0), uState(ACTIONBUTTON_NEW) {}

    uint32 packedData;               // Packed data containing action and type
    ActionButtonUpdateState uState;  // Update state of the action button

    // Helpers
    ActionButtonType GetType() const
    {
        return ActionButtonType(ACTION_BUTTON_TYPE(packedData));
    }
    uint32 GetAction() const
    {
        return ACTION_BUTTON_ACTION(packedData);
    }
    void SetActionAndType(uint32 action, ActionButtonType type)
    {
        uint32 newData = action | (uint32(type) << 24);
        if (newData != packedData || uState == ACTIONBUTTON_DELETED)
        {
            packedData = newData;
            if (uState != ACTIONBUTTON_NEW)
            {
                uState = ACTIONBUTTON_CHANGED;
            }
        }
    }
};

typedef std::map<uint8, ActionButton> ActionButtonList;

/// Maximum number of CompactUnitFrame profiles the client accepts
#define MAX_CUF_PROFILES 5

#endif
