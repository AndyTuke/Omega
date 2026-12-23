# Omega DFAM: the analogue percussion synth with an eight-step sequencer, built on omega-core.
omega_add_plugin(omega-dfam
    PRODUCT_NAME "Omega DFAM"   PLUGIN_CODE Odfa
    CLAP_ID "com.transwarp.omega-dfam"   CLAP_FEATURES instrument synthesizer drum stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-dfam-tests Source/Tests/EngineTests.cpp Source/Audio/DfamEngine.cpp)
target_compile_features(omega-dfam-tests PRIVATE cxx_std_20)
target_include_directories(omega-dfam-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-dfam-tests COMMAND omega-dfam-tests)
set_tests_properties(omega-dfam-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-dfam-preview PRODUCT_NAME "omega-dfam-preview")
target_sources(omega-dfam-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-dfam-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-dfam-preview PRIVATE omega-dfam juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
