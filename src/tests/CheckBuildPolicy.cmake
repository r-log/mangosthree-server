include("${CMAKE_CURRENT_LIST_DIR}/GateGuards.cmake")
gate_require_source_root(BuildPolicy)

file(READ "${SOURCE_ROOT}/src/CMakeLists.txt" SRC_CMAKE)
file(READ "${SOURCE_ROOT}/.github/workflows/core_linux_build.yml" LINUX_CI)
file(READ "${SOURCE_ROOT}/.github/workflows/core_windows_build.yml" WINDOWS_CI)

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
# in a comment cannot satisfy them.
function(drop_yaml_comment_lines TEXT OUT_VAR)
  set(CODE "")
  string(REPLACE ";" "\\;" ESCAPED "${TEXT}")
  string(REPLACE "\n" ";" LINES "${ESCAPED}")
  foreach(LINE IN LISTS LINES)
    if(NOT LINE MATCHES "^[ \t]*#")
      string(APPEND CODE "${LINE}\n")
    endif()
  endforeach()
  set(${OUT_VAR} "${CODE}" PARENT_SCOPE)
endfunction()

drop_yaml_comment_lines("${LINUX_CI}" LINUX_CI_CODE)
drop_yaml_comment_lines("${WINDOWS_CI}" WINDOWS_CI_CODE)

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
