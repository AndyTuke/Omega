# Omega Volca Sample: ten parts of samples at 31.25 kHz with a 16-step sequencer that remembers knobs, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-volcasample
    PLUGIN_CODE Ovsm
    CLAP_ID "com.transwarp.omega-volcasample"   CLAP_FEATURES instrument drum-machine sampler stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-volcasample-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VolcaSampleEngine.cpp Source/Audio/VolcaSampleRecordings.cpp)
target_compile_features(omega-volcasample-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-volcasample-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects with a player's own sounds, the knobs of each sequence, the presets.
juce_add_console_app(omega-volcasample-processor-tests PRODUCT_NAME "omega-volcasample-processor-tests")
target_sources(omega-volcasample-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-volcasample-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcasample-processor-tests PRIVATE omega-volcasample juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-volcasample-engine-tests omega-volcasample-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-volcasample-preview PRODUCT_NAME "omega-volcasample-preview")
target_sources(omega-volcasample-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-volcasample-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcasample-preview PRIVATE omega-volcasample juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
