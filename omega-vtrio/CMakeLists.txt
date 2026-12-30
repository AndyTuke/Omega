# Omega V-Trio: a bass machine with three oscillators, each with a sequence of its own of up to 64 steps, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-vtrio
    PLUGIN_CODE Ovtr
    CLAP_ID "com.transwarp.omega-vtrio"   CLAP_FEATURES instrument synthesizer mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-vtrio-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VTrioEngine.cpp)
target_compile_features(omega-vtrio-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-vtrio-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the keys and the groups, the presets.
juce_add_console_app(omega-vtrio-processor-tests PRODUCT_NAME "omega-vtrio-processor-tests")
target_sources(omega-vtrio-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-vtrio-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vtrio-processor-tests PRIVATE omega-vtrio juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-vtrio-engine-tests omega-vtrio-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-vtrio-preview PRODUCT_NAME "omega-vtrio-preview")
target_sources(omega-vtrio-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-vtrio-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vtrio-preview PRIVATE omega-vtrio juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
