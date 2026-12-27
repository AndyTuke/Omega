# Omega RD-6: an analogue drum machine of 1981, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-rd6
    PLUGIN_CODE Ord6
    CLAP_ID "com.transwarp.omega-rd6"   CLAP_FEATURES instrument drum-machine drum mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the rhythms and the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-rd6-engine-tests Source/Tests/EngineTests.cpp Source/Audio/Rd6Engine.cpp)
target_compile_features(omega-rd6-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-rd6-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would, and the mouse on its panel.
juce_add_console_app(omega-rd6-processor-tests PRODUCT_NAME "omega-rd6-processor-tests")
target_sources(omega-rd6-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-rd6-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-rd6-processor-tests PRIVATE omega-rd6 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-rd6-engine-tests omega-rd6-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-rd6-preview PRODUCT_NAME "omega-rd6-preview")
target_sources(omega-rd6-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-rd6-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-rd6-preview PRIVATE omega-rd6 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
