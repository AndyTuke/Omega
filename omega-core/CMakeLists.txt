# What every Omega plugin has in common is compiled once, here, and linked by all of them; no plugin, test or preview program
# links a juce:: module itself, or it would compile JUCE again.

# The JUCE settings of every Omega binary, the one list of them: omega-juce and the plugins' wrappers must be built alike.
add_library(omega-juce-settings INTERFACE)
target_compile_definitions(omega-juce-settings INTERFACE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# omega-juce: JUCE. It passes on its headers and settings but not the modules, whose sources would come along.
add_library(omega-juce STATIC)
target_compile_features(omega-juce PUBLIC cxx_std_20)
target_link_libraries(omega-juce
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_lto_flags
    PUBLIC
        omega-juce-settings
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
target_compile_definitions(omega-juce INTERFACE $<TARGET_PROPERTY:omega-juce,COMPILE_DEFINITIONS>)
target_include_directories(omega-juce INTERFACE $<TARGET_PROPERTY:omega-juce,INCLUDE_DIRECTORIES>)
# The name a screen reader is given. An option, not a definition: those are passed on, and each plugin has a name of its own.
target_compile_options(omega-juce PRIVATE "-DJucePlugin_Name=\"${OMEGA_COMPANY_NAME}\"")

# omega-core: our own platform. It never depends on a plugin: plugins link omega-core, never the reverse.
add_library(omega-core STATIC)

target_sources(omega-core PRIVATE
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
    "${CMAKE_CURRENT_SOURCE_DIR}/UI/CharacterScreen.cpp"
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
    "${CMAKE_CURRENT_SOURCE_DIR}/Persistence/SoundFile.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Persistence/MotionState.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Persistence/StepNoteState.cpp")

target_include_directories(omega-core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${OMEGA_STAMP_DIR}")

# The pictures of the panels' parts, rendered by tools/panel-art; a product's own face is in its Source/UI/Art. A library of its own, so they compile once.
file(GLOB OMEGA_PANEL_ART CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/UI/Art/*.webp")
juce_add_binary_data(omega-panel-art HEADER_NAME PanelArtData.h NAMESPACE omega_panel_art SOURCES ${OMEGA_PANEL_ART})

target_link_libraries(omega-core
    PUBLIC
        omega-panel-art
        omega-juce
    PRIVATE
        juce::juce_recommended_lto_flags)

# The effects a mixer or an effect plugin uses (Audio/Effects). A target of its own, so a device without effects compiles
# neither them nor the reverb library. Only Reverb.cpp includes that library.
add_library(omega-effects STATIC)
target_compile_features(omega-effects PUBLIC cxx_std_20)
target_sources(omega-effects PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Audio/Effects/Reverb.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Audio/Effects/InsertTypes.cpp")
target_include_directories(omega-effects PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(omega-effects SYSTEM PUBLIC
    "${CMAKE_SOURCE_DIR}/ThirdParty/signalsmith-basics/include" "${CMAKE_SOURCE_DIR}/ThirdParty/signalsmith-dsp/include")
target_compile_definitions(omega-effects PUBLIC _USE_MATH_DEFINES)
target_link_libraries(omega-effects PRIVATE juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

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

# The patch cables under the mouse.
juce_add_console_app(omega-patch-panel-tests PRODUCT_NAME "omega-patch-panel-tests")
target_sources(omega-patch-panel-tests PRIVATE Tests/PatchPanelTests.cpp Tests/NoVersion.cpp)
target_link_libraries(omega-patch-panel-tests PRIVATE omega-core)
add_test(NAME omega-patch-panel-tests COMMAND omega-patch-panel-tests)
set_tests_properties(omega-patch-panel-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
