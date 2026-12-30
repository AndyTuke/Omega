# Omega Volca Modular: a small modular synth with fifty pins to patch and a sequence of up to 64 steps, on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-volcamodular
    PLUGIN_CODE Ovmd
    CLAP_ID "com.transwarp.omega-volcamodular"   CLAP_FEATURES instrument synthesizer mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-volcamodular-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VolcaModularEngine.cpp)
target_compile_features(omega-volcamodular-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-volcamodular-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the keys and the marks on steps, the presets.
juce_add_console_app(omega-volcamodular-processor-tests PRODUCT_NAME "omega-volcamodular-processor-tests")
target_sources(omega-volcamodular-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-volcamodular-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcamodular-processor-tests PRIVATE omega-volcamodular juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-volcamodular-engine-tests omega-volcamodular-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-volcamodular-preview PRODUCT_NAME "omega-volcamodular-preview")
target_sources(omega-volcamodular-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-volcamodular-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcamodular-preview PRIVATE omega-volcamodular juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
