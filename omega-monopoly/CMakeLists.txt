# Omega MonoPoly: four oscillators shared among the keys, after a synthesizer of 1981, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-monopoly
    PLUGIN_CODE Ompy
    CLAP_ID "com.transwarp.omega-monopoly"   CLAP_FEATURES instrument synthesizer
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its arpeggiator: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-monopoly-engine-tests Source/Tests/EngineTests.cpp Source/Audio/MonoPolyEngine.cpp)
target_compile_features(omega-monopoly-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-monopoly-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: the song's position, saved notes, the presets' loudness.
juce_add_console_app(omega-monopoly-processor-tests PRODUCT_NAME "omega-monopoly-processor-tests")
target_sources(omega-monopoly-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-monopoly-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-monopoly-processor-tests PRIVATE omega-monopoly juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-monopoly-engine-tests omega-monopoly-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-monopoly-preview PRODUCT_NAME "omega-monopoly-preview")
target_sources(omega-monopoly-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-monopoly-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-monopoly-preview PRIVATE omega-monopoly juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
