# Checks that a character manager's packet and table names appear only in the files its row
# allows, and that no const_cast targets its state types; reads the src/ files in SCAN_EXTENSIONS.
cmake_minimum_required(VERSION 3.18)

include("${CMAKE_CURRENT_LIST_DIR}/GateGuards.cmake")
gate_require_source_root(StateOwnership)

set(WORD_CHARS "A-Za-z0-9_")

function(file_id FILE_REL OUT_VAR)
    string(HEX "${FILE_REL}" ID)
    set(${OUT_VAR} "${ID}" PARENT_SCOPE)
endfunction()

function(state_row ROW)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "OWNER" "PACKETS;TABLES;TYPES")
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "StateOwnership: state_row(${ROW}): unexpected arguments '${ARG_UNPARSED_ARGUMENTS}'")
    endif()
    if(NOT ROW MATCHES "^[a-z][a-z0-9_]*$")
        message(FATAL_ERROR "StateOwnership: state_row(${ROW}): a row id is lower-case letters, digits and '_'")
    endif()
    if(ROW IN_LIST ROWS)
        message(FATAL_ERROR "StateOwnership: state_row(${ROW}): the row is declared twice")
    endif()
    if(NOT ARG_OWNER)
        message(FATAL_ERROR "StateOwnership: state_row(${ROW}): OWNER <class> is required")
    endif()
    if(NOT ARG_PACKETS AND NOT ARG_TABLES)
        message(FATAL_ERROR "StateOwnership: state_row(${ROW}): a row owns PACKETS, TABLES or both")
    endif()
    if(NOT ARG_OWNER IN_LIST ARG_TYPES)
        message(FATAL_ERROR "StateOwnership: state_row(${ROW}): the owner class ${ARG_OWNER} belongs in TYPES")
    endif()
    foreach(NAME IN LISTS ARG_PACKETS)
        if(NOT NAME MATCHES "^(SMSG|CMSG|MSG)_[A-Z0-9_]+$")
            message(FATAL_ERROR "StateOwnership: state_row(${ROW}): '${NAME}' in PACKETS is not an opcode name")
        endif()
    endforeach()
    foreach(NAME IN LISTS ARG_TABLES)
        if(NOT NAME MATCHES "^[a-z][a-z0-9_]*$")
            message(FATAL_ERROR "StateOwnership: state_row(${ROW}): '${NAME}' in TABLES is not a table name")
        endif()
    endforeach()
    foreach(NAME IN LISTS ARG_PACKETS ARG_TABLES)
        if(DEFINED NAME_ROW_${NAME})
            message(FATAL_ERROR "StateOwnership: state_row(${ROW}): '${NAME}' is already on row '${NAME_ROW_${NAME}}' (or twice on this one)")
        endif()
        set(NAME_ROW_${NAME} "${ROW}")
        set(NAME_ROW_${NAME} "${ROW}" PARENT_SCOPE)
    endforeach()
    foreach(TYPE IN LISTS ARG_TYPES)
        if(NOT TYPE MATCHES "^[A-Za-z_][A-Za-z0-9_]*$")
            message(FATAL_ERROR "StateOwnership: state_row(${ROW}): '${TYPE}' in TYPES is not a type name")
        endif()
        if(DEFINED TYPE_ROW_${TYPE})
            message(FATAL_ERROR "StateOwnership: state_row(${ROW}): type '${TYPE}' is already on row '${TYPE_ROW_${TYPE}}' (or twice on this one)")
        endif()
        set(TYPE_ROW_${TYPE} "${ROW}")
        set(TYPE_ROW_${TYPE} "${ROW}" PARENT_SCOPE)
    endforeach()
    set(ROWS ${ROWS} ${ROW} PARENT_SCOPE)
    set(ALL_PACKETS ${ALL_PACKETS} ${ARG_PACKETS} PARENT_SCOPE)
    set(ALL_NAMES ${ALL_NAMES} ${ARG_PACKETS} ${ARG_TABLES} PARENT_SCOPE)
    set(ALL_TYPES ${ALL_TYPES} ${ARG_TYPES} PARENT_SCOPE)
    set(ROW_${ROW}_OWNER "${ARG_OWNER}" PARENT_SCOPE)
    set(ROW_${ROW}_FILES "" PARENT_SCOPE)
endfunction()

function(state_allow ROW FILE_REL)
    cmake_parse_arguments(PARSE_ARGV 2 ARG "" "WHY" "NAMES")
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "StateOwnership: state_allow(${ROW} ${FILE_REL}): unexpected arguments '${ARG_UNPARSED_ARGUMENTS}'")
    endif()
    if(NOT ROW IN_LIST ROWS)
        message(FATAL_ERROR "StateOwnership: state_allow(${ROW} ${FILE_REL}): no row '${ROW}' (declare it with state_row first)")
    endif()
    if(NOT FILE_REL MATCHES "^src/[^\\\\]+$")
        message(FATAL_ERROR "StateOwnership: state_allow(${ROW} ${FILE_REL}): the file is a path under src/, relative to the repo root, with '/'")
    endif()
    if(FILE_REL IN_LIST ROW_${ROW}_FILES)
        message(FATAL_ERROR "StateOwnership: state_allow(${ROW} ${FILE_REL}): the file is already allowed on this row (one entry per file)")
    endif()
    if("${ARG_WHY}" STREQUAL "")
        message(FATAL_ERROR "StateOwnership: state_allow(${ROW} ${FILE_REL}): WHY \"<reason>\" is required")
    endif()
    if(NOT ARG_NAMES)
        message(FATAL_ERROR "StateOwnership: state_allow(${ROW} ${FILE_REL}): NAMES <name>... is required")
    endif()
    file_id("${FILE_REL}" FILE_ID)
    foreach(NAME IN LISTS ARG_NAMES)
        if(NOT "${NAME_ROW_${NAME}}" STREQUAL "${ROW}")
            message(FATAL_ERROR "StateOwnership: state_allow(${ROW} ${FILE_REL}): '${NAME}' is not a name of row '${ROW}'")
        endif()
        if(ALLOWED_${FILE_ID}_${NAME})
            message(FATAL_ERROR "StateOwnership: state_allow(${ROW} ${FILE_REL}): '${NAME}' is listed twice")
        endif()
        set(ALLOWED_${FILE_ID}_${NAME} ON)
        set(ALLOWED_${FILE_ID}_${NAME} ON PARENT_SCOPE)
    endforeach()
    list(LENGTH ALLOWANCES INDEX)
    set(ALLOWANCES ${ALLOWANCES} ${INDEX} PARENT_SCOPE)
    set(ALLOW_${INDEX}_ROW "${ROW}" PARENT_SCOPE)
    set(ALLOW_${INDEX}_FILE "${FILE_REL}" PARENT_SCOPE)
    set(ALLOW_${INDEX}_WHY "${ARG_WHY}" PARENT_SCOPE)
    set(ALLOW_${INDEX}_NAMES ${ARG_NAMES} PARENT_SCOPE)
    set(ROW_${ROW}_FILES ${ROW_${ROW}_FILES} "${FILE_REL}" PARENT_SCOPE)
endfunction()

function(state_definition_site FILE_REL)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "WHY" "")
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "StateOwnership: state_definition_site(${FILE_REL}): unexpected arguments '${ARG_UNPARSED_ARGUMENTS}'")
    endif()
    if(NOT FILE_REL MATCHES "^src/[^\\\\]+$")
        message(FATAL_ERROR "StateOwnership: state_definition_site(${FILE_REL}): the file is a path under src/, relative to the repo root, with '/'")
    endif()
    if(FILE_REL IN_LIST DEFINITION_SITES)
        message(FATAL_ERROR "StateOwnership: state_definition_site(${FILE_REL}): the file is listed twice")
    endif()
    if("${ARG_WHY}" STREQUAL "")
        message(FATAL_ERROR "StateOwnership: state_definition_site(${FILE_REL}): WHY \"<reason>\" is required")
    endif()
    file_id("${FILE_REL}" FILE_ID)
    set(DEFINITION_SITES ${DEFINITION_SITES} "${FILE_REL}" PARENT_SCOPE)
    set(DEFINITION_${FILE_ID} ON PARENT_SCOPE)
    set(DEFINITION_${FILE_ID}_WHY "${ARG_WHY}" PARENT_SCOPE)
endfunction()

state_row(reputation
    OWNER   ReputationMgr
    PACKETS SMSG_INITIALIZE_FACTIONS
            SMSG_SET_FACTION_VISIBLE
            SMSG_SET_FACTION_STANDING
            SMSG_SET_FORCED_REACTIONS
            SMSG_SET_FACTION_ATWAR
            SMSG_SET_FACTION_NOT_VISIBLE
    TABLES  character_reputation
    TYPES   ReputationMgr
            FactionState
            FactionStateList
            ReputationRank)

state_allow(reputation src/game/persistence/characters/social/ReputationRepository.cpp
    WHY "the owner's repository: reads a login row and writes the rows the owner hands it to save"
    NAMES character_reputation)
state_allow(reputation src/game/session/packets/entities/ReputationPackets.cpp
    WHY "the session's builders of the owner's five facts: the forced reactions, the standings, the initial table, a faction made visible and a faction's at-war flag"
    NAMES SMSG_INITIALIZE_FACTIONS SMSG_SET_FACTION_VISIBLE SMSG_SET_FACTION_STANDING
          SMSG_SET_FORCED_REACTIONS SMSG_SET_FACTION_ATWAR)
state_allow(reputation src/tests/game/session/packets/PlayerClientPacketsTest.cpp
    WHY "unit test of the session's builders and installed callbacks of a player's own client: checks each opcode and byte they produce, builds nothing itself"
    NAMES SMSG_INITIALIZE_FACTIONS SMSG_SET_FACTION_VISIBLE SMSG_SET_FACTION_STANDING
          SMSG_SET_FORCED_REACTIONS SMSG_SET_FACTION_ATWAR)
state_allow(reputation src/game/persistence/characters/CharacterDeleteRepository.cpp
    WHY "whole-character delete (CharacterDeleteRepository::DeleteEveryRowOf)"
    NAMES character_reputation)
state_allow(reputation src/game/persistence/characters/CharacterRepository.cpp
    WHY "login holder SELECT (PLAYER_LOGIN_QUERY_LOADREPUTATION), handed to Player::_LoadReputations"
    NAMES character_reputation)
state_allow(reputation src/game/session/PlayerDump.cpp
    WHY "character dump: the dumped-table list and its doc comment"
    NAMES character_reputation)
state_allow(reputation src/game/session/PlayerDump.h
    WHY "character dump: the table-type doc comment"
    NAMES character_reputation)
state_allow(reputation src/game/Harness/Trace.cpp
    WHY "a test or harness that observes the packet (classifies it by opcode, builds nothing)"
    NAMES SMSG_SET_FACTION_STANDING SMSG_SET_FACTION_VISIBLE)
state_allow(reputation src/game/Harness/scenarios/engine/ScenariosQuest.cpp
    WHY "a test or harness that observes the packet (classifies it by opcode, builds nothing)"
    NAMES SMSG_SET_FACTION_STANDING)
state_allow(reputation src/tests/game/entities/player/social/ReputationMgrTest.cpp
    WHY "the manager's own test: builds the reported facts with the session's builders and checks the opcodes and bytes, and checks the statements it saves"
    NAMES SMSG_INITIALIZE_FACTIONS SMSG_SET_FACTION_VISIBLE SMSG_SET_FACTION_STANDING
          SMSG_SET_FORCED_REACTIONS SMSG_SET_FACTION_ATWAR character_reputation)
state_allow(reputation src/tests/game/Harness/HarnessTest.cpp
    WHY "a test or harness that observes the packet (classifies it by opcode, builds nothing)"
    NAMES SMSG_SET_FACTION_STANDING SMSG_SET_FACTION_VISIBLE)

state_row(achievement
    OWNER   AchievementMgr
    PACKETS SMSG_ACHIEVEMENT_EARNED
            SMSG_CRITERIA_UPDATE
            SMSG_RESPOND_INSPECT_ACHIEVEMENTS
            SMSG_ALL_ACHIEVEMENT_DATA
            SMSG_SERVER_FIRST_ACHIEVEMENT
            SMSG_CRITERIA_DELETED
            SMSG_ACHIEVEMENT_DELETED
    TABLES  character_achievement
            character_achievement_progress
    TYPES   AchievementMgr
            CompletedAchievementData
            CompletedAchievementMap)

state_allow(achievement src/game/entities/player/achievements/AchievementMgr.cpp
    WHY "the owner: its load's log line names the progress table"
    NAMES character_achievement_progress)
state_allow(achievement src/game/session/packets/entities/AchievementPackets.cpp
    WHY "the session's builders of the owner's packets: the earned achievement, a criteria's progress, the inspect answer, every achievement, the realm first and the deletions"
    NAMES SMSG_ACHIEVEMENT_EARNED SMSG_CRITERIA_UPDATE SMSG_RESPOND_INSPECT_ACHIEVEMENTS
          SMSG_ALL_ACHIEVEMENT_DATA SMSG_SERVER_FIRST_ACHIEVEMENT SMSG_CRITERIA_DELETED
          SMSG_ACHIEVEMENT_DELETED)
state_allow(achievement src/game/entities/player/achievements/AchievementMgr.h
    WHY "realm-wide check: AchievementGlobalMgr::ReportOrphanedCriteriaProgress's doc comment, in the owner's header"
    NAMES character_achievement_progress)
state_allow(achievement src/game/persistence/characters/achievements/AchievementRepository.cpp
    WHY "the owner's repository: the rows it saves and deletes, and the realm-wide start-up reads"
    NAMES character_achievement character_achievement_progress)
state_allow(achievement src/tests/game/persistence/characters/achievements/AchievementRepositoryTest.cpp
    WHY "unit test that observes the repository's statements through a fake connection (checks the statements, runs nothing itself)"
    NAMES character_achievement character_achievement_progress)
state_allow(achievement src/tests/game/entities/player/achievements/AchievementRealmFirstTest.cpp
    WHY "unit test that observes the failed timed criterion's DELETE through a fake connection (checks the statement, runs nothing itself)"
    NAMES character_achievement_progress)
state_allow(achievement src/game/persistence/characters/CharacterDeleteRepository.cpp
    WHY "whole-character delete (CharacterDeleteRepository::DeleteEveryRowOf)"
    NAMES character_achievement character_achievement_progress)
state_allow(achievement src/game/persistence/characters/CharacterRepository.cpp
    WHY "login holder SELECTs (PLAYER_LOGIN_QUERY_LOADACHIEVEMENTS / LOADCRITERIAPROGRESS), handed to AchievementMgr::LoadFromDB"
    NAMES character_achievement character_achievement_progress)
state_allow(achievement src/game/entities/player/achievements/AchievementGlobalMgr.cpp
    WHY "realm-wide start-up checks (LoadCompletedAchievements, ReportOrphanedCriteriaProgress)"
    NAMES character_achievement character_achievement_progress)
state_allow(achievement src/game/app/CharacterDatabaseCleaner.cpp
    WHY "realm-wide cleanup (CleanCharacterAchievementProgress's CheckUnique)"
    NAMES character_achievement_progress)
state_allow(achievement src/game/session/PlayerDump.cpp
    WHY "character dump: the dumped-table list"
    NAMES character_achievement character_achievement_progress)
state_allow(achievement src/game/session/PlayerDump.h
    WHY "character dump: the table-type doc comment"
    NAMES character_achievement character_achievement_progress)
state_allow(achievement src/game/Harness/Trace.h
    WHY "a test or harness that observes the packet (classifies it by opcode, builds nothing)"
    NAMES SMSG_CRITERIA_UPDATE SMSG_ACHIEVEMENT_EARNED)
state_allow(achievement src/game/Harness/Trace.cpp
    WHY "a test or harness that observes the packet (classifies it by opcode, builds nothing)"
    NAMES SMSG_CRITERIA_UPDATE SMSG_ACHIEVEMENT_EARNED)
state_allow(achievement src/tests/game/Harness/HarnessTest.cpp
    WHY "a test or harness that observes the packet (classifies it by opcode, builds nothing)"
    NAMES SMSG_CRITERIA_UPDATE SMSG_ACHIEVEMENT_EARNED)
state_allow(achievement src/game/Harness/Recorder.cpp
    WHY "a test or harness that observes the packet (classifies it by opcode, builds nothing)"
    NAMES SMSG_CRITERIA_UPDATE)

state_row(rune
    OWNER   RuneMgr
    PACKETS SMSG_CONVERT_RUNE
            SMSG_RESYNC_RUNES
            SMSG_ADD_RUNE_POWER
    TYPES   RuneMgr)

state_allow(rune src/game/session/packets/entities/RunePackets.cpp
    WHY "the session's builders of the owner's three facts: a rune converted, the runes resynchronised and rune power added"
    NAMES SMSG_CONVERT_RUNE SMSG_RESYNC_RUNES SMSG_ADD_RUNE_POWER)
state_allow(rune src/game/Harness/scenarios/deathknight/frost/ScenariosDeathKnightRuneRecharge.cpp
    WHY "harness scenario that counts what a knight's client is sent on entering a world; builds nothing"
    NAMES SMSG_CONVERT_RUNE SMSG_RESYNC_RUNES)
state_allow(rune src/game/Harness/scenarios/deathknight/blood/ScenariosDeathKnightBloodTap.cpp
    WHY "harness scenario that counts the rune power a knight's client is told of; builds nothing"
    NAMES SMSG_ADD_RUNE_POWER)
state_allow(rune src/tests/game/entities/player/spells/RuneMgrTest.cpp
    WHY "unit test that builds the reported facts with the session's builders and checks each opcode and its bytes"
    NAMES SMSG_CONVERT_RUNE SMSG_RESYNC_RUNES SMSG_ADD_RUNE_POWER)
state_allow(rune src/tests/game/session/packets/PlayerClientPacketsTest.cpp
    WHY "unit test of the session's builders and installed callbacks of a player's own client: checks each opcode and byte they produce, builds nothing itself"
    NAMES SMSG_CONVERT_RUNE SMSG_RESYNC_RUNES SMSG_ADD_RUNE_POWER)

state_row(cooldown
    OWNER   SpellCooldownMgr
    PACKETS SMSG_COOLDOWN_EVENT
            SMSG_CLEAR_COOLDOWNS
            SMSG_MODIFY_COOLDOWN
    TABLES  character_spell_cooldown
    TYPES   SpellCooldownMgr
            SpellCooldowns
            SpellCooldown)

state_allow(cooldown src/game/spells/SpellCooldownMgr.cpp
    WHY "the owner: its load's log line names the table it read; its rows go through its repository, and its cooldown event, clear of every cooldown and cut cooldown leave as facts"
    NAMES character_spell_cooldown)
state_allow(cooldown src/game/persistence/characters/spells/SpellCooldownRepository.cpp
    WHY "the owner's repository: reads a login row and writes the rows the owner hands it to save"
    NAMES character_spell_cooldown)
state_allow(cooldown src/game/session/packets/spells/CooldownPackets.cpp
    WHY "the session's builders of the owner's three facts: the cooldown event, the clear of every cooldown and the cut of a running cooldown"
    NAMES SMSG_COOLDOWN_EVENT SMSG_CLEAR_COOLDOWNS SMSG_MODIFY_COOLDOWN)
state_allow(cooldown src/game/persistence/characters/CharacterDeleteRepository.cpp
    WHY "whole-character delete (CharacterDeleteRepository::DeleteEveryRowOf)"
    NAMES character_spell_cooldown)
state_allow(cooldown src/game/persistence/characters/CharacterRepository.cpp
    WHY "login holder SELECT (PLAYER_LOGIN_QUERY_LOADSPELLCOOLDOWNS), handed to the owner's per-row load"
    NAMES character_spell_cooldown)
state_allow(cooldown src/game/session/PlayerDump.cpp
    WHY "character dump: the dumped-table list"
    NAMES character_spell_cooldown)
state_allow(cooldown src/game/session/PlayerDump.h
    WHY "character dump: the table-type doc comment"
    NAMES character_spell_cooldown)
state_allow(cooldown src/tests/game/spells/SpellCooldownMgrTest.cpp
    WHY "unit test that observes the save's statements through a fake connection (checks each statement, builds nothing)"
    NAMES character_spell_cooldown)
state_allow(cooldown src/tests/game/session/packets/spells/CooldownPacketsTest.cpp
    WHY "unit test of the session's cooldown builders and installed callbacks: checks each opcode and byte they produce, builds nothing itself"
    NAMES SMSG_COOLDOWN_EVENT SMSG_CLEAR_COOLDOWNS SMSG_MODIFY_COOLDOWN)
state_allow(cooldown src/game/Harness/Trace.h
    WHY "harness recorder (decoupling D11 PR 2): the decoders' doc comments name the packets they read"
    NAMES SMSG_COOLDOWN_EVENT SMSG_CLEAR_COOLDOWNS SMSG_MODIFY_COOLDOWN)
state_allow(cooldown src/game/Harness/Trace.cpp
    WHY "harness recorder (decoupling D11 PR 2): classifies the packets by opcode and decodes their bytes into a TRACE line, builds nothing"
    NAMES SMSG_COOLDOWN_EVENT SMSG_CLEAR_COOLDOWNS SMSG_MODIFY_COOLDOWN)
state_allow(cooldown src/game/Harness/scenarios/engine/ScenariosSpell.cpp
    WHY "harness spell scenarios (decoupling D11 PR 2): read the recorded packets by opcode for their categories, build nothing"
    NAMES SMSG_COOLDOWN_EVENT SMSG_CLEAR_COOLDOWNS)
state_allow(cooldown src/game/Harness/scenarios/priest/discipline/ScenariosPriestInnerFocus.cpp
    WHY "harness priest scenario 1207: reads Inner Focus's cooldown event and its cut from the recorded packets by opcode for its category, builds nothing"
    NAMES SMSG_COOLDOWN_EVENT SMSG_MODIFY_COOLDOWN)
state_allow(cooldown src/game/Harness/scenarios/shaman/elemental/ScenariosShamanLavaSurge.cpp
    WHY "harness shaman scenario 1689: counts Lava Surge's cuts of Lava Burst's cooldown from the recorded packets by opcode for its category, builds nothing"
    NAMES SMSG_MODIFY_COOLDOWN)
state_allow(cooldown src/game/Harness/scenarios/rogue/combat/ScenariosRogueRestlessBlades.cpp
    WHY "harness rogue scenario 3002: counts Restless Blades' cooldown cuts from the recorded packets by opcode for its category, builds nothing"
    NAMES SMSG_MODIFY_COOLDOWN)
state_allow(cooldown src/tests/game/Harness/HarnessTest.cpp
    WHY "unit test of the harness decoders: hand-builds the packets' bytes as their writers lay them out and checks the decoded record, sends nothing"
    NAMES SMSG_COOLDOWN_EVENT SMSG_CLEAR_COOLDOWNS SMSG_MODIFY_COOLDOWN)

state_row(spellmod
    OWNER   SpellModMgr
    PACKETS SMSG_SET_FLAT_SPELL_MODIFIER
            SMSG_SET_PCT_SPELL_MODIFIER
    TYPES   SpellModMgr)

state_allow(spellmod src/game/session/packets/spells/SpellModPackets.cpp
    WHY "the session's builder of the owner's fact: a modifier added or removed, flat or percentage"
    NAMES SMSG_SET_FLAT_SPELL_MODIFIER SMSG_SET_PCT_SPELL_MODIFIER)
state_allow(spellmod src/tests/game/session/packets/spells/SpellModPacketsTest.cpp
    WHY "unit test of the session's builder and installed callback: checks each opcode and byte they produce, and replays the count written back to compare, sends nothing"
    NAMES SMSG_SET_FLAT_SPELL_MODIFIER SMSG_SET_PCT_SPELL_MODIFIER)
state_allow(spellmod src/scripts/commands/DebugCommands.cpp
    WHY "the GM command .debug spellmods builds its own packet in another layout (backlog D-1)"
    NAMES SMSG_SET_FLAT_SPELL_MODIFIER SMSG_SET_PCT_SPELL_MODIFIER)
state_allow(spellmod src/game/entities/player/Player.cpp
    WHY "comments in the login's initial packets naming the two packets, which the login does not send"
    NAMES SMSG_SET_FLAT_SPELL_MODIFIER SMSG_SET_PCT_SPELL_MODIFIER)
state_allow(spellmod src/game/Harness/Trace.cpp
    WHY "harness recorder: classifies the packets by opcode and hashes their bytes into a TRACE line, builds nothing"
    NAMES SMSG_SET_FLAT_SPELL_MODIFIER SMSG_SET_PCT_SPELL_MODIFIER)
state_allow(spellmod src/tests/game/Harness/HarnessTest.cpp
    WHY "unit test of the harness recorder: checks the rule the packets are recorded under, sends nothing"
    NAMES SMSG_SET_FLAT_SPELL_MODIFIER SMSG_SET_PCT_SPELL_MODIFIER)

state_row(glyph
    OWNER   GlyphMgr
    TABLES  character_glyphs
    TYPES   GlyphMgr)

state_allow(glyph src/game/persistence/characters/talents/GlyphRepository.cpp
    WHY "the owner's repository: reads a login row (its columns in a comment), the invalid-row DELETEs, and writes the rows the owner hands it to save"
    NAMES character_glyphs)
state_allow(glyph src/game/entities/player/talents/GlyphMgr.h
    WHY "the owner's header: the save states' and the save's doc comments name the table"
    NAMES character_glyphs)
state_allow(glyph src/game/persistence/characters/CharacterDeleteRepository.cpp
    WHY "whole-character delete (CharacterDeleteRepository::DeleteEveryRowOf)"
    NAMES character_glyphs)
state_allow(glyph src/game/persistence/characters/CharacterRepository.cpp
    WHY "login holder SELECT (PLAYER_LOGIN_QUERY_LOADGLYPHS), handed to the owner's per-row load"
    NAMES character_glyphs)
state_allow(glyph src/game/session/PlayerDump.cpp
    WHY "character dump: the dumped-table list"
    NAMES character_glyphs)
state_allow(glyph src/game/session/PlayerDump.h
    WHY "character dump: the table-type doc comment"
    NAMES character_glyphs)
state_allow(glyph src/tests/game/entities/player/talents/GlyphMgrTest.cpp
    WHY "unit test that observes the load's DELETEs and the save's statements through a fake connection (checks each statement, runs nothing itself)"
    NAMES character_glyphs)

state_row(pet
    OWNER   PetMgr
    PACKETS SMSG_PET_SPELLS
    TYPES   PetMgr
            PlayerPetCache)

state_allow(pet src/game/session/packets/entities/PetActionBarPacket.cpp
    WHY "the session's builders of the owner's facts: the empty-guid pet spells packet that clears the pet action bar, and the action bar of the unit the owner possesses"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/game/session/packets/entities/PlayerSpellPackets.cpp
    WHY "the session's builders of the owner's full spell bars of its pet and charmed unit"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/tests/game/session/packets/PlayerClientPacketsTest.cpp
    WHY "unit test of the session's builders and installed callbacks of a player's own client: checks each opcode and byte they produce, builds nothing itself"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/game/Harness/Trace.h
    WHY "harness recorder (decoupling D11 PR 2): the decoder's doc comment names the packet it reads"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/game/Harness/Trace.cpp
    WHY "harness recorder (decoupling D11 PR 2): classifies the packet by opcode and decodes its bytes into a TRACE line, builds nothing"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/tests/game/Harness/HarnessTest.cpp
    WHY "unit test of the harness decoders: hand-builds the packet's bytes as its writers lay them out and checks the decoded record, sends nothing"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/game/Harness/scenarios/priest/shadow/ScenariosPriestShadowfiend.cpp
    WHY "harness scenario 1244: finds the Shadowfiend's pet bar among the recorded packets by opcode and reads its react state, builds and sends nothing"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/game/Harness/scenarios/warlock/WarlockScenarioHelpers.h
    WHY "harness scenario 1319: finds a demon's pet bar among the recorded packets by opcode and reads the autocast state byte of each spell, builds and sends nothing"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/game/Harness/scenarios/warlock/demonology/ScenariosWarlockSummonDemon.cpp
    WHY "harness scenario 1319: names the packet in a step's note and in the comment of the scenario that reads a demon's pet bar, builds and sends nothing"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/game/Harness/scenarios/hunter/pets/ScenariosHunterPetCooldowns.cpp
    WHY "harness hunter scenario 2667: finds the pet bar among the recorded packets by opcode and reads a category cooldown, builds and sends nothing"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/game/Harness/scenarios/druid/balance/ScenariosDruidForceOfNature.cpp
    WHY "harness druid scenario 3874: reads the guid the treants' pet bar names from the recorded packets by opcode, builds and sends nothing"
    NAMES SMSG_PET_SPELLS)
state_allow(pet src/game/Harness/scenarios/shaman/pets/ScenariosShamanSpiritWolf.cpp
    WHY "harness shaman scenario 1711: reads the Spirit Wolves' pet bar (the guid it names, the spells it lists, the form that removes it) from the recorded packets by opcode for its category, builds and sends nothing"
    NAMES SMSG_PET_SPELLS)

state_row(social
    OWNER   PlayerSocial
    PACKETS SMSG_CONTACT_LIST
            SMSG_FRIEND_STATUS
    TABLES  character_social
    TYPES   PlayerSocial)

state_allow(social src/game/entities/player/social/SocialList.cpp
    WHY "the owner: its debug log line names the packet its contact list fact becomes; its rows go through its repository"
    NAMES SMSG_CONTACT_LIST)
state_allow(social src/game/persistence/characters/social/SocialRepository.cpp
    WHY "the owner's repository: reads a login row and writes the rows the owner changes (add, remove, note)"
    NAMES character_social)
state_allow(social src/game/session/packets/entities/SocialPackets.cpp
    WHY "the session's builders of the owner's two facts: the contact list and a contact's change"
    NAMES SMSG_CONTACT_LIST SMSG_FRIEND_STATUS)
state_allow(social src/game/persistence/characters/CharacterDeleteRepository.cpp
    WHY "whole-character delete (CharacterDeleteRepository: the read of who lists the character, and the DELETE)"
    NAMES character_social)
state_allow(social src/game/persistence/characters/CharacterRepository.cpp
    WHY "login holder SELECT (PLAYER_LOGIN_QUERY_LOADSOCIALLIST), handed to SocialMgr::LoadFromDB's per-row load"
    NAMES character_social)
state_allow(social src/game/session/handlers/social/CalendarHandlers.cpp
    WHY "an offline invitee's ignore flag for the inviter (the calendar invite's read, and its comments): the invitee's list is not loaded"
    NAMES character_social)
state_allow(social src/game/session/handlers/social/ContactHandlers.cpp
    WHY "the social handlers' debug log lines name the packet of the fact SocialMgr::SendFriendStatus reports (builds nothing)"
    NAMES SMSG_FRIEND_STATUS)
state_allow(social src/tests/game/social/calendar/CalendarMailAsyncTest.cpp
    WHY "unit test that observes the calendar's read through a fake connection (checks the statement, runs nothing itself)"
    NAMES character_social)
state_allow(social src/tests/game/session/handlers/entities/CharacterOpsAsyncTest.cpp
    WHY "unit test that observes the delete's read through a fake connection (checks the statement, runs nothing itself)"
    NAMES character_social)
state_allow(social src/tests/game/persistence/characters/CharacterDeleteRepositoryTest.cpp
    WHY "unit test that observes the delete's staged reads through a fake connection (checks the statements, runs nothing itself)"
    NAMES character_social)
state_allow(social src/tests/game/social/friends/SocialMgrTest.cpp
    WHY "unit test that builds the reported facts with the session's builders and observes the statements through a fake connection (checks each opcode, byte and statement)"
    NAMES SMSG_CONTACT_LIST SMSG_FRIEND_STATUS character_social)
state_allow(social src/tests/game/session/packets/PlayerClientPacketsTest.cpp
    WHY "unit test of the session's builders and installed callbacks of a player's own client: checks each opcode and byte they produce, builds nothing itself"
    NAMES SMSG_CONTACT_LIST SMSG_FRIEND_STATUS)
state_row(currency
    OWNER   CurrencyMgr
    PACKETS SMSG_SET_CURRENCY
            SMSG_SET_CURRENCY_WEEK_LIMIT
            SMSG_SEND_CURRENCIES
            SMSG_WEEKLY_RESET_CURRENCIES
    TABLES  character_currencies
    TYPES   CurrencyMgr)

state_allow(currency src/game/persistence/characters/inventory/CurrencyRepository.cpp
    WHY "the owner's repository: reads a login row (its columns in a comment) and writes the rows the owner hands it, the invalid-row DELETE and the realm-wide weekly reset's UPDATE"
    NAMES character_currencies)
state_allow(currency src/game/entities/player/inventory/CurrencyMgr.h
    WHY "the owner's header: the flags' doc comment names the table"
    NAMES character_currencies)
state_allow(currency src/game/session/packets/entities/CurrencyPackets.cpp
    WHY "the session's builders of the owner's four facts: a count changed, a week limit, the weekly reset and every currency"
    NAMES SMSG_SET_CURRENCY SMSG_SET_CURRENCY_WEEK_LIMIT SMSG_SEND_CURRENCIES SMSG_WEEKLY_RESET_CURRENCIES)
state_allow(currency src/tests/game/session/packets/PlayerClientPacketsTest.cpp
    WHY "unit test of the session's builders and installed callbacks of a player's own client: checks each opcode and byte they produce, builds nothing itself"
    NAMES SMSG_SET_CURRENCY SMSG_SET_CURRENCY_WEEK_LIMIT SMSG_SEND_CURRENCIES SMSG_WEEKLY_RESET_CURRENCIES)
state_allow(currency src/game/persistence/characters/CharacterDeleteRepository.cpp
    WHY "whole-character delete (CharacterDeleteRepository::DeleteEveryRowOf)"
    NAMES character_currencies)
state_allow(currency src/game/persistence/characters/CharacterRepository.cpp
    WHY "login holder SELECT (PLAYER_LOGIN_QUERY_LOADCURRENCIES), handed to the owner's per-row load"
    NAMES character_currencies)
state_allow(currency src/tests/game/persistence/login/RealmRepositoryTest.cpp
    WHY "unit test that observes the repository's statements through a fake connection (checks the statements, runs nothing itself)"
    NAMES character_currencies)
state_allow(currency src/game/Harness/Trace.cpp
    WHY "harness recorder rule table: classifies the packet by opcode (hashes it), builds nothing"
    NAMES SMSG_SET_CURRENCY)
state_allow(currency src/game/Harness/scenarios/engine/ScenariosQuest.cpp
    WHY "harness scenario 925 counts the recorded packets by opcode, builds nothing"
    NAMES SMSG_SET_CURRENCY)
state_allow(currency src/tests/game/Harness/HarnessTest.cpp
    WHY "unit test of the recorder's rule table (checks the opcode's rule, builds nothing)"
    NAMES SMSG_SET_CURRENCY)
state_allow(currency src/tests/game/entities/player/inventory/CurrencyMgrTest.cpp
    WHY "unit test that builds the reported facts with the session's builders and observes the load's DELETE and the save's statements through a fake connection (checks each opcode, byte and statement)"
    NAMES SMSG_SET_CURRENCY SMSG_SET_CURRENCY_WEEK_LIMIT SMSG_SEND_CURRENCIES SMSG_WEEKLY_RESET_CURRENCIES character_currencies)
state_row(honor
    OWNER   HonorMgr
    PACKETS SMSG_PVP_CREDIT
    TYPES   HonorMgr)

state_allow(honor src/game/session/packets/entities/PvpCreditPacket.cpp
    WHY "the session's builder of the owner's fact: the honor credit of a kill"
    NAMES SMSG_PVP_CREDIT)
state_allow(honor src/tests/game/entities/player/pvp/HonorMgrTest.cpp
    WHY "unit test that builds the reported credit with the session's builder and checks the opcode and each byte"
    NAMES SMSG_PVP_CREDIT)
state_allow(honor src/tests/game/session/packets/PlayerClientPacketsTest.cpp
    WHY "unit test of the session's builders and installed callbacks of a player's own client: checks each opcode and byte they produce, builds nothing itself"
    NAMES SMSG_PVP_CREDIT)

state_definition_site(src/proto/Opcodes.h
    WHY "opcode definition: each packet's name and value")
state_definition_site(src/game/session/OpcodeTable.cpp
    WHY "opcode table: each packet registered as a server-side opcode")
state_definition_site(src/proto/OpcodeSlots.inc
    WHY "generated client stream-slot table: each line's comment names its opcode, in the client's spelling")
state_definition_site(src/tests/proto/OpcodeValuesTest.cpp
    WHY "opcode value test: pins corrected opcode values")

set(SCAN_EXTENSIONS c cc cpp cxx h hh hpp hxx inl inc ipp tpp in s S asm)
set(SCAN_EXCLUDED
    src/tests/oracle/s2n-bignum/
)

string(ASCII 1 SEMI)

function(find_hits TEXT RE LABEL_GROUP OUT_VAR)
    set(FOUND "")
    set(REST "${TEXT}")
    set(LINE 1)
    while(TRUE)
        string(REGEX MATCH "${RE}" MATCH "${REST}")
        if("${MATCH}" STREQUAL "")
            break()
        endif()
        set(LABEL "${CMAKE_MATCH_${LABEL_GROUP}}")
        string(LENGTH "${CMAKE_MATCH_1}" LEAD)
        string(FIND "${REST}" "${MATCH}" AT)
        math(EXPR START "${AT} + ${LEAD}")
        string(SUBSTRING "${REST}" 0 ${START} BEFORE)
        string(REGEX REPLACE "[^\n]+" "" NEWLINES "${BEFORE}")
        string(LENGTH "${NEWLINES}" NEWLINE_COUNT)
        math(EXPR LINE "${LINE} + ${NEWLINE_COUNT}")
        list(APPEND FOUND "${LINE}|${LABEL}")
        string(LENGTH "${MATCH}" MATCH_LENGTH)
        math(EXPR SPAN "${MATCH_LENGTH} - ${LEAD}")
        string(SUBSTRING "${REST}" ${START} ${SPAN} SPANNED)
        string(REGEX REPLACE "[^\n]+" "" NEWLINES "${SPANNED}")
        string(LENGTH "${NEWLINES}" NEWLINE_COUNT)
        math(EXPR LINE "${LINE} + ${NEWLINE_COUNT}")
        math(EXPR NEXT "${AT} + ${MATCH_LENGTH}")
        string(SUBSTRING "${REST}" ${NEXT} -1 REST)
    endwhile()
    set(${OUT_VAR} "${FOUND}" PARENT_SCOPE)
endfunction()

function(name_regex NAME OUT_VAR)
    set(${OUT_VAR} "(^|[^${WORD_CHARS}])(${NAME})([^${WORD_CHARS}]|$)" PARENT_SCOPE)
endfunction()

function(cast_regex TYPES OUT_VAR)
    string(REPLACE ";" "|" ALTERNATION "${TYPES}")
    set(${OUT_VAR}
        "(^|[^${WORD_CHARS}])const_cast[ \t\r\n]*<([^(){}${SEMI}]*[^${WORD_CHARS}])?(${ALTERNATION})([^${WORD_CHARS}][^(){}${SEMI}]*)?>[ \t\r\n]*\\("
        PARENT_SCOPE)
endfunction()

function(scan_text TEXT NAMES TYPES NAME_HITS_VAR CAST_HITS_VAR)
    string(REPLACE ";" "${SEMI}" TEXT "${TEXT}")
    string(APPEND TEXT "\n")
    set(NAME_HITS "")
    foreach(NAME IN LISTS NAMES)
        string(FIND "${TEXT}" "${NAME}" AT)
        if(AT GREATER -1)
            name_regex("${NAME}" RE)
            find_hits("${TEXT}" "${RE}" 2 HITS)
            list(APPEND NAME_HITS ${HITS})
        endif()
    endforeach()
    set(CAST_HITS "")
    string(FIND "${TEXT}" "const_cast" AT)
    if(AT GREATER -1)
        set(PRESENT "")
        foreach(TYPE IN LISTS TYPES)
            string(FIND "${TEXT}" "${TYPE}" AT)
            if(AT GREATER -1)
                list(APPEND PRESENT "${TYPE}")
            endif()
        endforeach()
        if(PRESENT)
            cast_regex("${PRESENT}" RE)
            find_hits("${TEXT}" "${RE}" 3 CAST_HITS)
        endif()
    endif()
    set(${NAME_HITS_VAR} "${NAME_HITS}" PARENT_SCOPE)
    set(${CAST_HITS_VAR} "${CAST_HITS}" PARENT_SCOPE)
endfunction()

function(read_source FILE_REL OUT_VAR)
    file_id("${FILE_REL}" FILE_ID)
    if(SELFTEST_MODE)
        set(${OUT_VAR} "${SELFTEST_TEXT_${FILE_ID}}" PARENT_SCOPE)
    else()
        file(READ "${SOURCE_ROOT}/${FILE_REL}" TEXT)
        set(${OUT_VAR} "${TEXT}" PARENT_SCOPE)
    endif()
endfunction()

function(source_exists FILE_REL OUT_VAR)
    file_id("${FILE_REL}" FILE_ID)
    if(SELFTEST_MODE)
        if(DEFINED SELFTEST_TEXT_${FILE_ID})
            set(${OUT_VAR} ON PARENT_SCOPE)
        else()
            set(${OUT_VAR} OFF PARENT_SCOPE)
        endif()
    elseif(EXISTS "${SOURCE_ROOT}/${FILE_REL}" AND NOT IS_DIRECTORY "${SOURCE_ROOT}/${FILE_REL}")
        set(${OUT_VAR} ON PARENT_SCOPE)
    else()
        set(${OUT_VAR} OFF PARENT_SCOPE)
    endif()
endfunction()

function(evaluate SCANNED_VAR FAILURES_VAR)
    set(FAILURES "")

    set(UNUSABLE "")
    foreach(INDEX IN LISTS ALLOWANCES)
        set(FILE_REL "${ALLOW_${INDEX}_FILE}")
        source_exists("${FILE_REL}" PRESENT)
        if(NOT PRESENT)
            list(APPEND FAILURES "${FILE_REL}: allowed on row '${ALLOW_${INDEX}_ROW}' but does not exist (renamed, deleted, or its letter case differs from the file on disk?) -- move the allowance to the file's path, or remove it")
            list(APPEND UNUSABLE "${FILE_REL}")
        elseif(NOT FILE_REL IN_LIST ${SCANNED_VAR})
            list(APPEND FAILURES "${FILE_REL}: allowed on row '${ALLOW_${INDEX}_ROW}' but not a file this gate scans: its letter case differs from the file on disk, or it is outside SCAN_EXTENSIONS / inside SCAN_EXCLUDED")
            list(APPEND UNUSABLE "${FILE_REL}")
        endif()
    endforeach()
    foreach(FILE_REL IN LISTS DEFINITION_SITES)
        source_exists("${FILE_REL}" PRESENT)
        if(NOT PRESENT)
            list(APPEND FAILURES "${FILE_REL}: a definition site that does not exist (renamed, deleted, or its letter case differs from the file on disk?) -- move it to the file's path, or remove it")
            list(APPEND UNUSABLE "${FILE_REL}")
        elseif(NOT FILE_REL IN_LIST ${SCANNED_VAR})
            list(APPEND FAILURES "${FILE_REL}: a definition site that this gate does not scan: its letter case differs from the file on disk, or it is outside SCAN_EXTENSIONS / inside SCAN_EXCLUDED")
            list(APPEND UNUSABLE "${FILE_REL}")
        endif()
    endforeach()

    foreach(FILE_REL IN LISTS ${SCANNED_VAR})
        read_source("${FILE_REL}" TEXT)
        scan_text("${TEXT}" "${ALL_NAMES}" "${ALL_TYPES}" NAME_HITS CAST_HITS)
        file_id("${FILE_REL}" FILE_ID)
        foreach(HIT IN LISTS NAME_HITS)
            string(REPLACE "|" ";" PARTS "${HIT}")
            list(GET PARTS 0 LINE)
            list(GET PARTS 1 NAME)
            set(SEEN_${NAME} ON)
            set(ROW "${NAME_ROW_${NAME}}")
            if(ALLOWED_${FILE_ID}_${NAME})
                set(SPELLED_${FILE_ID}_${NAME} ON)
            elseif(DEFINITION_${FILE_ID} AND NAME IN_LIST ALL_PACKETS)
                set(SPELLED_${FILE_ID} ON)
            else()
                list(APPEND FAILURES
                    "${FILE_REL}:${LINE}: ${NAME} belongs to ${ROW_${ROW}_OWNER} (row '${ROW}') and this file has no allowance for it")
            endif()
        endforeach()
        foreach(HIT IN LISTS CAST_HITS)
            string(REPLACE "|" ";" PARTS "${HIT}")
            list(GET PARTS 0 LINE)
            list(GET PARTS 1 TYPE)
            set(ROW "${TYPE_ROW_${TYPE}}")
            list(APPEND FAILURES
                "${FILE_REL}:${LINE}: a const_cast to ${TYPE} (row '${ROW}') -- ${ROW_${ROW}_OWNER}'s state changes through its own methods")
        endforeach()
    endforeach()

    foreach(INDEX IN LISTS ALLOWANCES)
        set(FILE_REL "${ALLOW_${INDEX}_FILE}")
        if(FILE_REL IN_LIST UNUSABLE)
            continue()
        endif()
        file_id("${FILE_REL}" FILE_ID)
        foreach(NAME IN LISTS ALLOW_${INDEX}_NAMES)
            if(NOT SPELLED_${FILE_ID}_${NAME})
                list(APPEND FAILURES
                    "${FILE_REL}: allowed to spell ${NAME} (row '${ALLOW_${INDEX}_ROW}': ${ALLOW_${INDEX}_WHY}) but no longer does -- allowance no longer needed: remove it")
            endif()
        endforeach()
    endforeach()
    foreach(FILE_REL IN LISTS DEFINITION_SITES)
        if(FILE_REL IN_LIST UNUSABLE)
            continue()
        endif()
        file_id("${FILE_REL}" FILE_ID)
        if(NOT SPELLED_${FILE_ID})
            list(APPEND FAILURES
                "${FILE_REL}: a definition site (${DEFINITION_${FILE_ID}_WHY}) that spells no row packet -- allowance no longer needed: remove it")
        endif()
    endforeach()
    foreach(NAME IN LISTS ALL_NAMES)
        if(NOT SEEN_${NAME})
            list(APPEND FAILURES
                "${NAME} (row '${NAME_ROW_${NAME}}'): spelled in no scanned file, so it guards nothing -- a typo, or gone: remove it from the row")
        endif()
    endforeach()

    set(${FAILURES_VAR} "${FAILURES}" PARENT_SCOPE)
endfunction()

function(expect_scan LABEL TEXT NAMES TYPES EXPECTED)
    scan_text("${TEXT}" "${NAMES}" "${TYPES}" NAME_HITS CAST_HITS)
    set(GOT "")
    foreach(HIT IN LISTS NAME_HITS CAST_HITS)
        string(REPLACE "|" ":" HIT "${HIT}")
        list(APPEND GOT "${HIT}")
    endforeach()
    string(REPLACE ";" "," GOT "${GOT}")
    if(NOT "${GOT}" STREQUAL "${EXPECTED}")
        message(FATAL_ERROR
            "StateOwnership self-test failed (${LABEL}): got '${GOT}', expected '${EXPECTED}'")
    endif()
endfunction()

set(T_NAMES SMSG_SET_FACTION_STANDING character_achievement character_achievement_progress)
set(T_TYPES ReputationMgr FactionState FactionStateList)

expect_scan("a packet built in a handler" "WorldPacket data(SMSG_SET_FACTION_STANDING, 17);" "${T_NAMES}" "" "1:SMSG_SET_FACTION_STANDING")
expect_scan("a packet named in a comment" "// then send SMSG_SET_FACTION_STANDING" "${T_NAMES}" "" "1:SMSG_SET_FACTION_STANDING")
expect_scan("a table inside an SQL literal" "PExecute(\"DELETE FROM `character_achievement` WHERE `guid` = %u\", g);" "${T_NAMES}" "" "1:character_achievement")
expect_scan("a table in a block comment" "/* rows of character_achievement */ int x;" "${T_NAMES}" "" "1:character_achievement")
expect_scan("the name alone" "SMSG_SET_FACTION_STANDING" "${T_NAMES}" "" "1:SMSG_SET_FACTION_STANDING")
expect_scan("a longer name is another name" "SMSG_SET_FACTION_STANDING_EXTRA XSMSG_SET_FACTION_STANDING" "${T_NAMES}" "" "")
expect_scan("a longer table is another table" "`character_achievement_progress`" "${T_NAMES}" "" "1:character_achievement_progress")
expect_scan("prose in another case is fine" "the character achievement table; smsg_set_faction_standing" "${T_NAMES}" "" "")
expect_scan("the line numbers, and a name at the start of a line"
    "int a;\nSMSG_SET_FACTION_STANDING;\n\n  x(`character_achievement`);\r\ny(SMSG_SET_FACTION_STANDING)" "${T_NAMES}" ""
    "2:SMSG_SET_FACTION_STANDING,5:SMSG_SET_FACTION_STANDING,4:character_achievement")
expect_scan("a name ending its line, then the next line" "SMSG_SET_FACTION_STANDING\nSMSG_SET_FACTION_STANDING" "${T_NAMES}" ""
    "1:SMSG_SET_FACTION_STANDING,2:SMSG_SET_FACTION_STANDING")
expect_scan("two on one line, and adjacent" "a(SMSG_SET_FACTION_STANDING,SMSG_SET_FACTION_STANDING)\n\nSMSG_SET_FACTION_STANDING" "${T_NAMES}" ""
    "1:SMSG_SET_FACTION_STANDING,1:SMSG_SET_FACTION_STANDING,3:SMSG_SET_FACTION_STANDING")
expect_scan("brackets, backslashes and semicolons do not split the text"
    "a[0] = '\\\\'; b\\\n[; c\nd(character_achievement);" "${T_NAMES}" "" "3:character_achievement")
expect_scan("const_cast to the manager" "const_cast<ReputationMgr&>(p->GetReputationMgr())" "" "${T_TYPES}" "1:ReputationMgr")
expect_scan("const_cast with spaces and a pointer" "x = const_cast < FactionState * >(s);" "" "${T_TYPES}" "1:FactionState")
expect_scan("const_cast to what an accessor hands out" "const_cast<FactionStateList&>(mgr.GetStateList())" "" "${T_TYPES}" "1:FactionStateList")
expect_scan("const_cast over two lines" "int a;\nauto& m = const_cast<\n    ReputationMgr&>(r);" "" "${T_TYPES}" "2:ReputationMgr")
expect_scan("const_cast to a template of the type" "const_cast<std::map<uint32, FactionState>&>(m)" "" "${T_TYPES}" "1:FactionState")
expect_scan("const_cast in a comment still counts" "// const_cast<ReputationMgr*>(this)" "" "${T_TYPES}" "1:ReputationMgr")
expect_scan("const_cast to another type is fine" "const_cast<Player*>(p); ReputationMgr& r = x;" "" "${T_TYPES}" "")
expect_scan("const_cast to a longer name is fine" "const_cast<ReputationMgrView&>(v)" "" "${T_TYPES}" "")
expect_scan("the target stops at the paren" "const_cast<Foo*>(bar(ReputationMgr))" "" "${T_TYPES}" "")
expect_scan("another identifier ending in const_cast is not the keyword" "my_const_cast<ReputationMgr>(x)" "" "${T_TYPES}" "")
expect_scan("static_cast is not const_cast" "static_cast<ReputationMgr const*>(p)" "" "${T_TYPES}" "")
expect_scan("two casts" "const_cast<FactionState*>(a);\nconst_cast<ReputationMgr&>(b);" "" "${T_TYPES}" "1:FactionState,2:ReputationMgr")
expect_scan("a cast over two lines, then another" "const_cast<\n    ReputationMgr&>(r);\nconst_cast<FactionState*>(s);" "" "${T_TYPES}"
    "1:ReputationMgr,3:FactionState")
expect_scan("a cast inside a cast" "const_cast<ReputationMgr*>(const_cast<FactionState*>(s))" "" "${T_TYPES}" "1:ReputationMgr,1:FactionState")
expect_scan("prose saying const_cast<> above a type is not a cast"
    "// no const_cast<> needed here: the forced\n// ReputationMgr is only read" "" "${T_TYPES}" "")
expect_scan("a const_cast< in prose stops at ';' (the ';' masking)"
    "// no const_cast<> here;\nFactionState* f = const_cast<Other*>(p);" "" "${T_TYPES}" "")

function(expect_failures LABEL EXPECTED_COUNT EXPECTED_TEXT)
    set(SELFTEST_MODE ON)
    set(ROWS "")
    set(ALLOWANCES "")
    set(DEFINITION_SITES "")
    set(ALL_NAMES "")
    set(ALL_PACKETS "")
    set(ALL_TYPES "")
    state_row(t OWNER TestMgr
        PACKETS SMSG_TEST_BUILT SMSG_TEST_UNBUILT
        TABLES character_test
        TYPES TestMgr TestState)
    state_allow(t src/t/TestMgr.cpp WHY "the owner" NAMES SMSG_TEST_BUILT character_test)
    state_allow(t src/t/Delete.cpp WHY "whole-character delete" NAMES character_test)
    state_definition_site(src/t/Opcodes.h WHY "definitions")
    set(SCANNED "")
    set(PAIRS ${ARGN})
    list(LENGTH PAIRS PAIR_LENGTH)
    if(PAIR_LENGTH GREATER 0)
        math(EXPR LAST "${PAIR_LENGTH} - 1")
        foreach(I RANGE 0 ${LAST} 2)
            math(EXPR J "${I} + 1")
            list(GET PAIRS ${I} FILE_REL)
            list(GET PAIRS ${J} TEXT)
            string(REPLACE "," ";" TEXT "${TEXT}")
            if(FILE_REL MATCHES "^!(.*)$")
                set(FILE_REL "${CMAKE_MATCH_1}")
            else()
                list(APPEND SCANNED "${FILE_REL}")
            endif()
            file_id("${FILE_REL}" FILE_ID)
            set(SELFTEST_TEXT_${FILE_ID} "${TEXT}")
        endforeach()
    endif()
    evaluate(SCANNED FAILURES)
    list(LENGTH FAILURES GOT)
    string(REPLACE ";" "\n    " REPORT "${FAILURES}")
    if(NOT GOT EQUAL EXPECTED_COUNT)
        message(FATAL_ERROR
            "StateOwnership self-test failed (${LABEL}): ${GOT} failure(s), expected ${EXPECTED_COUNT}:\n    ${REPORT}")
    endif()
    if(NOT "${EXPECTED_TEXT}" STREQUAL "" AND NOT "${FAILURES}" MATCHES "${EXPECTED_TEXT}")
        message(FATAL_ERROR
            "StateOwnership self-test failed (${LABEL}): no failure matches '${EXPECTED_TEXT}':\n    ${REPORT}")
    endif()
endfunction()

set(T_OWNER  "void TestMgr::Send() { WorldPacket d(SMSG_TEST_BUILT),\nSave(\"`character_test`\") }")
set(T_DELETE "PExecute(\"DELETE FROM `character_test` WHERE guid = %u\", g),")
set(T_DEFS   "SMSG_TEST_BUILT = 0x1,\nSMSG_TEST_UNBUILT = 0x2,")

expect_failures("the clean table" 0 ""
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}"
    src/t/Handler.cpp "void Handle() { mgr.Send(), }")
expect_failures("a row packet in a handler" 1 "src/t/Handler.cpp:2: SMSG_TEST_BUILT belongs to TestMgr .row 't'. and this file has no allowance for it"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}"
    src/t/Handler.cpp "void Handle()\n{ WorldPacket d(SMSG_TEST_BUILT), }")
expect_failures("a row table in a comment of an unlisted file" 1 "src/t/Handler.cpp:1: character_test"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}"
    src/t/Handler.cpp "// writes character_test directly")
expect_failures("an allowance covers its own names only" 1 "src/t/Delete.cpp:1: SMSG_TEST_UNBUILT"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "SMSG_TEST_UNBUILT ${T_DELETE}" src/t/Opcodes.h "${T_DEFS}")
expect_failures("a definition site may not spell a table" 1 "src/t/Opcodes.h:3: character_test"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}\n// character_test")
expect_failures("a const_cast to the owner, in the owner" 1 "src/t/TestMgr.cpp:3: a const_cast to TestMgr"
    src/t/TestMgr.cpp "${T_OWNER}\nconst_cast<TestMgr*>(this)," src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}")
expect_failures("a const_cast to a state type, anywhere" 1 "src/t/Handler.cpp:1: a const_cast to TestState"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}"
    src/t/Handler.cpp "const_cast<TestState&>(mgr.GetState()).x = 1,")
expect_failures("the ratchet: an allowance no longer needed" 1 "src/t/Delete.cpp: allowed to spell character_test .*allowance no longer needed: remove it"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "mgr.DeleteFromDB(g)," src/t/Opcodes.h "${T_DEFS}")
expect_failures("the ratchet, name by name" 1 "src/t/TestMgr.cpp: allowed to spell character_test"
    src/t/TestMgr.cpp "WorldPacket d(SMSG_TEST_BUILT)," src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}")
expect_failures("the ratchet: a definition site that defines nothing a row owns" 2 "src/t/Opcodes.h: a definition site .definitions. that spells no row packet"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "SMSG_OTHER = 0x3,")
expect_failures("an allowed file that does not exist" 1 "src/t/Delete.cpp: allowed on row 't' but does not exist"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Opcodes.h "${T_DEFS}")
expect_failures("a definition site that does not exist" 2 "src/t/Opcodes.h: a definition site that does not exist"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "${T_DELETE}")
expect_failures("an allowed file the scan does not read" 1 "src/t/Delete.cpp: allowed on row 't' but not a file this gate scans"
    src/t/TestMgr.cpp "${T_OWNER}" !src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}")
expect_failures("a row name spelled nowhere" 1 "SMSG_TEST_UNBUILT .row 't'.: spelled in no scanned file"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "SMSG_TEST_BUILT = 0x1,")
expect_failures("a path differing only in separators is another file" 1 "src/t_TestMgr.cpp:1: character_test"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}"
    src/t_TestMgr.cpp "// character_test")
expect_failures("... and does not keep the other's allowance alive" 2 "src/t/Delete.cpp: allowed to spell character_test .*no longer needed"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/Delete.cpp "mgr.DeleteFromDB(g)," src/t/Opcodes.h "${T_DEFS}"
    src/t_Delete.cpp "${T_DELETE}")
expect_failures("an allowed file in another letter case" 2 "src/t/Delete.cpp: allowed on row 't' but does not exist .renamed, deleted, or its letter case differs"
    src/t/TestMgr.cpp "${T_OWNER}" src/t/delete.cpp "${T_DELETE}" src/t/Opcodes.h "${T_DEFS}")

list(LENGTH ROWS ROW_COUNT)
list(LENGTH ALL_NAMES NAME_COUNT)
list(LENGTH ALLOWANCES ALLOWANCE_COUNT)
list(LENGTH DEFINITION_SITES DEFINITION_COUNT)
if(ROW_COUNT EQUAL 0)
    message(FATAL_ERROR "StateOwnership: the table has no rows -- the gate would check nothing")
endif()

file(GLOB_RECURSE PRESENT_FILES LIST_DIRECTORIES false RELATIVE "${SOURCE_ROOT}" "${SOURCE_ROOT}/src/*")
set(SCANNED "")
foreach(FILE_REL IN LISTS PRESENT_FILES)
    if(NOT FILE_REL MATCHES "\\.([^./]+)$")
        continue()
    endif()
    if(NOT CMAKE_MATCH_1 IN_LIST SCAN_EXTENSIONS)
        continue()
    endif()
    set(EXCLUDED OFF)
    foreach(PREFIX IN LISTS SCAN_EXCLUDED)
        string(FIND "${FILE_REL}" "${PREFIX}" AT)
        if(AT EQUAL 0)
            set(EXCLUDED ON)
        endif()
    endforeach()
    if(NOT EXCLUDED)
        list(APPEND SCANNED "${FILE_REL}")
    endif()
endforeach()
list(LENGTH SCANNED SCANNED_COUNT)
if(SCANNED_COUNT EQUAL 0)
    message(FATAL_ERROR "StateOwnership: no source under ${SOURCE_ROOT}/src -- the gate would check nothing")
endif()

set(SELFTEST_MODE OFF)
evaluate(SCANNED FAILURES)

if(FAILURES)
    list(LENGTH FAILURES FAILURE_COUNT)
    string(REPLACE ";" "\n  " REPORT "${FAILURES}")
    message(FATAL_ERROR
        "A character manager's packets or tables are spelled outside the manager, or the table in "
        "src/tests/CheckStateOwnership.cmake is out of date (decoupling D4h) -- ${FAILURE_COUNT} failure(s):\n  ${REPORT}\n"
        "Build the packet or touch the rows through the owner's own methods. Only a whole-character or "
        "realm-level tool (a delete, the login holder, the character dump, a start-up cleanup) or a test "
        "or harness that observes the packet (classifies it by opcode, builds nothing) gets an allowance: "
        "add a state_allow() with its reason and the names it spells, and say why in the PR. "
        "An allowance that is no longer needed is removed, never kept.")
endif()

message(STATUS "state ownership: ${ROW_COUNT} rows, ${NAME_COUNT} names, ${ALLOWANCE_COUNT} allowances and "
    "${DEFINITION_COUNT} definition sites all still needed, no const_cast to a row type, "
    "${SCANNED_COUNT} files scanned, self-test OK")
