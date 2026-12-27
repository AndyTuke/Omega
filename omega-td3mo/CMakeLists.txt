# Omega TD-3-MO: the TD-3 with more knobs and sockets. Engine, sequencer and panel are the TD-3's, in omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-td3mo
    PLUGIN_CODE Otdm
    CLAP_ID "com.transwarp.omega-td3mo"   CLAP_FEATURES instrument synthesizer
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# The processor driven as a host would: the song's position, saved patterns, the keys, the presets.
juce_add_console_app(omega-td3mo-processor-tests PRODUCT_NAME "omega-td3mo-processor-tests")
target_sources(omega-td3mo-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-td3mo-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-td3mo-processor-tests PRIVATE omega-td3mo juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

add_test(NAME omega-td3mo-processor-tests COMMAND omega-td3mo-processor-tests)
set_tests_properties(omega-td3mo-processor-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-td3mo-preview PRODUCT_NAME "omega-td3mo-preview")
target_sources(omega-td3mo-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-td3mo-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-td3mo-preview PRIVATE omega-td3mo juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
