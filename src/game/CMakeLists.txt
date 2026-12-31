file(GLOB SRC_GRP_AHBOT AuctionHouseBot/*.cpp AuctionHouseBot/*.h)
source_group("AhBot" FILES ${SRC_GRP_AHBOT})

file(GLOB SRC_GRP_AI ai/*.cpp ai/*.h)
source_group("AI" FILES ${SRC_GRP_AI})

file(GLOB SRC_GRP_APP app/*.cpp app/*.h)
source_group("App" FILES ${SRC_GRP_APP})

file(GLOB SRC_GRP_BATTLEGROUND pvp/battleground/*.cpp pvp/battleground/*.h)
source_group("PvP\\BattleGround" FILES ${SRC_GRP_BATTLEGROUND})

file(GLOB SRC_GRP_COMBAT combat/*.cpp combat/*.h)
source_group("Combat" FILES ${SRC_GRP_COMBAT})

file(GLOB SRC_GRP_DATA_STORES data/stores/*.cpp data/stores/*.h)
source_group("Data\\Stores" FILES ${SRC_GRP_DATA_STORES})

file(GLOB SRC_GRP_DATA_RECORDS data/records/*.cpp data/records/*.h)
source_group("Data\\Records" FILES ${SRC_GRP_DATA_RECORDS})

file(GLOB SRC_GRP_DATA_HOOKS data/hooks/*.cpp data/hooks/*.h)
source_group("Data\\Hooks" FILES ${SRC_GRP_DATA_HOOKS})

file(GLOB SRC_GRP_DATA_DBC data/dbc/*.cpp data/dbc/*.h)
source_group("Data\\DBC" FILES ${SRC_GRP_DATA_DBC})

file(GLOB SRC_GRP_DATA_WORLD data/world/*.cpp data/world/*.h)
source_group("Data\\World" FILES ${SRC_GRP_DATA_WORLD})

file(GLOB SRC_GRP_ECONOMY economy/*.cpp economy/*.h)
source_group("Economy" FILES ${SRC_GRP_ECONOMY})

file(GLOB SRC_GRP_ENTITIES_CORPSE entities/corpse/*.cpp entities/corpse/*.h)
source_group("Entities\\Corpse" FILES ${SRC_GRP_ENTITIES_CORPSE})

file(GLOB SRC_GRP_ENTITIES_CREATURE entities/creature/*.cpp entities/creature/*.h)
source_group("Entities\\Creature" FILES ${SRC_GRP_ENTITIES_CREATURE})

file(GLOB SRC_GRP_ENTITIES_GAMEOBJECT entities/gameobject/*.cpp entities/gameobject/*.h)
source_group("Entities\\GameObject" FILES ${SRC_GRP_ENTITIES_GAMEOBJECT})

file(GLOB SRC_GRP_ENTITIES_ITEM entities/item/*.cpp entities/item/*.h)
source_group("Entities\\Item" FILES ${SRC_GRP_ENTITIES_ITEM})

file(GLOB SRC_GRP_ENTITIES_OBJECT entities/object/*.cpp entities/object/*.h)
source_group("Entities\\Object" FILES ${SRC_GRP_ENTITIES_OBJECT})

file(GLOB SRC_GRP_ENTITIES_MOTION entities/motion/*.cpp entities/motion/*.h)
source_group("Entities\\Motion" FILES ${SRC_GRP_ENTITIES_MOTION})

file(GLOB SRC_GRP_ENTITIES_PLAYER entities/player/*.cpp entities/player/*.h)
source_group("Entities\\Player" FILES ${SRC_GRP_ENTITIES_PLAYER})

file(GLOB SRC_GRP_ENTITIES_PLAYER_ACHIEVEMENTS entities/player/achievements/*.cpp entities/player/achievements/*.h)
source_group("Entities\\Player\\Achievements" FILES ${SRC_GRP_ENTITIES_PLAYER_ACHIEVEMENTS})

file(GLOB SRC_GRP_ENTITIES_PLAYER_ARCHAEOLOGY entities/player/archaeology/*.cpp entities/player/archaeology/*.h)
source_group("Entities\\Player\\Archaeology" FILES ${SRC_GRP_ENTITIES_PLAYER_ARCHAEOLOGY})

file(GLOB SRC_GRP_ENTITIES_PLAYER_COMBAT entities/player/combat/*.cpp entities/player/combat/*.h)
source_group("Entities\\Player\\Combat" FILES ${SRC_GRP_ENTITIES_PLAYER_COMBAT})

file(GLOB SRC_GRP_ENTITIES_PLAYER_INTERACTION entities/player/interaction/*.cpp entities/player/interaction/*.h)
source_group("Entities\\Player\\Interaction" FILES ${SRC_GRP_ENTITIES_PLAYER_INTERACTION})

file(GLOB SRC_GRP_ENTITIES_PLAYER_INVENTORY entities/player/inventory/*.cpp entities/player/inventory/*.h)
source_group("Entities\\Player\\Inventory" FILES ${SRC_GRP_ENTITIES_PLAYER_INVENTORY})

file(GLOB SRC_GRP_ENTITIES_PLAYER_PERSISTENCE entities/player/persistence/*.cpp entities/player/persistence/*.h)
source_group("Entities\\Player\\Persistence" FILES ${SRC_GRP_ENTITIES_PLAYER_PERSISTENCE})

file(GLOB SRC_GRP_ENTITIES_PLAYER_PETS entities/player/pets/*.cpp entities/player/pets/*.h)
source_group("Entities\\Player\\Pets" FILES ${SRC_GRP_ENTITIES_PLAYER_PETS})

file(GLOB SRC_GRP_ENTITIES_PLAYER_PVP entities/player/pvp/*.cpp entities/player/pvp/*.h)
source_group("Entities\\Player\\PvP" FILES ${SRC_GRP_ENTITIES_PLAYER_PVP})

file(GLOB SRC_GRP_ENTITIES_PLAYER_QUESTS entities/player/quests/*.cpp entities/player/quests/*.h)
source_group("Entities\\Player\\Quests" FILES ${SRC_GRP_ENTITIES_PLAYER_QUESTS})

file(GLOB SRC_GRP_ENTITIES_PLAYER_SOCIAL entities/player/social/*.cpp entities/player/social/*.h)
source_group("Entities\\Player\\Social" FILES ${SRC_GRP_ENTITIES_PLAYER_SOCIAL})

file(GLOB SRC_GRP_ENTITIES_PLAYER_SPELLS entities/player/spells/*.cpp entities/player/spells/*.h)
source_group("Entities\\Player\\Spells" FILES ${SRC_GRP_ENTITIES_PLAYER_SPELLS})

file(GLOB SRC_GRP_ENTITIES_PLAYER_TALENTS entities/player/talents/*.cpp entities/player/talents/*.h)
source_group("Entities\\Player\\Talents" FILES ${SRC_GRP_ENTITIES_PLAYER_TALENTS})

file(GLOB SRC_GRP_ENTITIES_PLAYER_WORLD entities/player/world/*.cpp entities/player/world/*.h)
source_group("Entities\\Player\\World" FILES ${SRC_GRP_ENTITIES_PLAYER_WORLD})

file(GLOB SRC_GRP_ENTITIES_UNIT entities/unit/*.cpp entities/unit/*.h)
source_group("Entities\\Unit" FILES ${SRC_GRP_ENTITIES_UNIT})

file(GLOB SRC_GRP_MAP_THREAD maps/*.cpp maps/*.h)
source_group("Map Threading" FILES ${SRC_GRP_MAP_THREAD})

file(GLOB SRC_GRP_MAP_GRID maps/grid/*.cpp maps/grid/*.h)
source_group("Map Grid" FILES ${SRC_GRP_MAP_GRID})

file(GLOB_RECURSE SRC_GRP_HARNESS Harness/*.cpp Harness/*.h)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/Harness PREFIX "Harness" FILES ${SRC_GRP_HARNESS})

# A class's scenario files live under Harness/scenarios/<class>/ (design/architecture.md section 9); configure stops
# on one at the old flat place.
file(GLOB STRAY_CLASS_SCENARIOS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/Harness
     Harness/ScenariosMage*.cpp Harness/ScenariosWarrior*.cpp Harness/ScenariosWarlock*.cpp
     Harness/ScenariosPriest*.cpp Harness/ScenariosDruid*.cpp Harness/ScenariosRogue*.cpp Harness/ScenariosHunter*.cpp
     Harness/ScenariosPaladin*.cpp Harness/ScenariosShaman*.cpp Harness/ScenariosDeathKnight*.cpp)
if(STRAY_CLASS_SCENARIOS)
    message(FATAL_ERROR "Class scenario files belong under src/game/Harness/scenarios/<class>/ "
                        "(design/architecture.md section 9), not in Harness/: ${STRAY_CLASS_SCENARIOS}")
endif()

file(GLOB SRC_GRP_OUTDOOR_PVP pvp/outdoor/*.cpp pvp/outdoor/*.h)
source_group("PvP\\Outdoor" FILES ${SRC_GRP_OUTDOOR_PVP})

file(GLOB SRC_GRP_PERSISTENCE persistence/*.cpp persistence/*.h)
source_group("Persistence" FILES ${SRC_GRP_PERSISTENCE})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS persistence/characters/*.cpp persistence/characters/*.h)
source_group("Persistence\\Characters" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_ACCOUNT persistence/characters/account/*.cpp persistence/characters/account/*.h)
source_group("Persistence\\Characters\\Account" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_ACCOUNT})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_ACHIEVEMENTS persistence/characters/achievements/*.cpp persistence/characters/achievements/*.h)
source_group("Persistence\\Characters\\Achievements" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_ACHIEVEMENTS})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_ECONOMY persistence/characters/economy/*.cpp persistence/characters/economy/*.h)
source_group("Persistence\\Characters\\Economy" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_ECONOMY})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_EVENTS persistence/characters/events/*.cpp persistence/characters/events/*.h)
source_group("Persistence\\Characters\\Events" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_EVENTS})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_INVENTORY persistence/characters/inventory/*.cpp persistence/characters/inventory/*.h)
source_group("Persistence\\Characters\\Inventory" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_INVENTORY})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_MAIL persistence/characters/mail/*.cpp persistence/characters/mail/*.h)
source_group("Persistence\\Characters\\Mail" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_MAIL})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_MAPS persistence/characters/maps/*.cpp persistence/characters/maps/*.h)
source_group("Persistence\\Characters\\Maps" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_MAPS})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_PETS persistence/characters/pets/*.cpp persistence/characters/pets/*.h)
source_group("Persistence\\Characters\\Pets" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_PETS})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_PVP persistence/characters/pvp/*.cpp persistence/characters/pvp/*.h)
source_group("Persistence\\Characters\\Pvp" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_PVP})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_QUESTS persistence/characters/quests/*.cpp persistence/characters/quests/*.h)
source_group("Persistence\\Characters\\Quests" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_QUESTS})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_SOCIAL persistence/characters/social/*.cpp persistence/characters/social/*.h)
source_group("Persistence\\Characters\\Social" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_SOCIAL})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_SPELLS persistence/characters/spells/*.cpp persistence/characters/spells/*.h)
source_group("Persistence\\Characters\\Spells" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_SPELLS})

file(GLOB SRC_GRP_PERSISTENCE_CHARACTERS_TALENTS persistence/characters/talents/*.cpp persistence/characters/talents/*.h)
source_group("Persistence\\Characters\\Talents" FILES ${SRC_GRP_PERSISTENCE_CHARACTERS_TALENTS})

file(GLOB SRC_GRP_PERSISTENCE_LOGIN persistence/login/*.cpp persistence/login/*.h)
source_group("Persistence\\Login" FILES ${SRC_GRP_PERSISTENCE_LOGIN})

file(GLOB SRC_GRP_PERSISTENCE_WORLD persistence/world/*.cpp persistence/world/*.h)
source_group("Persistence\\World" FILES ${SRC_GRP_PERSISTENCE_WORLD})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_ACHIEVEMENTS persistence/world/achievements/*.cpp persistence/world/achievements/*.h)
source_group("Persistence\\World\\Achievements" FILES ${SRC_GRP_PERSISTENCE_WORLD_ACHIEVEMENTS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_AI persistence/world/ai/*.cpp persistence/world/ai/*.h)
source_group("Persistence\\World\\AI" FILES ${SRC_GRP_PERSISTENCE_WORLD_AI})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_ARCHAEOLOGY persistence/world/archaeology/*.cpp persistence/world/archaeology/*.h)
source_group("Persistence\\World\\Archaeology" FILES ${SRC_GRP_PERSISTENCE_WORLD_ARCHAEOLOGY})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_CREATURES persistence/world/creatures/*.cpp persistence/world/creatures/*.h)
source_group("Persistence\\World\\Creatures" FILES ${SRC_GRP_PERSISTENCE_WORLD_CREATURES})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_ECONOMY persistence/world/economy/*.cpp persistence/world/economy/*.h)
source_group("Persistence\\World\\Economy" FILES ${SRC_GRP_PERSISTENCE_WORLD_ECONOMY})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_EVENTS persistence/world/events/*.cpp persistence/world/events/*.h)
source_group("Persistence\\World\\Events" FILES ${SRC_GRP_PERSISTENCE_WORLD_EVENTS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_GAMEOBJECTS persistence/world/gameobjects/*.cpp persistence/world/gameobjects/*.h)
source_group("Persistence\\World\\Gameobjects" FILES ${SRC_GRP_PERSISTENCE_WORLD_GAMEOBJECTS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_ITEMS persistence/world/items/*.cpp persistence/world/items/*.h)
source_group("Persistence\\World\\Items" FILES ${SRC_GRP_PERSISTENCE_WORLD_ITEMS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_LOCALES persistence/world/locales/*.cpp persistence/world/locales/*.h)
source_group("Persistence\\World\\Locales" FILES ${SRC_GRP_PERSISTENCE_WORLD_LOCALES})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_MAPS persistence/world/maps/*.cpp persistence/world/maps/*.h)
source_group("Persistence\\World\\Maps" FILES ${SRC_GRP_PERSISTENCE_WORLD_MAPS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_NPCS persistence/world/npcs/*.cpp persistence/world/npcs/*.h)
source_group("Persistence\\World\\NPCs" FILES ${SRC_GRP_PERSISTENCE_WORLD_NPCS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_PLAYERS persistence/world/players/*.cpp persistence/world/players/*.h)
source_group("Persistence\\World\\Players" FILES ${SRC_GRP_PERSISTENCE_WORLD_PLAYERS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_POOLS persistence/world/pools/*.cpp persistence/world/pools/*.h)
source_group("Persistence\\World\\Pools" FILES ${SRC_GRP_PERSISTENCE_WORLD_POOLS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_PVP persistence/world/pvp/*.cpp persistence/world/pvp/*.h)
source_group("Persistence\\World\\Pvp" FILES ${SRC_GRP_PERSISTENCE_WORLD_PVP})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_QUESTS persistence/world/quests/*.cpp persistence/world/quests/*.h)
source_group("Persistence\\World\\Quests" FILES ${SRC_GRP_PERSISTENCE_WORLD_QUESTS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_REPUTATION persistence/world/reputation/*.cpp persistence/world/reputation/*.h)
source_group("Persistence\\World\\Reputation" FILES ${SRC_GRP_PERSISTENCE_WORLD_REPUTATION})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_SPAWNS persistence/world/spawns/*.cpp persistence/world/spawns/*.h)
source_group("Persistence\\World\\Spawns" FILES ${SRC_GRP_PERSISTENCE_WORLD_SPAWNS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_SPELLS persistence/world/spells/*.cpp persistence/world/spells/*.h)
source_group("Persistence\\World\\Spells" FILES ${SRC_GRP_PERSISTENCE_WORLD_SPELLS})

file(GLOB SRC_GRP_PERSISTENCE_WORLD_WAYPOINTS persistence/world/waypoints/*.cpp persistence/world/waypoints/*.h)
source_group("Persistence\\World\\Waypoints" FILES ${SRC_GRP_PERSISTENCE_WORLD_WAYPOINTS})

add_library(persistence STATIC
    ${SRC_GRP_PERSISTENCE}
    ${SRC_GRP_PERSISTENCE_CHARACTERS}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_ACCOUNT}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_ACHIEVEMENTS}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_ECONOMY}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_EVENTS}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_INVENTORY}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_MAIL}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_MAPS}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_PETS}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_PVP}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_QUESTS}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_SOCIAL}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_SPELLS}
    ${SRC_GRP_PERSISTENCE_CHARACTERS_TALENTS}
    ${SRC_GRP_PERSISTENCE_LOGIN}
    ${SRC_GRP_PERSISTENCE_WORLD}
    ${SRC_GRP_PERSISTENCE_WORLD_ACHIEVEMENTS}
    ${SRC_GRP_PERSISTENCE_WORLD_AI}
    ${SRC_GRP_PERSISTENCE_WORLD_ARCHAEOLOGY}
    ${SRC_GRP_PERSISTENCE_WORLD_CREATURES}
    ${SRC_GRP_PERSISTENCE_WORLD_ECONOMY}
    ${SRC_GRP_PERSISTENCE_WORLD_EVENTS}
    ${SRC_GRP_PERSISTENCE_WORLD_GAMEOBJECTS}
    ${SRC_GRP_PERSISTENCE_WORLD_ITEMS}
    ${SRC_GRP_PERSISTENCE_WORLD_LOCALES}
    ${SRC_GRP_PERSISTENCE_WORLD_MAPS}
    ${SRC_GRP_PERSISTENCE_WORLD_NPCS}
    ${SRC_GRP_PERSISTENCE_WORLD_PLAYERS}
    ${SRC_GRP_PERSISTENCE_WORLD_POOLS}
    ${SRC_GRP_PERSISTENCE_WORLD_PVP}
    ${SRC_GRP_PERSISTENCE_WORLD_QUESTS}
    ${SRC_GRP_PERSISTENCE_WORLD_REPUTATION}
    ${SRC_GRP_PERSISTENCE_WORLD_SPAWNS}
    ${SRC_GRP_PERSISTENCE_WORLD_SPELLS}
    ${SRC_GRP_PERSISTENCE_WORLD_WAYPOINTS}
)

target_include_directories(persistence
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

if(MSVC)
    target_compile_options(persistence PRIVATE /permissive-)
endif()

target_link_libraries(persistence
    PUBLIC
        shared_db
)

file(GLOB SRC_GRP_SESSION session/*.cpp session/*.h)
source_group("Session" FILES ${SRC_GRP_SESSION})

file(GLOB SRC_GRP_SESSION_HANDLERS_COMBAT session/handlers/combat/*.cpp session/handlers/combat/*.h)
source_group("Session\\Handlers\\Combat" FILES ${SRC_GRP_SESSION_HANDLERS_COMBAT})

file(GLOB SRC_GRP_SESSION_HANDLERS_CONNECTION session/handlers/connection/*.cpp session/handlers/connection/*.h)
source_group("Session\\Handlers\\Connection" FILES ${SRC_GRP_SESSION_HANDLERS_CONNECTION})

file(GLOB SRC_GRP_SESSION_HANDLERS_ECONOMY session/handlers/economy/*.cpp session/handlers/economy/*.h)
source_group("Session\\Handlers\\Economy" FILES ${SRC_GRP_SESSION_HANDLERS_ECONOMY})

file(GLOB SRC_GRP_SESSION_HANDLERS_ENTITIES session/handlers/entities/*.cpp session/handlers/entities/*.h)
source_group("Session\\Handlers\\Entities" FILES ${SRC_GRP_SESSION_HANDLERS_ENTITIES})

file(GLOB SRC_GRP_SESSION_HANDLERS_MAPS session/handlers/maps/*.cpp session/handlers/maps/*.h)
source_group("Session\\Handlers\\Maps" FILES ${SRC_GRP_SESSION_HANDLERS_MAPS})

file(GLOB SRC_GRP_SESSION_HANDLERS_PVP session/handlers/pvp/*.cpp session/handlers/pvp/*.h)
source_group("Session\\Handlers\\Pvp" FILES ${SRC_GRP_SESSION_HANDLERS_PVP})

file(GLOB SRC_GRP_SESSION_HANDLERS_SOCIAL session/handlers/social/*.cpp session/handlers/social/*.h)
source_group("Session\\Handlers\\Social" FILES ${SRC_GRP_SESSION_HANDLERS_SOCIAL})

file(GLOB SRC_GRP_SESSION_HANDLERS_SPELLS session/handlers/spells/*.cpp session/handlers/spells/*.h)
source_group("Session\\Handlers\\Spells" FILES ${SRC_GRP_SESSION_HANDLERS_SPELLS})

file(GLOB SRC_GRP_SESSION_PACKETS session/packets/*.cpp session/packets/*.h)
source_group("Session\\Packets" FILES ${SRC_GRP_SESSION_PACKETS})

file(GLOB SRC_GRP_SESSION_PACKETS_CHAT session/packets/chat/*.cpp session/packets/chat/*.h)
source_group("Session\\Packets\\Chat" FILES ${SRC_GRP_SESSION_PACKETS_CHAT})

file(GLOB SRC_GRP_SESSION_PACKETS_COMBAT session/packets/combat/*.cpp session/packets/combat/*.h)
source_group("Session\\Packets\\Combat" FILES ${SRC_GRP_SESSION_PACKETS_COMBAT})

file(GLOB SRC_GRP_SESSION_PACKETS_ECONOMY session/packets/economy/*.cpp session/packets/economy/*.h)
source_group("Session\\Packets\\Economy" FILES ${SRC_GRP_SESSION_PACKETS_ECONOMY})

file(GLOB SRC_GRP_SESSION_PACKETS_ENTITIES session/packets/entities/*.cpp session/packets/entities/*.h)
source_group("Session\\Packets\\Entities" FILES ${SRC_GRP_SESSION_PACKETS_ENTITIES})

file(GLOB SRC_GRP_SESSION_PACKETS_MAPS session/packets/maps/*.cpp session/packets/maps/*.h)
source_group("Session\\Packets\\Maps" FILES ${SRC_GRP_SESSION_PACKETS_MAPS})

file(GLOB SRC_GRP_SESSION_PACKETS_PVP session/packets/pvp/*.cpp session/packets/pvp/*.h)
source_group("Session\\Packets\\Pvp" FILES ${SRC_GRP_SESSION_PACKETS_PVP})

file(GLOB SRC_GRP_SESSION_PACKETS_QUESTS session/packets/quests/*.cpp session/packets/quests/*.h)
source_group("Session\\Packets\\Quests" FILES ${SRC_GRP_SESSION_PACKETS_QUESTS})

file(GLOB SRC_GRP_SESSION_PACKETS_SOCIAL session/packets/social/*.cpp session/packets/social/*.h)
source_group("Session\\Packets\\Social" FILES ${SRC_GRP_SESSION_PACKETS_SOCIAL})

file(GLOB SRC_GRP_SESSION_PACKETS_SPELLS session/packets/spells/*.cpp session/packets/spells/*.h)
source_group("Session\\Packets\\Spells" FILES ${SRC_GRP_SESSION_PACKETS_SPELLS})

file(GLOB_RECURSE SRC_GRP_SOCIAL social/*.cpp social/*.h)
source_group("Social" FILES ${SRC_GRP_SOCIAL})

file(GLOB SRC_GRP_SPELLS spells/*.cpp spells/*.h)
source_group("Spells" FILES ${SRC_GRP_SPELLS})

file(GLOB SRC_GRP_SPELLS_AURAS spells/auras/*.cpp spells/auras/*.h)
source_group("Spells\\Auras" FILES ${SRC_GRP_SPELLS_AURAS})

# Each class's folder and its spec folders (spells/classes/<class>/<spec>/), shown as they lie on disk.
file(GLOB_RECURSE SRC_GRP_SPELLS_CLASSES spells/classes/*.cpp spells/classes/*.h)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/spells/classes PREFIX "Spells\\Classes" FILES ${SRC_GRP_SPELLS_CLASSES})

file(GLOB SRC_GRP_SPELLS_DATA spells/data/*.cpp spells/data/*.h)
source_group("Spells\\Data" FILES ${SRC_GRP_SPELLS_DATA})

file(GLOB SRC_GRP_SPELLS_DATA_TABLES spells/data/tables/*.cpp spells/data/tables/*.h)
source_group("Spells\\Data\\Tables" FILES ${SRC_GRP_SPELLS_DATA_TABLES})

file(GLOB SRC_GRP_SPELLS_HANDLERS spells/handlers/*.cpp spells/handlers/*.h)
source_group("Spells\\Handlers" FILES ${SRC_GRP_SPELLS_HANDLERS})

file(GLOB SRC_GRP_SPELLS_HOOKS spells/hooks/*.cpp spells/hooks/*.h)
source_group("Spells\\Hooks" FILES ${SRC_GRP_SPELLS_HOOKS})

file(GLOB SRC_GRP_SPELLS_PIPELINE spells/pipeline/*.cpp spells/pipeline/*.h)
source_group("Spells\\Pipeline" FILES ${SRC_GRP_SPELLS_PIPELINE})

# Writes OUTPUT from TEMPLATE with configure_file (@ONLY), which rewrites it only when its text changes:
# @SOURCE_FILE_LINES@ becomes one "<MACRO>(<stem>)" line for each of the remaining arguments whose file name matches
# PATTERN, <stem> being the pattern's first capture, in file-name order. The file that includes OUTPUT declares and
# calls one function per stem, so a source file the folder's glob finds needs no line anywhere else.
function(write_source_file_list TEMPLATE OUTPUT MACRO PATTERN)
    set(STEMS "")
    foreach(SOURCE IN LISTS ARGN)
        get_filename_component(SOURCE_NAME "${SOURCE}" NAME)
        if(SOURCE_NAME MATCHES "${PATTERN}")
            list(APPEND STEMS "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    list(SORT STEMS)
    set(SOURCE_FILE_LINES "")
    foreach(STEM IN LISTS STEMS)
        string(APPEND SOURCE_FILE_LINES "${MACRO}(${STEM})\n")
    endforeach()
    configure_file("${TEMPLATE}" "${OUTPUT}" @ONLY)
endfunction()

# Every Scenarios<Topic>.cpp under Harness/, in any folder below it, registers its scenarios through
# Harness::Register<Topic>Scenarios, which Harness.cpp calls from this list (the world target's generated directory).
write_source_file_list(Harness/HarnessScenarioFiles.inc.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/HarnessScenarioFiles.inc
    HARNESS_SCENARIO_FILE "^Scenarios([A-Za-z0-9_]+)\\.cpp$" ${SRC_GRP_HARNESS})

# Every class folder spells/classes/<class>/ (lower case, the family's spelling): each .cpp under it but <Class>.cpp,
# <Mechanic>.cpp in the class folder or in a folder below it (a spec folder, pets/), registers its rows through
# <Class>::Register<Mechanic>, which <Class>.cpp calls from generated/<Class>ScriptFiles.inc (the domain target's
# generated directory), written here from ClassScriptFiles.inc.in. A mechanic's file name is unique within its class.
# A new class folder needs no line here, unless its class name is not the folder name with a capital first letter (as
# deathknight -> DeathKnight, below): that one folder name needs a line for its class name.
file(GLOB CLASS_SCRIPT_FOLDERS LIST_DIRECTORIES true RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/spells/classes
     ${CMAKE_CURRENT_SOURCE_DIR}/spells/classes/*)
foreach(CLASS_FOLDER IN LISTS CLASS_SCRIPT_FOLDERS)
    if(NOT IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/spells/classes/${CLASS_FOLDER})
        continue()
    endif()
    string(SUBSTRING ${CLASS_FOLDER} 0 1 CLASS_INITIAL)
    string(TOUPPER ${CLASS_INITIAL} CLASS_INITIAL)
    string(SUBSTRING ${CLASS_FOLDER} 1 -1 CLASS_REST)
    set(CLASS_NAME "${CLASS_INITIAL}${CLASS_REST}")
    if(CLASS_FOLDER STREQUAL "deathknight")
        set(CLASS_NAME "DeathKnight")
    endif()
    file(GLOB_RECURSE CLASS_SCRIPT_SOURCES spells/classes/${CLASS_FOLDER}/*.cpp)
    list(FILTER CLASS_SCRIPT_SOURCES EXCLUDE REGEX "/${CLASS_FOLDER}/${CLASS_NAME}\\.cpp$")
    write_source_file_list(spells/classes/ClassScriptFiles.inc.in
        ${CMAKE_CURRENT_BINARY_DIR}/generated/${CLASS_NAME}ScriptFiles.inc
        CLASS_SCRIPT_FILE "^([A-Za-z0-9_]+)\\.cpp$" ${CLASS_SCRIPT_SOURCES})
endforeach()

add_library(data STATIC
    ${SRC_GRP_DATA_STORES}
    ${SRC_GRP_DATA_RECORDS}
    ${SRC_GRP_DATA_HOOKS}
    ${SRC_GRP_DATA_DBC}
    ${SRC_GRP_DATA_WORLD}
    ${SRC_GRP_SPELLS_DATA}
    ${SRC_GRP_SPELLS_DATA_TABLES}
)

target_include_directories(data
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

if(MSVC)
    target_compile_options(data PRIVATE /permissive-)
endif()

target_link_libraries(data
    PUBLIC
        persistence
)

add_library(domain STATIC
    ${SRC_GRP_AI}
    ${SRC_GRP_BATTLEGROUND}
    ${SRC_GRP_COMBAT}
    ${SRC_GRP_ECONOMY}
    ${SRC_GRP_ENTITIES_CORPSE}
    ${SRC_GRP_ENTITIES_CREATURE}
    ${SRC_GRP_ENTITIES_GAMEOBJECT}
    ${SRC_GRP_ENTITIES_ITEM}
    ${SRC_GRP_ENTITIES_MOTION}
    ${SRC_GRP_ENTITIES_OBJECT}
    ${SRC_GRP_ENTITIES_PLAYER}
    ${SRC_GRP_ENTITIES_PLAYER_ACHIEVEMENTS}
    ${SRC_GRP_ENTITIES_PLAYER_ARCHAEOLOGY}
    ${SRC_GRP_ENTITIES_PLAYER_COMBAT}
    ${SRC_GRP_ENTITIES_PLAYER_INTERACTION}
    ${SRC_GRP_ENTITIES_PLAYER_INVENTORY}
    ${SRC_GRP_ENTITIES_PLAYER_PERSISTENCE}
    ${SRC_GRP_ENTITIES_PLAYER_PETS}
    ${SRC_GRP_ENTITIES_PLAYER_PVP}
    ${SRC_GRP_ENTITIES_PLAYER_QUESTS}
    ${SRC_GRP_ENTITIES_PLAYER_SOCIAL}
    ${SRC_GRP_ENTITIES_PLAYER_SPELLS}
    ${SRC_GRP_ENTITIES_PLAYER_TALENTS}
    ${SRC_GRP_ENTITIES_PLAYER_WORLD}
    ${SRC_GRP_ENTITIES_UNIT}
    ${SRC_GRP_MAP_GRID}
    ${SRC_GRP_MAP_THREAD}
    ${SRC_GRP_OUTDOOR_PVP}
    ${SRC_GRP_SOCIAL}
    ${SRC_GRP_SPELLS}
    ${SRC_GRP_SPELLS_AURAS}
    ${SRC_GRP_SPELLS_CLASSES}
    ${SRC_GRP_SPELLS_HANDLERS}
    ${SRC_GRP_SPELLS_HOOKS}
    ${SRC_GRP_SPELLS_PIPELINE}
)

target_include_directories(domain
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# The <Class>ScriptFiles.inc lists, written above.
target_include_directories(domain
    PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}/generated
)

if(MSVC)
    target_compile_options(domain PRIVATE /permissive-)
endif()

target_link_libraries(domain
    PUBLIC
        data
        persistence
        terrain
        geometry
        shared_db
        motion
        RecastNavigation::Detour
        ZLIB::ZLIB
)

if(PCH)
    add_cxx_pch(domain pchdomain.h)
endif()

add_library(session STATIC
    ${SRC_GRP_SESSION}
    ${SRC_GRP_SESSION_HANDLERS_COMBAT}
    ${SRC_GRP_SESSION_HANDLERS_CONNECTION}
    ${SRC_GRP_SESSION_HANDLERS_ECONOMY}
    ${SRC_GRP_SESSION_HANDLERS_ENTITIES}
    ${SRC_GRP_SESSION_HANDLERS_MAPS}
    ${SRC_GRP_SESSION_HANDLERS_PVP}
    ${SRC_GRP_SESSION_HANDLERS_SOCIAL}
    ${SRC_GRP_SESSION_HANDLERS_SPELLS}
    ${SRC_GRP_SESSION_PACKETS}
    ${SRC_GRP_SESSION_PACKETS_CHAT}
    ${SRC_GRP_SESSION_PACKETS_COMBAT}
    ${SRC_GRP_SESSION_PACKETS_ECONOMY}
    ${SRC_GRP_SESSION_PACKETS_ENTITIES}
    ${SRC_GRP_SESSION_PACKETS_MAPS}
    ${SRC_GRP_SESSION_PACKETS_PVP}
    ${SRC_GRP_SESSION_PACKETS_QUESTS}
    ${SRC_GRP_SESSION_PACKETS_SOCIAL}
    ${SRC_GRP_SESSION_PACKETS_SPELLS}
)

target_include_directories(session
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

if(MSVC)
    target_compile_options(session PRIVATE /permissive-)
endif()

target_link_libraries(session
    PUBLIC
        domain
        proto
)

if(PCH)
    add_cxx_pch(session pchsession.h)
endif()


configure_file(AuctionHouseBot/ahbot.conf.dist.in ${CMAKE_CURRENT_BINARY_DIR}/AuctionHouseBot/ahbot.conf.dist)

# Each folder Harness/scenarios/<folder>/ (a class's scenarios, shared/ or engine/) builds as its own static library,
# harness_<folder>, from the .cpp files under it at any depth: one archive holding all of them passes MSVC's 4 GB limit
# on a static library (LNK1248) in a Release build with /Z7 (MSVC_DEBUG_IN_OBJECTS: the debug info lies in each object).
# A new folder needs no line here. The registration list above (HarnessScenarioFiles.inc) still names every
# Scenarios<Topic>.cpp; Harness.cpp, in world, calls each one's Register<Topic>Scenarios, which the linker finds in the
# folder's library. A file directly in scenarios/, or in a folder with no .cpp, stays in world. The IDE's source
# groups (the source_group(TREE ...) above) apply to every target of this directory, so the libraries need none.
file(GLOB HARNESS_SCENARIO_FOLDERS LIST_DIRECTORIES true RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/Harness/scenarios
     ${CMAKE_CURRENT_SOURCE_DIR}/Harness/scenarios/*)
list(SORT HARNESS_SCENARIO_FOLDERS)
set(SRC_GRP_HARNESS_WORLD ${SRC_GRP_HARNESS})
set(HARNESS_SCENARIO_LIBS "")
foreach(SCENARIO_FOLDER IN LISTS HARNESS_SCENARIO_FOLDERS)
    if(NOT IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/Harness/scenarios/${SCENARIO_FOLDER})
        continue()
    endif()
    file(GLOB_RECURSE SCENARIO_FOLDER_SOURCES
         Harness/scenarios/${SCENARIO_FOLDER}/*.cpp Harness/scenarios/${SCENARIO_FOLDER}/*.h)
    set(SCENARIO_FOLDER_CPP ${SCENARIO_FOLDER_SOURCES})
    list(FILTER SCENARIO_FOLDER_CPP INCLUDE REGEX "\\.cpp$")
    if(NOT SCENARIO_FOLDER_CPP)
        continue()
    endif()
    list(REMOVE_ITEM SRC_GRP_HARNESS_WORLD ${SCENARIO_FOLDER_SOURCES})
    list(APPEND HARNESS_SCENARIO_LIBS harness_${SCENARIO_FOLDER})
    add_library(harness_${SCENARIO_FOLDER} STATIC ${SCENARIO_FOLDER_SOURCES})
endforeach()

add_library(world STATIC
    ${SRC_GRP_AHBOT}
    ${SRC_GRP_APP}
    ${SRC_GRP_HARNESS_WORLD}
)

target_include_directories(world
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# HarnessScenarioFiles.inc, written above.
target_include_directories(world
    PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}/generated
)

if(MSVC)
    target_compile_options(world PRIVATE /permissive-)
endif()

target_link_libraries(world
    PUBLIC
        scripts
        session
        domain
        data
        persistence
        terrain
        geometry
        shared_db
        proto
        motion
        RecastNavigation::Detour
        ZLIB::ZLIB
)

if(PCH)
    add_cxx_pch(world pchworld.h)
endif()

# The folder libraries of Harness/scenarios/, made above. world calls each folder's Register<Topic>Scenarios, and the
# scenarios call the harness core and the game below world: a cycle of static libraries, which CMake writes on the GNU
# link line as repeated groups (MSVC's linker searches all of them for each symbol). mangosd and the tests link world
# and reach the folder libraries through its link interface, so neither names them. Each library compiles as world
# does: the include directories come with world (PUBLIC ones only: none of its files includes the generated list),
# /permissive- and the same precompiled header (a scenario file still includes what it uses). Both edges are
# PRIVATE (for a static library CMake still hands them on to the executables as link-only), so no usage requirement
# runs in a circle. LINK_INTERFACE_MULTIPLICITY: the cycle goes on the link line three times instead of CMake's two,
# for GNU ld, which reads each archive in turn.
foreach(HARNESS_LIB IN LISTS HARNESS_SCENARIO_LIBS)
    target_link_libraries(${HARNESS_LIB} PRIVATE world)
    if(MSVC)
        target_compile_options(${HARNESS_LIB} PRIVATE /permissive-)
    endif()
    if(PCH)
        add_cxx_pch(${HARNESS_LIB} pchworld.h)
    endif()
endforeach()
if(HARNESS_SCENARIO_LIBS)
    target_link_libraries(world PRIVATE ${HARNESS_SCENARIO_LIBS})
    set_property(TARGET world PROPERTY LINK_INTERFACE_MULTIPLICITY 3)
endif()
# For the script surface gate (src/tests/CMakeLists.txt): their symbols are core symbols, as world's were.
set(HARNESS_SCENARIO_LIBS ${HARNESS_SCENARIO_LIBS} PARENT_SCOPE)

install(
    FILES ${CMAKE_CURRENT_BINARY_DIR}/AuctionHouseBot/ahbot.conf.dist
    DESTINATION ${CONF_INSTALL_DIR}
)
