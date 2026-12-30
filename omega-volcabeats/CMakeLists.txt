# Omega Volca Beats: six analogue-style drums, four small recordings and a stutter, with up to 64 steps, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-volcabeats
    PLUGIN_CODE Ovbt
    CLAP_ID "com.transwarp.omega-volcabeats"   CLAP_FEATURES instrument drum-machine mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-volcabeats-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VolcaBeatsEngine.cpp Source/Audio/VolcaBeatsRecordings.cpp)
target_compile_features(omega-volcabeats-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-volcabeats-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the parts and their stutter, the presets.
juce_add_console_app(omega-volcabeats-processor-tests PRODUCT_NAME "omega-volcabeats-processor-tests")
target_sources(omega-volcabeats-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-volcabeats-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcabeats-processor-tests PRIVATE omega-volcabeats juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-volcabeats-engine-tests omega-volcabeats-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-volcabeats-preview PRODUCT_NAME "omega-volcabeats-preview")
target_sources(omega-volcabeats-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-volcabeats-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcabeats-preview PRIVATE omega-volcabeats juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
