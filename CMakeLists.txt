cmake_minimum_required(VERSION 3.18 FATAL_ERROR)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# The release number. Raise the series by hand when something big is finished; the release
# build counts the patch number up by itself (.github/apps/ci/next-version.sh).
set(MANGOS_VERSION_SERIES "0.24")
set(MANGOS_VERSION_PATCH "0" CACHE STRING "Patch number of the release, set by the release build")

project(MaNGOS VERSION ${MANGOS_VERSION_SERIES}.${MANGOS_VERSION_PATCH} LANGUAGES C CXX)

if(CMAKE_BINARY_DIR STREQUAL CMAKE_SOURCE_DIR)
    message(FATAL_ERROR
        "In-source builds are not supported. Configure from a separate build "
        "directory, e.g.  cmake -S . -B ../build")
endif()

cmake_policy(SET CMP0028 NEW)
cmake_policy(SET CMP0054 NEW)
cmake_policy(SET CMP0042 NEW)
cmake_policy(SET CMP0048 NEW)
cmake_policy(SET CMP0063 NEW)

set(CMAKE_CXX_STANDARD          17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS        OFF)

set(CMAKE_C_STANDARD          11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set_property(GLOBAL
    PROPERTY USE_FOLDERS ON
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_MANGOSD        "Build the main server"                         ON)
option(BUILD_REALMD         "Build the login server"                        ON)
option(BUILD_TOOLS          "Build the client-data extractor"               ON)
option(SCRIPT_LIB_SD3       "Compile with support for ScriptDev3 scripts"   ON)
option(PCH                  "Enable precompiled headers"                    ON)
option(WITH_IO_URING        "Use the io_uring network backend (Linux, needs liburing)" OFF)
option(WITH_TESTS           "Build the unit tests"                          OFF)
option(WITH_NET_TESTS       "Build the socket tests (slow; never in CI)"    OFF)
option(WITH_CRYPTO_TESTS    "Build the crypto vector and stress tests (CI)" OFF)
option(DEBUG                "Enable debug build (only on non IDEs)"         OFF)
option(WITHOUT_GIT          "Disable Git revision detection"                OFF)
option(MANGOS_STRICT_TICK   "Assert on a synchronous DB acquisition on a tick thread" OFF)
option(MSVC_DEBUG_IN_OBJECTS "MSVC Release: debug info in each object (/Z7), not a shared compile PDB (/Zi)" OFF)
option(MANGOS_TESTS_NO_PDB  "MSVC Release: link mangos_tests with no PDB (CI)" OFF)
option(RELEASE_DEBUG_INFO   "GCC and Clang Release: debug info in every object (-g)"   ON)
message("")
message(
  "This script builds the MaNGOS server.
  Options that can be used in order to configure the process:
   General:
    CMAKE_INSTALL_PREFIX    Path where the server should be installed to
    BUILD_MANGOSD           Build the main server
    BUILD_REALMD            Build the login server
    BUILD_TOOLS             Build the client-data extractor
    PCH                     Enable use of precompiled headers
    WITH_IO_URING           Use the io_uring network backend instead of epoll (Linux only,
                            requires liburing headers; falls back to epoll if absent)
    WITH_TESTS              Build the unit tests (target: mangos_tests)
    WITH_NET_TESTS          Build the socket tests as well. Disjoint from WITH_TESTS,
                            off by default, and deliberately not run in CI: they bind
                            real sockets and dominate the suite's wall-clock time.
    WITH_CRYPTO_TESTS       Build the crypto vector, golden and stress tests. Off by
                            default: src/shared/Crypto is frozen, and its ~3k lines of
                            vector tables are compile time paid on every local build
                            for code that does not change. CI turns it on.
    MANGOS_STRICT_TICK      Turn the tick guard's count into an assert (decoupling D7):
                            a synchronous database acquisition made while the world
                            tick or a map update holds the guard aborts instead of
                            being counted. Off by default and for every shipped
                            build: CI's Linux jobs turn it on so a change that
                            brings a blocking query back into the tick fails there.
                            Staff chat commands are counted apart and never assert.
    MSVC_DEBUG_IN_OBJECTS   MSVC Release builds write the debug info into each object
                            (/Z7) instead of a shared compile PDB (/Zi), so ccache can
                            cache the compiles. The linker still writes the full PDBs.
                            Off by default; CI turns it on.
    MANGOS_TESTS_NO_PDB     MSVC Release builds link mangos_tests with no PDB: the
                            package carries none for it and the link is shorter.
                            Off by default; CI turns it on.
    RELEASE_DEBUG_INFO      GCC and Clang Release builds carry debug info (-g). On by
                            default. Off, the objects carry none: the compiles take
                            about a third less time and a stripped binary is the same
                            but for its build id. MSVC keeps its PDBs either way.
    DEBUG                   Debug build, only for systems without IDE (Linux, *BSD)
   Scripting engines:
    SCRIPT_LIB_SD3          Compile with support for ScriptDev3 scripts

  To set an option simply type -D<OPTION>=<VALUE> after 'cmake <srcs>'.
  Also, you can specify the generator with -G. See 'cmake --help' for more details
  For example: cmake .. -DCMAKE_INSTALL_PREFIX=/opt/mangos -DSCRIPT_LIB_SD3=0"
)
message("")

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install CACHE PATH "Default install directory" FORCE)
endif()

if(NOT CMAKE_CONFIGURATION_TYPES)
  if(DEBUG)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
  else()
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
  endif()
endif()

if(UNIX)
    set(BIN_DIR ${CMAKE_INSTALL_PREFIX}/bin)
    if (NOT CONF_INSTALL_DIR)
        set(CONF_INSTALL_DIR ../etc)
    endif()
else()
    set(BIN_DIR ${CMAKE_INSTALL_PREFIX})
    if (NOT CONF_INSTALL_DIR)
        set(CONF_INSTALL_DIR .)
    endif()
endif()

if(NOT WITHOUT_GIT)
  find_package(Git QUIET)
endif()

find_package(Threads REQUIRED)
find_package(MySQL   REQUIRED)

find_package(ZLIB  QUIET)
find_package(BZip2 QUIET)

set(MANGOS_USE_IO_URING OFF)
if(WITH_IO_URING AND UNIX AND NOT APPLE)
    find_library(URING_LIBRARY NAMES uring)
    find_path(URING_INCLUDE_DIR NAMES liburing.h)
    if(URING_LIBRARY AND URING_INCLUDE_DIR)
        set(MANGOS_USE_IO_URING ON)
    else()
        message(WARNING "WITH_IO_URING was requested but liburing was not found; "
                        "falling back to the epoll reactor.")
    endif()
endif()

include(${CMAKE_SOURCE_DIR}/cmake/MangosVersion.cmake)
include(${CMAKE_SOURCE_DIR}/cmake/MangosPlatform.cmake)
add_subdirectory(dep)

if(WITH_TESTS OR WITH_NET_TESTS)
    set(BUILD_TESTING ON)
    enable_testing()
endif()

add_subdirectory(src)

include(${CMAKE_SOURCE_DIR}/cmake/MangosStatus.cmake)
