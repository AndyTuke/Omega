# Omega SY-1: a two-channel percussion synthesizer after one of 1979, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-sy1
    PLUGIN_CODE Osy1
    CLAP_ID "com.transwarp.omega-sy1"   CLAP_FEATURES instrument synthesizer drum
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-sy1-engine-tests Source/Tests/EngineTests.cpp Source/Audio/Sy1Engine.cpp)
target_compile_features(omega-sy1-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-sy1-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: MIDI, saving, the presets, the panel.
juce_add_console_app(omega-sy1-processor-tests PRODUCT_NAME "omega-sy1-processor-tests")
target_sources(omega-sy1-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-sy1-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-sy1-processor-tests PRIVATE omega-sy1 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-sy1-engine-tests omega-sy1-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-sy1-preview PRODUCT_NAME "omega-sy1-preview")
target_sources(omega-sy1-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-sy1-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-sy1-preview PRIVATE omega-sy1 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
