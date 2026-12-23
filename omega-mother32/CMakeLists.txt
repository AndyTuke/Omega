# Omega Mother-32: the semi-modular mono synth with a 32-step sequencer, built on omega-core.
omega_add_plugin(omega-mother32
    PRODUCT_NAME "Omega Mother-32"   PLUGIN_CODE Omot
    CLAP_ID "com.transwarp.omega-mother32"   CLAP_FEATURES instrument synthesizer mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine and the sequencer's panel logic: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-mother32-tests Source/Tests/EngineTests.cpp Source/Audio/Mother32Engine.cpp
    Source/Sequencer/Mother32Sequencer.cpp)
target_compile_features(omega-mother32-tests PRIVATE cxx_std_20)
target_include_directories(omega-mother32-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-mother32-tests COMMAND omega-mother32-tests)
set_tests_properties(omega-mother32-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-mother32-preview PRODUCT_NAME "omega-mother32-preview")
target_sources(omega-mother32-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-mother32-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-mother32-preview PRIVATE omega-mother32 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
