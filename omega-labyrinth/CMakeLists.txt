# Omega Labyrinth: the generative sequencer synth, built on omega-core.
omega_add_plugin(omega-labyrinth
    PRODUCT_NAME "Omega Labyrinth"   PLUGIN_CODE Olab
    CLAP_ID "com.transwarp.omega-labyrinth"   CLAP_FEATURES instrument synthesizer stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-labyrinth-tests Source/Tests/EngineTests.cpp Source/Audio/LabyrinthEngine.cpp
    Source/Sequencer/GenerativeSequencer.cpp)
target_compile_features(omega-labyrinth-tests PRIVATE cxx_std_20)
target_include_directories(omega-labyrinth-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-labyrinth-tests COMMAND omega-labyrinth-tests)
set_tests_properties(omega-labyrinth-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# Unit tests for the generative sequencer model.
add_executable(omega-labyrinth-sequencer-tests Source/Tests/SequencerModelTests.cpp Source/Sequencer/GenerativeSequencer.cpp)
target_compile_features(omega-labyrinth-sequencer-tests PRIVATE cxx_std_20)
target_include_directories(omega-labyrinth-sequencer-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-labyrinth-sequencer-tests COMMAND omega-labyrinth-sequencer-tests)
set_tests_properties(omega-labyrinth-sequencer-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-labyrinth-preview PRODUCT_NAME "omega-labyrinth-preview")
target_sources(omega-labyrinth-preview PRIVATE Source/Tests/PanelPreview.cpp)
target_include_directories(omega-labyrinth-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-labyrinth-preview PRIVATE omega-labyrinth juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
