# Omega Volca Bass: a bass machine with three oscillators, each with a sequence of its own of up to 64 steps, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-volcabass
    PLUGIN_CODE Ovtr
    CLAP_ID "com.transwarp.omega-volcabass"   CLAP_FEATURES instrument synthesizer mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-volcabass-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VolcaBassEngine.cpp)
target_compile_features(omega-volcabass-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-volcabass-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the keys and the groups, the presets.
juce_add_console_app(omega-volcabass-processor-tests PRODUCT_NAME "omega-volcabass-processor-tests")
target_sources(omega-volcabass-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-volcabass-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcabass-processor-tests PRIVATE omega-volcabass juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-volcabass-engine-tests omega-volcabass-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-volcabass-preview PRODUCT_NAME "omega-volcabass-preview")
target_sources(omega-volcabass-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-volcabass-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcabass-preview PRIVATE omega-volcabass juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
