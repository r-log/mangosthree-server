# Tests are found by their names, so a PR that adds one edits no list: every file under src/tests whose name ends in
# Test.cpp (that case) is a test source, and any other .cpp there must be one of the helper sources named below, or
# configure stops.
# Each class's tests live under game/spells/classes/<class>/, mirroring the class's scripts (design/architecture.md section 9):
# <Class><Mechanic>Test.cpp in the spec folder of the mechanic file it tests, the class-wide ones in the class folder,
# a class's shared test helpers in <Class>TestHelpers.h there. The files the harness itself needs are listed by name
# below; they are not tests.
file(GLOB_RECURSE SRC_GRP_TESTS_ALL_CPP CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
set(SRC_GRP_TESTS_SOURCES ${SRC_GRP_TESTS_ALL_CPP})
list(FILTER SRC_GRP_TESTS_SOURCES INCLUDE REGEX "Test\\.cpp$")
file(GLOB SRC_GRP_TESTS_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/support/*.h)
file(GLOB_RECURSE SRC_GRP_TESTS_CLASS_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/game/spells/classes/*.h)

# The one place this file may name a *Test.cpp (CheckBuildPolicy reads this variable and nothing else): the socket
# tests open real sockets and run for minutes, so they compile only with WITH_NET_TESTS (never in CI).
set(TESTS_NAMED_SOURCES shared/net/GracefulCloseTest.cpp shared/net/NetworkStressTest.cpp)
if(NOT WITH_NET_TESTS)
    foreach(NAMED_TEST IN LISTS TESTS_NAMED_SOURCES)
        list(REMOVE_ITEM SRC_GRP_TESTS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/${NAMED_TEST})
    endforeach()
endif()

# The crypto tests (Crypto*, Srp6*) are slow and need realmd's Srp6.cpp, so they compile only with WITH_CRYPTO_TESTS.
if(NOT WITH_CRYPTO_TESTS)
    list(FILTER SRC_GRP_TESTS_SOURCES EXCLUDE REGEX "/(Crypto|Srp6)[^/]*$")
endif()

# What a .cpp here may be besides a test: the harness main, the item fixture, the test cooldowns, the crypto benchmark. Anything else (a
# misspelled FooTests.cpp or Foo_test.cpp would be skipped, and on Windows a differently cased name would differ from
# Linux) stops configure. Files of an option that is off are not asked about.
set(SRC_GRP_TESTS_HELPER_SOURCES support/main.cpp support/ItemFixture.cpp support/TestCooldowns.cpp support/CryptoBench.cpp)
set(SRC_GRP_TESTS_MISNAMED ${SRC_GRP_TESTS_ALL_CPP})
list(FILTER SRC_GRP_TESTS_MISNAMED EXCLUDE REGEX "Test\\.cpp$")
foreach(HELPER_SOURCE IN LISTS SRC_GRP_TESTS_HELPER_SOURCES)
    list(REMOVE_ITEM SRC_GRP_TESTS_MISNAMED ${CMAKE_CURRENT_SOURCE_DIR}/${HELPER_SOURCE})
endforeach()
if(NOT WITH_CRYPTO_TESTS)
    list(FILTER SRC_GRP_TESTS_MISNAMED EXCLUDE REGEX "/(Crypto|Srp6)[^/]*$")
endif()
if(SRC_GRP_TESTS_MISNAMED)
    message(FATAL_ERROR "A test source must be named <Something>Test.cpp (that spelling and case); support/main.cpp, "
                        "support/ItemFixture.cpp, support/TestCooldowns.cpp and support/CryptoBench.cpp are the only other .cpp files in src/tests. Rename or move: ${SRC_GRP_TESTS_MISNAMED}")
endif()

set(SRC_GRP_TESTS
    support/main.cpp
    support/ItemFixture.cpp
    support/TestCooldowns.cpp
    ${CMAKE_SOURCE_DIR}/src/tools/loadtest/src/Framing.cpp
    ${CMAKE_SOURCE_DIR}/src/tools/loadtest/src/TimeSync.cpp
    ${CMAKE_SOURCE_DIR}/src/tools/loadtest/src/Walker.cpp
    ${CMAKE_SOURCE_DIR}/src/tools/loadtest/src/Control.cpp
    ${CMAKE_SOURCE_DIR}/src/tools/loadtest/src/AckEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/tools/loadtest/src/Replay.cpp
    ${SRC_GRP_TESTS_SOURCES}
    ${SRC_GRP_TESTS_HEADERS}
    ${SRC_GRP_TESTS_CLASS_HEADERS})

# A class test at the old flat place would not be wanted there: configure stops on it.
file(GLOB STRAY_CLASS_TESTS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
     Mage*Test.cpp Warrior*Test.cpp Warlock*Test.cpp Priest*Test.cpp Druid*Test.cpp Rogue*Test.cpp Hunter*Test.cpp
     Paladin*Test.cpp Shaman*Test.cpp DeathKnight*Test.cpp)
if(STRAY_CLASS_TESTS)
    message(FATAL_ERROR "Class tests belong under src/tests/game/spells/classes/<class>/ (design/architecture.md section 9), "
                        "not in src/tests: ${STRAY_CLASS_TESTS}")
endif()

if(WITH_CRYPTO_TESTS)
    list(APPEND SRC_GRP_TESTS
        support/CryptoBench.cpp
        ${CMAKE_SOURCE_DIR}/src/realmd/Auth/Srp6.cpp)
endif()

source_group("tests" FILES ${SRC_GRP_TESTS})

add_executable(mangos_tests ${SRC_GRP_TESTS})

# MANGOS_TESTS_NO_PDB: link mangos_tests without a PDB, which saves link time on the Windows CI; the release package
# carries no PDB of it. The linker takes the last /DEBUG flag it is given, so this one overrides the build's.
if(MSVC AND MANGOS_TESTS_NO_PDB)
    target_link_options(mangos_tests PRIVATE $<$<CONFIG:Release>:/DEBUG:NONE>)
endif()

target_include_directories(mangos_tests
    PRIVATE
        # src/tests itself: the tests include support/TestHarness.h and the other shared test headers by their path from it.
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/src/realmd
        ${CMAKE_SOURCE_DIR}/src/tools/loadtest/src)

target_compile_definitions(mangos_tests PRIVATE MANGOS_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/goldens")

# Decoupling D7h. TickGuard::Strict() reaches this binary the long way, through shared_db's
# PUBLIC MANGOS_STRICT_TICK; this is the same option taking the short way, straight onto the
# test target. TickGuard_StrictMatchesTheBuildConfiguration compares the two, so a build
# configured to arm the guard cannot quietly end up with an unarmed one.
target_compile_definitions(mangos_tests
    PRIVATE $<$<BOOL:${MANGOS_STRICT_TICK}>:MANGOS_TESTS_STRICT_TICK_CONFIGURED>)

target_link_libraries(mangos_tests
    PRIVATE
        world
        scripts
        motion
        proto
        shared_db
        mangos_crypto
        extractor_client
        extractor_data
        Threads::Threads
)

get_target_property(MANGOS_TESTS_LINKS mangos_tests LINK_LIBRARIES)
if(NOT "world" IN_LIST MANGOS_TESTS_LINKS)
    message(FATAL_ERROR "mangos_tests no longer links the world library")
endif()

get_target_property(WORLD_LINKS world LINK_LIBRARIES)
string(FIND "${WORLD_LINKS}" "scripts_legacy" WORLD_LINKS_SCRIPTS)
if(NOT WORLD_LINKS_SCRIPTS EQUAL -1)
    message(FATAL_ERROR "the world library links scripts_legacy; mangosd links it and installs its ScriptHooks")
endif()

if(WITH_CRYPTO_TESTS)
    target_compile_definitions(mangos_tests PRIVATE MANGOS_CRYPTO_TESTS=1)

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|amd64" AND NOT MSVC)
        add_subdirectory(oracle)
        target_link_libraries(mangos_tests PRIVATE s2n_bignum_oracle)
        target_compile_definitions(mangos_tests PRIVATE MANGOS_CRYPTO_ORACLE=1)
    endif()
endif()

add_test(NAME mangos_tests COMMAND mangos_tests)

add_test(NAME cooldown_empty_event_callback
    COMMAND ${CMAKE_COMMAND}
        -DTESTS_EXE=$<TARGET_FILE:mangos_tests>
        -DCASE=SpellCooldownMgr_EmptyEventCallbackAsserts
        -DEXPECT=sendEvent
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckAbortCase.cmake)

add_test(NAME cooldown_empty_cleared_callback
    COMMAND ${CMAKE_COMMAND}
        -DTESTS_EXE=$<TARGET_FILE:mangos_tests>
        -DCASE=SpellCooldownMgr_EmptyClearedCallbackAsserts
        -DEXPECT=sendCleared
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckAbortCase.cmake)

add_test(NAME player_client_empty_callback
    COMMAND ${CMAKE_COMMAND}
        -DTESTS_EXE=$<TARGET_FILE:mangos_tests>
        -DCASE=PlayerClientPackets_EmptyCallbackAsserts
        -DEXPECT=sink
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckAbortCase.cmake)

add_test(NAME group_update_empty_callback
    COMMAND ${CMAKE_COMMAND}
        -DTESTS_EXE=$<TARGET_FILE:mangos_tests>
        -DCASE=GroupUpdateFacts_EmptyCallbackAsserts
        -DEXPECT=sink
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckAbortCase.cmake)

add_test(NAME group_update_no_callbacks
    COMMAND ${CMAKE_COMMAND}
        -DTESTS_EXE=$<TARGET_FILE:mangos_tests>
        -DCASE=GroupUpdateFacts_NoCallbacksAssert
        -DEXPECT=callbacks
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckAbortCase.cmake)

add_test(NAME spell_mod_empty_sink
    COMMAND ${CMAKE_COMMAND}
        -DTESTS_EXE=$<TARGET_FILE:mangos_tests>
        -DCASE=SpellModMgr_EmptySinkAsserts
        -DEXPECT=report
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckAbortCase.cmake)

add_test(NAME crypto_asm_twin
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckAsmTwin.cmake)

add_test(NAME proto_boundary
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckProtoBoundary.cmake)

add_test(NAME motion_boundary
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckMotionBoundary.cmake)

add_test(NAME header_reach
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckHeaderReach.cmake)

add_test(NAME session_seam COMMAND ${CMAKE_COMMAND} -DSOURCE_ROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckSessionSeam.cmake)

add_test(NAME sync_db COMMAND ${CMAKE_COMMAND} -DSOURCE_ROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckSyncDb.cmake)

# Decoupling D4a: no file in CheckManagerIsolation.cmake's MANAGER_FILES names the character class.
add_test(NAME manager_isolation
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckManagerIsolation.cmake)

# Decoupling D4h: a character manager's packets and tables are spelled only in the manager and in
# the files CheckStateOwnership.cmake's table allows, and each allowance only shrinks. The gate is
# table-driven: D4h's rows are reputation and achievement, and the D4k PRs add a row per manager.
add_test(NAME state_ownership
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckStateOwnership.cmake)

add_test(NAME warden_dormant_boundary
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckDormantWardenBoundary.cmake)

add_test(NAME crypto_is_ours
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckCryptoIsOurs.cmake)

add_test(NAME build_policy
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckBuildPolicy.cmake)

add_test(NAME spatial_boundary
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckSpatialBoundary.cmake)

add_test(NAME version_sources
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckVersionSources.cmake)

add_test(NAME opcode_denylist
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckOpcodeDenylist.cmake)

add_test(NAME motion_shim
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckMotionMasterShim.cmake)

add_test(NAME motion_blocked_masks
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckBlockedMasks.cmake)

add_test(NAME row_types
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckRowTypes.cmake)

add_test(NAME database_calls
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckDatabaseCalls.cmake)

add_test(NAME client_map_id
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckClientMapId.cmake)

add_test(NAME headless_console
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckHeadlessConsole.cmake)

add_test(NAME unit_forwarders
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckUnitForwarders.cmake)

add_test(NAME team_buff_drain
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckTeamBuffDrain.cmake)

add_test(NAME after_map_phase_drain
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckAfterMapPhaseDrain.cmake)

# No two include directories of game, mangos_tests, mangosd or scripts_legacy offer
# a header under the same spelling, so no include is resolved by directory order.
add_test(NAME include_collisions
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckIncludeCollisions.cmake)

find_package(Python3 COMPONENTS Interpreter QUIET)
add_test(NAME layout
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -DLAYOUT_PYTHON=${Python3_EXECUTABLE}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckLayout.cmake)

if(MSVC)
    get_filename_component(SCRIPT_SURFACE_LINKER_DIR "${CMAKE_LINKER}" DIRECTORY)
    find_program(SCRIPT_SURFACE_DUMPBIN NAMES dumpbin HINTS "${SCRIPT_SURFACE_LINKER_DIR}")
    set(SCRIPT_SURFACE_SYMBOL_FORMAT dumpbin)
    set(SCRIPT_SURFACE_SYMBOL_TOOL "${SCRIPT_SURFACE_DUMPBIN}")
else()
    set(SCRIPT_SURFACE_SYMBOL_FORMAT nm)
    set(SCRIPT_SURFACE_SYMBOL_TOOL "${CMAKE_NM}")
endif()
# The core libraries whose symbols a script may not use. The libraries of Harness/scenarios/ (src/game/CMakeLists.txt)
# hold what world held before them, so they are listed with it.
set(SCRIPT_SURFACE_CORE_LIBS "$<TARGET_FILE:world>")
foreach(HARNESS_LIB IN LISTS HARNESS_SCENARIO_LIBS)
    string(APPEND SCRIPT_SURFACE_CORE_LIBS "|$<TARGET_FILE:${HARNESS_LIB}>")
endforeach()
foreach(CORE_LIB session domain data persistence shared shared_db proto motion terrain mangos_crypto)
    string(APPEND SCRIPT_SURFACE_CORE_LIBS "|$<TARGET_FILE:${CORE_LIB}>")
endforeach()
add_test(NAME script_surface
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -DSCRIPT_SURFACE_PYTHON=${Python3_EXECUTABLE}
        -DSYMBOL_FORMAT=${SCRIPT_SURFACE_SYMBOL_FORMAT}
        -DSYMBOL_TOOL=${SCRIPT_SURFACE_SYMBOL_TOOL}
        "-DCORE_LIBS=${SCRIPT_SURFACE_CORE_LIBS}"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckScriptSurface.cmake)

add_test(NAME raw_rand
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -DRAW_RAND_PYTHON=${Python3_EXECUTABLE}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckRawRand.cmake)

add_test(NAME movement_writers
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_ROOT=${CMAKE_SOURCE_DIR}
        -DMOVEMENT_WRITERS_PYTHON=${Python3_EXECUTABLE}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckMovementWriters.cmake)

# Decoupling D5f (server #135), ratchet R-C: the campaign's downcast counter becomes a gate.
# subtype_sites is 0 after D5f and must stay 0 -- the `GetTypeId() == TYPEID_UNIT &&
# ((Creature*)x)->IsPet()` pattern is now a virtual call. The self-test entry keeps the
# counter itself honest, since the gate is only worth as much as its regexes. (Python3 is found
# above, for the layout gate.)
if(Python3_Interpreter_FOUND)
    add_test(NAME downcast_counter_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/downcast_count.py --self-test)

    # The core as the downcast ratchets read it: src/game and the scripts layer, without SD3 (src/scripts/legacy).
    set(CORE_SOURCE_DIRS ${CMAKE_SOURCE_DIR}/src/game ${CMAKE_SOURCE_DIR}/src/scripts/commands
        ${CMAKE_SOURCE_DIR}/src/scripts/dbscripts ${CMAKE_SOURCE_DIR}/src/scripts/dispatch
        ${CMAKE_SOURCE_DIR}/src/scripts/surface)
    add_test(NAME subtype_downcasts
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/downcast_count.py
            --gate subtype_sites=0 ${CORE_SOURCE_DIRS})

    add_test(NAME player_downcasts
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/downcast_count.py
            --gate c_style_player=0 ${CORE_SOURCE_DIRS})

    add_test(NAME creature_downcasts
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/downcast_count.py
            --gate c_style_creature=0 ${CORE_SOURCE_DIRS})

    add_test(NAME pet_downcasts
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/downcast_count.py
            --gate c_style_pet=0 ${CORE_SOURCE_DIRS})

    add_test(NAME total_downcasts
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/downcast_count.py
            --gate downcasts=507 ${CORE_SOURCE_DIRS})

    add_test(NAME const_casts
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/downcast_count.py
            --gate const_cast=0 ${CORE_SOURCE_DIRS})

    add_test(NAME static_downcasts
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/downcast_count.py
            --gate static_cast=2 ${CORE_SOURCE_DIRS})

    add_test(NAME dynamic_downcasts
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/downcast_count.py
            --gate dynamic_cast=12 ${CORE_SOURCE_DIRS})

    # Decoupling D7a: the synchronous-call inventory is a hint generator, not a ratchet, so
    # only its own scanner is gated -- an inventory that miscounts is worse than none.
    add_test(NAME sync_db_sites_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/sync_db_sites.py --self-test)

    # Decoupling D4a: the data-member counter (M1) every D4 PR reports.
    add_test(NAME member_counter_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/member_count.py --self-test)

    # Decoupling D4b: the method counter (R1) the D4 finish line is measured with.
    add_test(NAME method_counter_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/method_count.py --self-test)

    add_test(NAME player_methods
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/method_count.py --all --gate 890
            --class Player --header ${CMAKE_SOURCE_DIR}/src/game/entities/player/Player.h)

    add_test(NAME unit_methods
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/method_count.py --all --gate 417
            --class Unit --header ${CMAKE_SOURCE_DIR}/src/game/entities/unit/Unit.h)

    add_test(NAME unit_auras_methods
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/method_count.py --all --gate 135
            --class UnitAuras --header ${CMAKE_SOURCE_DIR}/src/game/entities/unit/UnitAuras.h)

    add_test(NAME unit_combat_methods
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/method_count.py --all --gate 110
            --class UnitCombat --header ${CMAKE_SOURCE_DIR}/src/game/entities/unit/UnitCombat.h)

    add_test(NAME unit_casting_methods
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/method_count.py --all --gate 42
            --class UnitCasting --header ${CMAKE_SOURCE_DIR}/src/game/entities/unit/UnitCasting.h)

    add_test(NAME world_session_methods
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/method_count.py --all --gate 150
            --class WorldSession --header ${CMAKE_SOURCE_DIR}/src/game/session/WorldSession.h)

    add_test(NAME object_mgr_methods
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/method_count.py --all --gate 233
            --class ObjectMgr --header ${CMAKE_SOURCE_DIR}/src/game/data/world/ObjectMgr.h)

    # Decoupling D4k: a character manager never stores a callback. The check reads the managers
    # from CheckManagerIsolation.cmake's MANAGER_FILES and walks their headers with the method
    # counter's class-scope scanner; it runs its own self-test first, and alone here as well.
    add_test(NAME stored_callbacks_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/stored_callbacks.py --self-test)

    add_test(NAME stored_callbacks
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/stored_callbacks.py
            --source-root ${CMAKE_SOURCE_DIR})

    # The layout gate's fixtures: a planted upward include, a stale list line, an unclassified
    # file and the rest fail; an allowed edge and a system include pass.
    add_test(NAME layout_gate_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/layout_gate.py --self-test)

    add_test(NAME case_labels_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/case_labels.py --self-test)

    add_test(NAME raw_rand_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/raw_rand.py --self-test)

    add_test(NAME script_surface_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/script_surface.py --self-test)

    add_test(NAME movement_writers_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/movement_writers.py --self-test)

    add_test(NAME player_sinks_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/player_sinks.py --self-test)

    add_test(NAME player_sinks
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/player_sinks.py
            --root ${CMAKE_SOURCE_DIR} --check)

    add_test(NAME domain_packets_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/domain_packets.py --self-test)

    add_test(NAME domain_packets
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/domain_packets.py
            --root ${CMAKE_SOURCE_DIR} --check)

    add_test(NAME class_logic_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/class_logic.py --self-test)

    add_test(NAME class_logic
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/class_logic.py
            --root ${CMAKE_SOURCE_DIR} --check
            --gate legacy_sites=42 --gate legacy_rows=1032 --gate family_mentions=35
            --gate icon_compares=29 --gate mask_literals=10 --gate family_switches=16
            --gate arms_mage=0 --gate arms_warrior=0 --gate arms_warlock=0 --gate arms_priest=0
            --gate arms_druid=0 --gate arms_rogue=0 --gate arms_hunter=0 --gate arms_paladin=0
            --gate arms_shaman=0 --gate arms_deathknight=0)

    add_test(NAME build_cost_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/reach_gate.py --self-test)

    add_test(NAME build_cost
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/reach_gate.py
            --root ${CMAKE_SOURCE_DIR} --check)

    add_test(NAME size_gate_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/size_gate.py --self-test)

    add_test(NAME size_gate
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/size_gate.py
            --root ${CMAKE_SOURCE_DIR} --check)

    add_test(NAME msvc_names_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_names.py --self-test)

    add_test(NAME msvc_names
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/msvc_names.py
            --root ${CMAKE_SOURCE_DIR} --check)

    add_test(NAME std_includes_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/std_includes.py --self-test)

    add_test(NAME std_includes
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/std_includes.py
            --root ${CMAKE_SOURCE_DIR} --check)

    add_test(NAME include_paths_selftest
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/include_paths.py --self-test)

    add_test(NAME include_paths
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/include_paths.py
            --root ${CMAKE_SOURCE_DIR} --check)
else()
    message(STATUS "Python3 interpreter not found: the downcast counter tests are skipped")
endif()

if(WIN32)
    get_filename_component(
        MANGOS_TEST_MYSQL_DLL_DIR "${MySQL_LIBRARY}" DIRECTORY)
    get_filename_component(
        MANGOS_TEST_MYSQL_DLL_NAME "${MySQL_LIBRARY}" NAME)
    string(REPLACE ".lib" ".dll" MANGOS_TEST_MYSQL_DLL_NAME
        "${MANGOS_TEST_MYSQL_DLL_NAME}")
    if(EXISTS "${MANGOS_TEST_MYSQL_DLL_DIR}/${MANGOS_TEST_MYSQL_DLL_NAME}")
        add_custom_command(TARGET mangos_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${MANGOS_TEST_MYSQL_DLL_DIR}/${MANGOS_TEST_MYSQL_DLL_NAME}"
                "$<TARGET_FILE_DIR:mangos_tests>")
    endif()
endif()
