# omega-core: the shared platform every Omega plugin links. An INTERFACE library, so its
# sources compile into each plugin with that plugin's JUCE settings.
# omega-core never depends on a plugin: plugins link omega-core, never the reverse.
add_library(omega-core INTERFACE)
target_compile_features(omega-core INTERFACE cxx_std_20)

target_sources(omega-core INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/Plugin/ProcessorBase.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Plugin/SynthProcessor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Plugin/DrumMachineProcessor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Plugin/BassLineProcessor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Plugin/MotionProcessor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Plugin/RhythmBoxProcessor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/EditorBase.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/PanelEditor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/OmegaLookAndFeel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/PanelArt.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/PanelControls.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/PanelPrinter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/PadGrid.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/LitKey.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/PixelScreen.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/BassLineEditor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/BassLinePanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/BassLinePrint.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/DrumPanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/DrumPanelBase.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/DesignerPanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/DigitDisplay.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/DrumScreen.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/StepKeyPanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/StepBoxPanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/TouchKeyEditor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/NoteKeyEditor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/PatchPanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/ParameterCableModel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/NumberBox.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/PresetBar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/TopBar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/LevelMeter.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Persistence/PresetManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Persistence/DrumPatternState.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Persistence/SampleBank.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Persistence/MotionState.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Persistence/StepNoteState.cpp")

target_include_directories(omega-core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}" "${OMEGA_STAMP_DIR}")

# The pictures of the panels' parts, rendered by tools/panel-art; a product's own face is in its Source/UI/Art. A library of its own, so they compile once.
file(GLOB OMEGA_PANEL_ART CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/UI/Art/*.webp")
juce_add_binary_data(omega-panel-art HEADER_NAME PanelArtData.h NAMESPACE omega_panel_art SOURCES ${OMEGA_PANEL_ART})

target_link_libraries(omega-core INTERFACE
    omega-panel-art
    juce::juce_audio_utils
    juce::juce_dsp)

# The effects a mixer or an effect plugin uses (Audio/Effects). A target of its own, so a device without effects compiles
# neither them nor the reverb library. Only Reverb.cpp includes that library.
add_library(omega-effects INTERFACE)
target_sources(omega-effects INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/Audio/Effects/Reverb.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Audio/Effects/InsertTypes.cpp")
target_include_directories(omega-effects INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(omega-effects SYSTEM INTERFACE
    "${CMAKE_SOURCE_DIR}/ThirdParty/signalsmith-basics/include" "${CMAKE_SOURCE_DIR}/ThirdParty/signalsmith-dsp/include")
target_compile_definitions(omega-effects INTERFACE _USE_MATH_DEFINES)

# Unit tests for the JUCE-free parts of omega-core (patch bay, edge detector); run with ctest.
add_executable(omega-core-tests Tests/PatchBayTests.cpp)
target_compile_features(omega-core-tests PRIVATE cxx_std_20)
target_include_directories(omega-core-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME omega-core-tests COMMAND omega-core-tests)
set_tests_properties(omega-core-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# Unit tests for the quantiser and the clocks.
add_executable(omega-sequencer-tests Tests/SequencerCoreTests.cpp)
target_compile_features(omega-sequencer-tests PRIVATE cxx_std_20)
target_include_directories(omega-sequencer-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME omega-sequencer-tests COMMAND omega-sequencer-tests)
set_tests_properties(omega-sequencer-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# Unit tests for the shared 16-key drum sequencer.
add_executable(omega-drum-sequencer-tests Tests/DrumSequencerTests.cpp)
target_compile_features(omega-drum-sequencer-tests PRIVATE cxx_std_20)
target_include_directories(omega-drum-sequencer-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME omega-drum-sequencer-tests COMMAND omega-drum-sequencer-tests)
set_tests_properties(omega-drum-sequencer-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# Unit tests for the tracks that run by themselves, and the rhythm makers.
add_executable(omega-track-sequencer-tests Tests/TrackSequencerTests.cpp)
target_compile_features(omega-track-sequencer-tests PRIVATE cxx_std_20)
target_include_directories(omega-track-sequencer-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME omega-track-sequencer-tests COMMAND omega-track-sequencer-tests)
set_tests_properties(omega-track-sequencer-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# Unit tests for the shared audio building blocks (oscillator, noise, envelope, filter, folder, ...).
add_executable(omega-audio-tests Tests/AudioBlocksTests.cpp)
target_compile_features(omega-audio-tests PRIVATE cxx_std_20)
target_include_directories(omega-audio-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME omega-audio-tests COMMAND omega-audio-tests)

# Unit tests for the effects.
add_executable(omega-effects-tests Tests/EffectsTests.cpp)
target_compile_features(omega-effects-tests PRIVATE cxx_std_20)
target_link_libraries(omega-effects-tests PRIVATE omega-effects)
add_test(NAME omega-effects-tests COMMAND omega-effects-tests)
set_tests_properties(omega-effects-tests PROPERTIES TIMEOUT 300)
set_tests_properties(omega-audio-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# The patch cables under the mouse. It compiles the shared platform once more, with JUCE.
juce_add_console_app(omega-patch-panel-tests PRODUCT_NAME "omega-patch-panel-tests")
target_sources(omega-patch-panel-tests PRIVATE Tests/PatchPanelTests.cpp)
target_link_libraries(omega-patch-panel-tests PRIVATE omega-core juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
target_compile_definitions(omega-patch-panel-tests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
add_test(NAME omega-patch-panel-tests COMMAND omega-patch-panel-tests)
set_tests_properties(omega-patch-panel-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
