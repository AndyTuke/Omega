# omega_add_plugin: the one way an Omega plugin is declared, so every product is built the same way.
# Formats are VST3 + CLAP + Standalone, Windows only. Sources are everything under
# <product>/Source/ except Source/Tests/. Example, in <product>/CMakeLists.txt:
#
#   omega_add_plugin(omega-foo
#       PLUGIN_CODE Ofoo
#       CLAP_ID "com.transwarp.omega-foo"   CLAP_FEATURES instrument synthesizer stereo
#       IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)
#
# The product's name comes from its entry in product-names.json (ProductNames.cmake).
#
# Pictures in Source/UI/Art (*.jpg, *.webp, *.png) are built in as <target>-art: header omega_foo_art.h, namespace omega_foo_art.
#
# Those in Source/UI/Art/Local (*.png) are git-ignored and built in only while OMEGA_LOCAL_NAMES is on: the code asks for
# them by name with getNamedResource, which gives null when they are not there.
#
# INSTRUMENT: the product is an instrument Omega Rack can hold. Everything under Source/ except
# Source/Tests/ and Source/Plugin/PluginEntry.cpp goes into an INTERFACE library <target>-instrument
# (Source/ as its include root, omega-core linked), which the plugin and omega-rack both link. CMake
# adds an INTERFACE library's sources once per consuming target, so nothing compiles twice.
function(omega_add_plugin target)
    cmake_parse_arguments(P "INSTRUMENT" "PLUGIN_CODE;CLAP_ID;IS_SYNTH;NEEDS_MIDI_INPUT;NEEDS_MIDI_OUTPUT;IS_MIDI_EFFECT"
                          "CLAP_FEATURES" ${ARGN})
    foreach(_req PLUGIN_CODE CLAP_ID CLAP_FEATURES)
        if(NOT P_${_req})
            message(FATAL_ERROR "omega_add_plugin(${target}): ${_req} is required")
        endif()
    endforeach()
    foreach(_flag IS_SYNTH NEEDS_MIDI_INPUT NEEDS_MIDI_OUTPUT IS_MIDI_EFFECT)
        if(NOT DEFINED P_${_flag})
            set(P_${_flag} FALSE)
        endif()
    endforeach()

    omega_product_name(${target} _product_name)
    omega_product_version(${target} _version)
    juce_add_plugin(${target}
        VERSION                  ${_version}
        COMPANY_NAME             "${OMEGA_COMPANY_NAME}"
        PRODUCT_NAME             "${_product_name}"
        PLUGIN_MANUFACTURER_CODE ${OMEGA_MANUFACTURER_CODE}
        PLUGIN_CODE              ${P_PLUGIN_CODE}
        IS_SYNTH                 ${P_IS_SYNTH}
        NEEDS_MIDI_INPUT         ${P_NEEDS_MIDI_INPUT}
        NEEDS_MIDI_OUTPUT        ${P_NEEDS_MIDI_OUTPUT}
        IS_MIDI_EFFECT           ${P_IS_MIDI_EFFECT}
        COPY_PLUGIN_AFTER_BUILD  FALSE
        FORMATS                  VST3 Standalone)

    clap_juce_extensions_plugin(TARGET ${target}
        CLAP_ID "${P_CLAP_ID}"
        CLAP_FEATURES ${P_CLAP_FEATURES})

    add_dependencies(${target} omega_build_stamp)
    target_compile_definitions(${target} PRIVATE OMEGA_VERSION_STRING="${_version}")

    # Product sources: everything under Source/ except the tests.
    file(GLOB_RECURSE _sources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h")
    list(FILTER _sources EXCLUDE REGEX "/Source/Tests/")

    # The product's own pictures, a library of their own so they compile once.
    file(GLOB _pictures CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Source/UI/Art/*.jpg" "${CMAKE_CURRENT_SOURCE_DIR}/Source/UI/Art/*.webp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Source/UI/Art/*.png")
    if(OMEGA_LOCAL_NAMES) # and those kept on the owner's PC, which a build to share never has
        file(GLOB _own_pictures CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Source/UI/Art/Local/*.png")
        list(APPEND _pictures ${_own_pictures})
    endif()
    set(_art_library "")
    if(_pictures)
        set(_art_library ${target}-art)
        string(REPLACE "-" "_" _art ${_art_library})
        juce_add_binary_data(${_art_library} HEADER_NAME ${_art}.h NAMESPACE ${_art} SOURCES ${_pictures})
    endif()

    if(P_INSTRUMENT)
        set(_entry "${CMAKE_CURRENT_SOURCE_DIR}/Source/Plugin/PluginEntry.cpp")
        if(NOT EXISTS "${_entry}")
            message(FATAL_ERROR "omega_add_plugin(${target} INSTRUMENT): Source/Plugin/PluginEntry.cpp is required")
        endif()
        list(REMOVE_ITEM _sources "${_entry}")
        add_library(${target}-instrument INTERFACE)
        target_sources(${target}-instrument INTERFACE ${_sources})
        target_include_directories(${target}-instrument INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
        target_link_libraries(${target}-instrument INTERFACE omega-core ${_art_library})
        target_sources(${target} PRIVATE "${_entry}")
        target_link_libraries(${target} PRIVATE ${target}-instrument)
    else()
        target_sources(${target} PRIVATE ${_sources})
        target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
        target_link_libraries(${target} PRIVATE ${_art_library})
    endif()

    # The generated names, for the preview and test programs that link the plugin.
    target_include_directories(${target} PUBLIC "${OMEGA_STAMP_DIR}")

    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(${target}
        PRIVATE
            omega-core
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endfunction()
