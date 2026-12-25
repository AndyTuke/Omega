# Omega SDS-3: the four-channel analogue drum synth, built on omega-core.
omega_add_plugin(omega-sds3
    PRODUCT_NAME "Omega SDS-3"   PLUGIN_CODE Osd3
    CLAP_ID "com.transwarp.omega-sds3"   CLAP_FEATURES instrument synthesizer drum stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-sds3-tests Source/Tests/EngineTests.cpp Source/Audio/Sds3Engine.cpp)
target_compile_features(omega-sds3-tests PRIVATE cxx_std_20)
target_include_directories(omega-sds3-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-sds3-tests COMMAND omega-sds3-tests)
set_tests_properties(omega-sds3-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-sds3-preview PRODUCT_NAME "omega-sds3-preview")
target_sources(omega-sds3-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-sds3-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-sds3-preview PRIVATE omega-sds3 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
