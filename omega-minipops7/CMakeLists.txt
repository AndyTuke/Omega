# Omega Mini Pops 7: a sixties rhythm box made programmable, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-minipops7
    PLUGIN_CODE Omp7
    CLAP_ID "com.transwarp.omega-minipops7"   CLAP_FEATURES instrument drum-machine drum mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the rhythms and the engine: JUCE-free, so plain executables (run with ctest).
add_executable(omega-minipops7-tests Source/Tests/RhythmTests.cpp)
add_executable(omega-minipops7-engine-tests Source/Tests/EngineTests.cpp Source/Audio/MiniPopsEngine.cpp)
foreach(test omega-minipops7-tests omega-minipops7-engine-tests)
    target_compile_features(${test} PRIVATE cxx_std_20)
    target_include_directories(${test} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
        "${CMAKE_SOURCE_DIR}/omega-core")
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-minipops7-preview PRODUCT_NAME "omega-minipops7-preview")
target_sources(omega-minipops7-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-minipops7-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-minipops7-preview PRIVATE omega-minipops7 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
