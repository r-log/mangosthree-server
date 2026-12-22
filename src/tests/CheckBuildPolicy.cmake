include("${CMAKE_CURRENT_LIST_DIR}/GateGuards.cmake")
gate_require_source_root(BuildPolicy)

file(READ "${SOURCE_ROOT}/src/CMakeLists.txt" SRC_CMAKE)
file(READ "${SOURCE_ROOT}/.github/workflows/core_linux_build.yml" LINUX_CI)
file(READ "${SOURCE_ROOT}/.github/workflows/core_windows_build.yml" WINDOWS_CI)
file(READ "${SOURCE_ROOT}/.github/workflows/docker_build.yml" DOCKER_CI)

string(FIND "${SRC_CMAKE}" "Upstream realmd passes the *file*" POSITION)
if(NOT POSITION EQUAL -1)
  message(FATAL_ERROR "Obsolete external realmd VersionInfo workaround remains")
endif()

foreach(CI_TEXT IN ITEMS "${LINUX_CI}" "${WINDOWS_CI}")
  foreach(REQUIRED_TEXT "-DWITH_TESTS=1" "ctest --test-dir")
    string(FIND "${CI_TEXT}" "${REQUIRED_TEXT}" POSITION)
    if(POSITION EQUAL -1)
      message(FATAL_ERROR "CI does not run tests: ${REQUIRED_TEXT}")
    endif()
  endforeach()
endforeach()

# YAML comment lines are dropped before the checks below read a workflow, so a flag left behind
# in a comment cannot satisfy them. (A list of lines would glue a line ending in a backslash to
# the next one, comment or not.)
function(drop_yaml_comment_lines TEXT OUT_VAR)
  string(REGEX REPLACE "\n[ \t]*#[^\n]*" "" CODE "\n${TEXT}")
  string(SUBSTRING "${CODE}" 1 -1 CODE)
  set(${OUT_VAR} "${CODE}" PARENT_SCOPE)
endfunction()

drop_yaml_comment_lines("${LINUX_CI}" LINUX_CI_CODE)
drop_yaml_comment_lines("${WINDOWS_CI}" WINDOWS_CI_CODE)
drop_yaml_comment_lines("${DOCKER_CI}" DOCKER_CI_CODE)

# Decoupling D2 (server #120): one Linux job builds without the precompiled header, because
# pchdef.h hands every translation unit the whole world and only a PCH-off build proves that a
# file includes what it uses. The workflow must keep a matrix entry with `pch: 0` and pass that
# value to cmake.
foreach(REQUIRED_TEXT "pch: 0" "-DPCH=\${{ matrix.pch }}")
  string(FIND "${LINUX_CI_CODE}" "${REQUIRED_TEXT}" POSITION)
  if(POSITION EQUAL -1)
    message(FATAL_ERROR "Linux CI no longer builds without the precompiled header (decoupling D2, server #120): missing ${REQUIRED_TEXT}")
  endif()
endforeach()

# Tests are found by glob, so a new test edits no list. src/tests/CMakeLists.txt names no *Test.cpp file; an exclusion that
# must name one goes through its TESTS_NAMED_SOURCES variable, the one place this check lets a name stand.
file(READ "${SOURCE_ROOT}/src/tests/CMakeLists.txt" TESTS_CMAKE)
# Comments are dropped first, so a name in one is no use of it; a name built from a variable (${X}Test.cpp) counts.
string(REGEX REPLACE "#[^\n]*" "" TESTS_CMAKE_CODE "${TESTS_CMAKE}")
string(REGEX REPLACE "set\\(TESTS_NAMED_SOURCES[^)]*\\)" "" TESTS_CMAKE_UNNAMED "${TESTS_CMAKE_CODE}")
if("${TESTS_CMAKE_UNNAMED}" MATCHES "[A-Za-z0-9_}]+Test[^A-Za-z0-9_ \t\r\n]*cpp")
  string(REGEX MATCH "[A-Za-z0-9_}]+Test[^A-Za-z0-9_ \t\r\n]*cpp" TESTS_NAMED_FILE "${TESTS_CMAKE_UNNAMED}")
  message(FATAL_ERROR "src/tests/CMakeLists.txt names a test file (${TESTS_NAMED_FILE}): tests are found by glob and a new test needs no entry; an exclusion that must name one goes through the TESTS_NAMED_SOURCES variable")
endif()

# The compiler caches hold a full build. A ccache smaller than one build thrashes: every cleanup
# during the build evicts what the next compile looks up, and the hit rate falls from 90% to 0%
# (the 2 GB caches did, as the tree grew past them). Each job keeps a limit of at least 4 GB and
# drops the entries the build did not use before it saves, so the saved cache is one build and
# not a slice of several commits.
function(require_cache_size WORKFLOW CODE KEY)
  set(MIN_GB 4)
  set(GB 0)
  if("${CODE}" MATCHES "${KEY}:[ \t]*[\"']?([0-9]+)G[\"' \t\r\n]")
    set(GB "${CMAKE_MATCH_1}")
  endif()
  if(GB LESS MIN_GB)
    message(FATAL_ERROR "${WORKFLOW} cache is smaller than one build (it thrashes): needs a '${KEY}: <N>G' line with N of at least ${MIN_GB} (the gate reads whole gigabytes, e.g. 5G)")
  endif()
endfunction()

string(FIND "${LINUX_CI_CODE}" "evict-old-files: job" POSITION)
if(POSITION EQUAL -1)
  message(FATAL_ERROR "core_linux_build.yml cache keeps entries the build did not use (it saves a slice of several commits): missing 'evict-old-files: job'")
endif()
require_cache_size("core_linux_build.yml" "${LINUX_CI_CODE}" "max-size")
string(FIND "${WINDOWS_CI_CODE}" "--evict-older-than" POSITION)
if(POSITION EQUAL -1)
  message(FATAL_ERROR "core_windows_build.yml cache keeps entries the build did not use (it saves a slice of several commits): missing 'ccache --evict-older-than'")
endif()
require_cache_size("core_windows_build.yml" "${WINDOWS_CI_CODE}" "CCACHE_MAXSIZE")

# The Docker cache keeps the final image layers only (mode=min on the server scope). The compile
# layer follows `COPY . .`, so its key changes with every commit and it never hits; exporting it
# (mode=max) put 1.8 GB of the repository's 10 GB cache budget into every push. The apt layers have
# a scope of their own (server-deps), the only place for mode=max. The smoke test is what proves
# the images start, so the step keeps its name.
string(REPLACE "scope=server-deps,mode=max" "" DOCKER_CI_NO_DEPS "${DOCKER_CI_CODE}")
string(FIND "${DOCKER_CI_NO_DEPS}" "mode=max" POSITION)
if(NOT POSITION EQUAL -1)
  message(FATAL_ERROR "docker_build.yml exports mode=max outside the server-deps scope: the compile layer never hits and costs 1.8 GB of the cache budget (only 'scope=server-deps,mode=max' may use mode=max)")
endif()
string(FIND "${DOCKER_CI_CODE}" "name: Smoke-test images" POSITION)
if(POSITION EQUAL -1)
  message(FATAL_ERROR "docker_build.yml no longer smoke-tests the images: missing the 'Smoke-test images' step")
endif()
