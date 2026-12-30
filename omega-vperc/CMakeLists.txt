# Omega V-Perc: six parts of two digital layers each, a tuned tube or string, and up to 64 steps, on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-vperc
    PLUGIN_CODE Ovpc
    CLAP_ID "com.transwarp.omega-vperc"   CLAP_FEATURES instrument drum-machine stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-vperc-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VPercEngine.cpp)
target_compile_features(omega-vperc-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-vperc-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the kits, the marks on steps, the presets.
juce_add_console_app(omega-vperc-processor-tests PRODUCT_NAME "omega-vperc-processor-tests")
target_sources(omega-vperc-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-vperc-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vperc-processor-tests PRIVATE omega-vperc juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-vperc-engine-tests omega-vperc-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-vperc-preview PRODUCT_NAME "omega-vperc-preview")
target_sources(omega-vperc-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-vperc-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vperc-preview PRIVATE omega-vperc juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
