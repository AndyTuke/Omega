# Omega V-Modular: a small modular synth with fifty pins to patch and a sequence of up to 64 steps, on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-vmodular
    PLUGIN_CODE Ovmd
    CLAP_ID "com.transwarp.omega-vmodular"   CLAP_FEATURES instrument synthesizer mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-vmodular-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VModularEngine.cpp)
target_compile_features(omega-vmodular-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-vmodular-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the keys and the marks on steps, the presets.
juce_add_console_app(omega-vmodular-processor-tests PRODUCT_NAME "omega-vmodular-processor-tests")
target_sources(omega-vmodular-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-vmodular-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vmodular-processor-tests PRIVATE omega-vmodular juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-vmodular-engine-tests omega-vmodular-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-vmodular-preview PRODUCT_NAME "omega-vmodular-preview")
target_sources(omega-vmodular-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-vmodular-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vmodular-preview PRIVATE omega-vmodular juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
