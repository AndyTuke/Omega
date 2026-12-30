# Omega Boom Chick: five analogue-style drum voices and six tracks that go round by themselves, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-boomchick
    PLUGIN_CODE Obc5
    CLAP_ID "com.transwarp.omega-boomchick"   CLAP_FEATURES instrument drum-machine drum mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   NEEDS_MIDI_OUTPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-boomchick-engine-tests Source/Tests/EngineTests.cpp Source/Audio/BoomChickEngine.cpp)
target_compile_features(omega-boomchick-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-boomchick-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, choosing sequences, the notes it sends, the presets.
juce_add_console_app(omega-boomchick-processor-tests PRODUCT_NAME "omega-boomchick-processor-tests")
target_sources(omega-boomchick-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-boomchick-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-boomchick-processor-tests PRIVATE omega-boomchick juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-boomchick-engine-tests omega-boomchick-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-boomchick-preview PRODUCT_NAME "omega-boomchick-preview")
target_sources(omega-boomchick-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-boomchick-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-boomchick-preview PRIVATE omega-boomchick juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
