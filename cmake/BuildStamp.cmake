# Runs at build time through the omega_build_stamp target: when and from which commit this binary was built, so the owner
# can tell one test build from the next at a glance. Written to the build tree, not the repo, because it changes every time.
# (The versions are in versions.json: scripts/build-debug.ps1 raises them.)

# CMake runs a separate build for each target named on its command line. scripts/build-debug.ps1 gives them one id, so
# together they have the one stamp and nothing compiles twice.
set(ID_FILE "${STAMP_FILE}.id")
set(LAST_ID "")
if(EXISTS "${ID_FILE}")
    file(READ "${ID_FILE}" LAST_ID)
endif()
if(NOT "$ENV{OMEGA_BUILD_ID}" STREQUAL "" AND "$ENV{OMEGA_BUILD_ID}" STREQUAL "${LAST_ID}")
    return()
endif()
file(WRITE "${ID_FILE}" "$ENV{OMEGA_BUILD_ID}")

string(TIMESTAMP BUILD_TIME "%d %b %Y %H:%M")
set(GIT_COMMIT "unknown")
if(GIT_EXECUTABLE)
    set(ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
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
