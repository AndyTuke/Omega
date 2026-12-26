# Omega LmDrum: a sampled drum machine of 1982, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-lmdrum
    PLUGIN_CODE Olmd
    CLAP_ID "com.transwarp.omega-lmdrum"   CLAP_FEATURES instrument drum-machine drum stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine and its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-lmdrum-engine-tests Source/Tests/EngineTests.cpp Source/Audio/LmDrumEngine.cpp Source/Audio/LmDrumRecordings.cpp)
target_compile_features(omega-lmdrum-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-lmdrum-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: stereo out, the song's position, saved patterns.
juce_add_console_app(omega-lmdrum-processor-tests PRODUCT_NAME "omega-lmdrum-processor-tests")
target_sources(omega-lmdrum-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-lmdrum-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-lmdrum-processor-tests PRIVATE omega-lmdrum juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-lmdrum-engine-tests omega-lmdrum-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-lmdrum-preview PRODUCT_NAME "omega-lmdrum-preview")
target_sources(omega-lmdrum-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-lmdrum-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-lmdrum-preview PRIVATE omega-lmdrum juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
