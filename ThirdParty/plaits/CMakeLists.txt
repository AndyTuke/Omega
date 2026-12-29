# Plaits' sound models (see UPSTREAM.txt): a plain library without JUCE, linked only by the devices that play them.
file(GLOB_RECURSE PLAITS_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cc")
add_library(plaits STATIC ${PLAITS_SOURCES})
target_include_directories(plaits SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
# TEST is upstream's name for a build on a computer; its warnings are not ours to mend.
target_compile_definitions(plaits PRIVATE TEST _USE_MATH_DEFINES)
if(MSVC)
    target_compile_options(plaits PRIVATE /w /wd4244 /FIcstdio)
endif()
