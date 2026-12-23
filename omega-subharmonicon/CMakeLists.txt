# Omega Subharmonicon: the polyrhythmic analogue synth with subharmonic oscillators, built on omega-core.
omega_add_plugin(omega-subharmonicon
    PRODUCT_NAME "Omega Subharmonicon"   PLUGIN_CODE Osub
    CLAP_ID "com.transwarp.omega-subharmonicon"   CLAP_FEATURES instrument synthesizer stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-subharmonicon-tests Source/Tests/EngineTests.cpp Source/Audio/SubharmoniconEngine.cpp)
target_compile_features(omega-subharmonicon-tests PRIVATE cxx_std_20)
target_include_directories(omega-subharmonicon-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-subharmonicon-tests COMMAND omega-subharmonicon-tests)
set_tests_properties(omega-subharmonicon-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-subharmonicon-preview PRODUCT_NAME "omega-subharmonicon-preview")
target_sources(omega-subharmonicon-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-subharmonicon-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-subharmonicon-preview PRIVATE omega-subharmonicon juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
