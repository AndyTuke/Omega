# Omega V-Keys: a synth of three oscillators, for chords, one fat line or a ring modulator, with an echo and a sequence of up to 64 steps, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-vkeys
    PLUGIN_CODE Ovky
    CLAP_ID "com.transwarp.omega-vkeys"   CLAP_FEATURES instrument synthesizer analog
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-vkeys-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VKeysEngine.cpp)
target_compile_features(omega-vkeys-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-vkeys-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the keys and the marks on steps, the presets.
juce_add_console_app(omega-vkeys-processor-tests PRODUCT_NAME "omega-vkeys-processor-tests")
target_sources(omega-vkeys-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-vkeys-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vkeys-processor-tests PRIVATE omega-vkeys juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-vkeys-engine-tests omega-vkeys-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-vkeys-preview PRODUCT_NAME "omega-vkeys-preview")
target_sources(omega-vkeys-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-vkeys-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vkeys-preview PRIVATE omega-vkeys juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
