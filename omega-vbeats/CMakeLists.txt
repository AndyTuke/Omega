# Omega V-Beats: six analogue-style drums, four small recordings and a stutter, with up to 64 steps, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-vbeats
    PLUGIN_CODE Ovbt
    CLAP_ID "com.transwarp.omega-vbeats"   CLAP_FEATURES instrument drum-machine mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-vbeats-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VBeatsEngine.cpp Source/Audio/VBeatsRecordings.cpp)
target_compile_features(omega-vbeats-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-vbeats-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the parts and their stutter, the presets.
juce_add_console_app(omega-vbeats-processor-tests PRODUCT_NAME "omega-vbeats-processor-tests")
target_sources(omega-vbeats-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-vbeats-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vbeats-processor-tests PRIVATE omega-vbeats juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-vbeats-engine-tests omega-vbeats-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-vbeats-preview PRODUCT_NAME "omega-vbeats-preview")
target_sources(omega-vbeats-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-vbeats-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vbeats-preview PRIVATE omega-vbeats juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
