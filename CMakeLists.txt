cmake_minimum_required(VERSION 3.22)

project(Omega VERSION 1.0) # each device has a version of its own: versions.json

# ── Omega monorepo ──────────────────────────────────────────────────────────
#   omega-core/   shared platform every plugin links (ProcessorBase, EditorBase, shared DSP and UI)
#   <product>/    one folder per plugin, each with Source/{Audio,License,Modulation,Persistence,Plugin,Sequencer,Tests,UI}
#   cmake/        build helpers (build stamp, omega_add_plugin)
#   docs/         family design docs; product docs under docs/<product>/
#   tests/        test pipeline; static checks in tests/scripts/
#   ThirdParty/   vendored code and submodules (clap-juce-extensions)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Embed the VC++ runtime so the plugins run without the Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Debug programs are linked afresh each time: the linker's notes for doing it in parts took 26 GB, and once left a broken program.
foreach(kind EXE SHARED MODULE)
    string(REGEX REPLACE "/INCREMENTAL(:YES)?( |$)" "/INCREMENTAL:NO\\2" CMAKE_${kind}_LINKER_FLAGS_DEBUG "${CMAKE_${kind}_LINKER_FLAGS_DEBUG}")
endforeach()

set(OMEGA_COMPANY_NAME      "Transwarp Development Project")
set(OMEGA_MANUFACTURER_CODE TDP1)

# JUCE is not vendored: JUCE_PATH points at a local checkout of the tag pinned in juce-version.txt.
if(NOT DEFINED ENV{JUCE_PATH})
    message(FATAL_ERROR "Set JUCE_PATH to a local JUCE checkout (see CLAUDE.md, Prerequisites).")
endif()
add_subdirectory($ENV{JUCE_PATH} JUCE)
add_subdirectory(ThirdParty/clap-juce-extensions)

# JUCE version guard: the checkout at JUCE_PATH must match the single pin in juce-version.txt.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/juce-version.txt" OMEGA_JUCE_PIN)
string(STRIP "${OMEGA_JUCE_PIN}" OMEGA_JUCE_PIN)
get_directory_property(OMEGA_JUCE_FOUND DIRECTORY "$ENV{JUCE_PATH}" DEFINITION JUCE_VERSION)
if(NOT OMEGA_JUCE_FOUND VERSION_EQUAL OMEGA_JUCE_PIN)
    message(FATAL_ERROR "JUCE at $ENV{JUCE_PATH} is ${OMEGA_JUCE_FOUND} but juce-version.txt pins ${OMEGA_JUCE_PIN}. "
                        "Check out the pinned JUCE tag, or bump the pin (see CLAUDE.md, 'JUCE is kept current').")
endif()
message(STATUS "JUCE ${OMEGA_JUCE_FOUND} (matches juce-version.txt)")

# The build stamp (time and commit) lives in the build tree; a placeholder exists from configure time
# so anything that includes it compiles even before the first stamp is written.
find_package(Git QUIET)
set(OMEGA_STAMP_DIR "${CMAKE_BINARY_DIR}/generated")
if(NOT EXISTS "${OMEGA_STAMP_DIR}/OmegaBuildStamp.h")
    file(WRITE "${OMEGA_STAMP_DIR}/OmegaBuildStamp.h"
        "#pragma once\n#define OMEGA_BUILD_TIME \"not stamped\"\n#define OMEGA_BUILD_COMMIT \"unknown\"\n")
endif()
add_custom_target(omega_build_stamp
    COMMAND ${CMAKE_COMMAND}
        -DSTAMP_FILE=${OMEGA_STAMP_DIR}/OmegaBuildStamp.h
        -DGIT_EXECUTABLE=${GIT_EXECUTABLE}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BuildStamp.cmake"
    COMMENT "Stamping the build"
    VERBATIM)

# Omega is Windows only (owner rule): no macOS or Linux builds, no AU.
if(NOT WIN32)
    message(WARNING "Omega is built and shipped on Windows only; other platforms are unsupported.")
endif()

include(cmake/ProductNames.cmake)
include(cmake/OmegaPlugin.cmake)

enable_testing()
add_subdirectory(ThirdParty/plaits)
add_subdirectory(omega-core)

# Plugins: one add_subdirectory per product, added as each one starts.
add_subdirectory(omega-labyrinth)
add_subdirectory(omega-dfam)
add_subdirectory(omega-subharmonicon)
add_subdirectory(omega-mother32)
add_subdirectory(omega-sds3)
add_subdirectory(omega-minipops7)
add_subdirectory(omega-lmdrum)
add_subdirectory(omega-bmx)
add_subdirectory(omega-rd78)
add_subdirectory(omega-rd6)
add_subdirectory(omega-rd8)
add_subdirectory(omega-rd9)
add_subdirectory(omega-pro1)
add_subdirectory(omega-seq1601)
add_subdirectory(omega-bq10)
add_subdirectory(omega-sy1)
add_subdirectory(omega-rs9)
add_subdirectory(omega-monopoly)
add_subdirectory(omega-td3)
add_subdirectory(omega-td3mo)
add_subdirectory(omega-tb303)
add_subdirectory(omega-mc202)
add_subdirectory(omega-drumtraks)
add_subdirectory(omega-sp12)
add_subdirectory(omega-grind)
add_subdirectory(omega-volcasample)
add_subdirectory(omega-volcabeats)
add_subdirectory(omega-volcabass)
add_subdirectory(omega-volcanubass)
add_subdirectory(omega-volcakeys)
add_subdirectory(omega-volcafm)
add_subdirectory(omega-volcakick)
add_subdirectory(omega-volcadrum)
add_subdirectory(omega-volcamodular)
add_subdirectory(omega-boomchick)
add_subdirectory(omega-sq1)
add_subdirectory(omega-oxione)
add_subdirectory(omega-sq64)

# Omega Rack holds the instruments above, so it comes after them.
add_subdirectory(omega-rack)

# Tests that span products (every instrument linked into one program); after the products they name.
add_subdirectory(tests/instruments)
