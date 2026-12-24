# Runs at build time (not configure time) via the increment_build_number custom target.
# CMAKE_CURRENT_LIST_DIR is the cmake/ subdirectory, so .. is the project root.
set(ROOT_DIR       "${CMAKE_CURRENT_LIST_DIR}/..")
set(COUNTER_FILE   "${ROOT_DIR}/build_number.txt")
# Witness of the most recent Debug build number, written only by the Debug path, so a Release
# can detect a counter that advanced without a real Debug build.
set(LASTDEBUG_FILE "${ROOT_DIR}/.last_debug_build")
set(HEADER_FILE    "${ROOT_DIR}/omega-core/Plugin/BuildNumber.h")

file(READ "${COUNTER_FILE}" BUILD_NUMBER)
string(STRIP "${BUILD_NUMBER}" BUILD_NUMBER)
file(READ "${ROOT_DIR}/version.txt" VERSION_BASE)
string(STRIP "${VERSION_BASE}" VERSION_BASE)

# Versioning policy (owner rules):
#   Debug   — EVERY Debug build increments by exactly 1, whichever plugins it builds, and records
#             the witness: each is a distinct, testable artefact with its own number.
#   Release — never increments; reuses the last Debug number. A Release number higher than
#             the last Debug is impossible unless the counter moved without a Debug build, so stop.
if(BUILD_CONFIG STREQUAL "Release")
    if(EXISTS "${LASTDEBUG_FILE}")
        file(READ "${LASTDEBUG_FILE}" LAST_DEBUG)
        string(STRIP "${LAST_DEBUG}" LAST_DEBUG)
        if(BUILD_NUMBER GREATER LAST_DEBUG)
            message(FATAL_ERROR
                "Release build number ${BUILD_NUMBER} is HIGHER than the last Debug "
                "build ${LAST_DEBUG}. Release must never exceed Debug: the counter "
                "advanced without a Debug build. STOPPING so a decision can be made.")
        endif()
    endif()
    set(BUMP_NOTE "release — reusing #${BUILD_NUMBER}")
else()
    # CMake runs a separate build for each target named on its command line. scripts/build-debug.ps1
    # gives them one id, so together they count as the one build they are.
    set(BUILD_ID_FILE "${ROOT_DIR}/.last_debug_build_id")
    set(LAST_ID "")
    if(EXISTS "${BUILD_ID_FILE}")
        file(READ "${BUILD_ID_FILE}" LAST_ID)
    endif()
    if(NOT "$ENV{OMEGA_BUILD_ID}" STREQUAL "" AND "$ENV{OMEGA_BUILD_ID}" STREQUAL "${LAST_ID}")
        set(BUMP_NOTE "debug — same build, still #${BUILD_NUMBER}")
    else()
        math(EXPR BUILD_NUMBER "${BUILD_NUMBER} + 1")
        file(WRITE "${COUNTER_FILE}"   "${BUILD_NUMBER}")
        file(WRITE "${LASTDEBUG_FILE}" "${BUILD_NUMBER}")
        file(WRITE "${BUILD_ID_FILE}"  "$ENV{OMEGA_BUILD_ID}")
        set(BUMP_NOTE "debug — bumped to #${BUILD_NUMBER}")
    endif()
endif()

# Runtime number and full version string for the About panel.
file(WRITE "${HEADER_FILE}"
    "#pragma once\n#define BUILD_NUMBER ${BUILD_NUMBER}\n"
    "#define OMEGA_VERSION_BASE \"${VERSION_BASE}\"\n"
    "#define OMEGA_STR_(x) #x\n#define OMEGA_STR(x) OMEGA_STR_(x)\n"
    "#define OMEGA_VERSION_STRING OMEGA_VERSION_BASE \".0.\" OMEGA_STR(BUILD_NUMBER)\n")

# Build stamp: when and from which commit this binary was built, so the owner can tell one test
# build from the next at a glance. Written to the build tree, not the
# repo, because it changes on every build.
if(STAMP_FILE)
    string(TIMESTAMP BUILD_TIME "%d %b %Y %H:%M")
    set(GIT_COMMIT "unknown")
    if(GIT_EXECUTABLE)
        execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
                        WORKING_DIRECTORY "${ROOT_DIR}" OUTPUT_VARIABLE GIT_COMMIT
                        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        execute_process(COMMAND "${GIT_EXECUTABLE}" status --porcelain --untracked-files=no
                        WORKING_DIRECTORY "${ROOT_DIR}" OUTPUT_VARIABLE GIT_DIRTY
                        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(GIT_DIRTY)
            string(APPEND GIT_COMMIT "+") # built with changes not yet committed
        endif()
    endif()
    file(WRITE "${STAMP_FILE}"
        "#pragma once\n#define OMEGA_BUILD_TIME \"${BUILD_TIME}\"\n#define OMEGA_BUILD_COMMIT \"${GIT_COMMIT}\"\n")
endif()

message(STATUS "Build number: ${BUILD_NUMBER} (${BUILD_CONFIG}, ${BUMP_NOTE})")
