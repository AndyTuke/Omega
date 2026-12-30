# Omega Volca Drum: six parts of two digital layers each, a tuned tube or string, and up to 64 steps, on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-volcadrum
    PLUGIN_CODE Ovpc
    CLAP_ID "com.transwarp.omega-volcadrum"   CLAP_FEATURES instrument drum-machine stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-volcadrum-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VolcaDrumEngine.cpp)
target_compile_features(omega-volcadrum-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-volcadrum-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the kits, the marks on steps, the presets.
juce_add_console_app(omega-volcadrum-processor-tests PRODUCT_NAME "omega-volcadrum-processor-tests")
target_sources(omega-volcadrum-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-volcadrum-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcadrum-processor-tests PRIVATE omega-volcadrum juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-volcadrum-engine-tests omega-volcadrum-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-volcadrum-preview PRODUCT_NAME "omega-volcadrum-preview")
target_sources(omega-volcadrum-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-volcadrum-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcadrum-preview PRIVATE omega-volcadrum juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
