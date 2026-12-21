# Omega Labyrinth: the generative sequencer synth, built on omega-core.
omega_add_plugin(omega-labyrinth
    PRODUCT_NAME "Omega Labyrinth"   PLUGIN_CODE Olab
    CLAP_ID "com.transwarp.omega-labyrinth"   CLAP_FEATURES instrument synthesizer stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE)

# Unit tests for the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-labyrinth-tests Source/Tests/EngineTests.cpp Source/Audio/LabyrinthEngine.cpp
    Source/Sequencer/GenerativeSequencer.cpp)
target_compile_features(omega-labyrinth-tests PRIVATE cxx_std_20)
target_include_directories(omega-labyrinth-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-labyrinth-tests COMMAND omega-labyrinth-tests)

# Unit tests for the generative sequencer model.
add_executable(omega-labyrinth-sequencer-tests Source/Tests/SequencerModelTests.cpp Source/Sequencer/GenerativeSequencer.cpp)
target_compile_features(omega-labyrinth-sequencer-tests PRIVATE cxx_std_20)
target_include_directories(omega-labyrinth-sequencer-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-labyrinth-sequencer-tests COMMAND omega-labyrinth-sequencer-tests)
