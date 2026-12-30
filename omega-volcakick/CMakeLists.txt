# Omega Volca Kick: a kick drum and bass machine built round a filter that sings on its own, with a sequence of up to 64 steps, on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-volcakick
    PLUGIN_CODE Ovth
    CLAP_ID "com.transwarp.omega-volcakick"   CLAP_FEATURES instrument drum mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-volcakick-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VolcaKickEngine.cpp)
target_compile_features(omega-volcakick-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-volcakick-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the keys and the marks on steps, the presets.
juce_add_console_app(omega-volcakick-processor-tests PRODUCT_NAME "omega-volcakick-processor-tests")
target_sources(omega-volcakick-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-volcakick-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcakick-processor-tests PRIVATE omega-volcakick juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-volcakick-engine-tests omega-volcakick-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-volcakick-preview PRODUCT_NAME "omega-volcakick-preview")
target_sources(omega-volcakick-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-volcakick-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcakick-preview PRIVATE omega-volcakick juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
