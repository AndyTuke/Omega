# Omega V-Sample: ten parts of samples at 31.25 kHz with a 16-step sequencer that remembers knobs, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-vsample
    PLUGIN_CODE Ovsm
    CLAP_ID "com.transwarp.omega-vsample"   CLAP_FEATURES instrument drum-machine sampler stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-vsample-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VSampleEngine.cpp Source/Audio/VSampleRecordings.cpp)
target_compile_features(omega-vsample-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-vsample-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects with a player's own sounds, the knobs of each sequence, the presets.
juce_add_console_app(omega-vsample-processor-tests PRODUCT_NAME "omega-vsample-processor-tests")
target_sources(omega-vsample-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-vsample-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vsample-processor-tests PRIVATE omega-vsample juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-vsample-engine-tests omega-vsample-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-vsample-preview PRODUCT_NAME "omega-vsample-preview")
target_sources(omega-vsample-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-vsample-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vsample-preview PRIVATE omega-vsample juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
