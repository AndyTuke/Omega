# Omega Volca Keys: a synth of three oscillators, for chords, one fat line or a ring modulator, with an echo and a sequence of up to 64 steps, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-volcakeys
    PLUGIN_CODE Ovky
    CLAP_ID "com.transwarp.omega-volcakeys"   CLAP_FEATURES instrument synthesizer analog
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-volcakeys-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VolcaKeysEngine.cpp)
target_compile_features(omega-volcakeys-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-volcakeys-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the keys and the marks on steps, the presets.
juce_add_console_app(omega-volcakeys-processor-tests PRODUCT_NAME "omega-volcakeys-processor-tests")
target_sources(omega-volcakeys-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-volcakeys-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcakeys-processor-tests PRIVATE omega-volcakeys juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-volcakeys-engine-tests omega-volcakeys-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-volcakeys-preview PRODUCT_NAME "omega-volcakeys-preview")
target_sources(omega-volcakeys-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-volcakeys-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcakeys-preview PRIVATE omega-volcakeys juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
