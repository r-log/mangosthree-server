# Checks that Unit does not grow methods that only pass a call on to one of the parts it owns (UnitAuras): a caller
# goes through the part's accessor, Unit::Auras(). The two that stay are virtuals Creature overrides
# (IsImmuneToSpell, IsImmuneToSpellEffect).
cmake_minimum_required(VERSION 3.18)
include("${CMAKE_CURRENT_LIST_DIR}/GateGuards.cmake")
gate_require_source_root(UnitForwarders)

set(FORWARDER_RE "return[ \t]+m_(auras|combat|casting)->")
set(FORWARDER_CEILING 2)

foreach(CASE IN ITEMS "    return m_auras->HasAura(id)|1" "    { return m_combat->GetVictim()|1"
        "    m_auras->UpdateHolders(time)|0" "    return *m_auras|0")
    string(REPLACE "|" ";" CASE "${CASE}")
    list(GET CASE 0 TEXT)
    list(GET CASE 1 EXPECTED)
    string(REGEX MATCHALL "${FORWARDER_RE}" FOUND "${TEXT}")
    list(LENGTH FOUND GOT)
    if(NOT GOT EQUAL EXPECTED)
        message(FATAL_ERROR "UnitForwarders self-test failed: '${TEXT}' counted ${GOT}, expected ${EXPECTED}")
    endif()
endforeach()

file(GLOB UNIT_FILES "${SOURCE_ROOT}/src/game/entities/unit/Unit*.cpp" "${SOURCE_ROOT}/src/game/entities/unit/Unit*.h")
list(LENGTH UNIT_FILES FILE_COUNT)
gate_require_scanned(UnitForwarders "${FILE_COUNT}" "src/game/entities/unit/Unit* files")

set(TOTAL 0)
set(REPORT "")
foreach(UNIT_FILE IN LISTS UNIT_FILES)
    file(READ "${UNIT_FILE}" TEXT)
    string(REGEX MATCHALL "${FORWARDER_RE}" FOUND "${TEXT}")
    list(LENGTH FOUND COUNT)
    if(COUNT GREATER 0)
        math(EXPR TOTAL "${TOTAL} + ${COUNT}")
        file(RELATIVE_PATH NAME "${SOURCE_ROOT}" "${UNIT_FILE}")
        string(APPEND REPORT "  ${NAME}: ${COUNT}\n")
    endif()
endforeach()

if(NOT TOTAL EQUAL FORWARDER_CEILING)
    message(FATAL_ERROR "UnitForwarders: ${TOTAL} methods of Unit only pass a call on to a part, not ${FORWARDER_CEILING}:\n"
        "${REPORT}Call the part through its accessor instead of adding a method to Unit; when one was removed, "
        "lower FORWARDER_CEILING.")
endif()
message(STATUS "UnitForwarders: ${TOTAL} of ${FORWARDER_CEILING} forwarding methods in ${FILE_COUNT} files")
