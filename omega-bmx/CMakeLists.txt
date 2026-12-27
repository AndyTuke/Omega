# Omega BMX: a sampled drum machine after one of 1981, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-bmx
    PLUGIN_CODE Obmx
    CLAP_ID "com.transwarp.omega-bmx"   CLAP_FEATURES instrument drum-machine drum stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine and its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-bmx-engine-tests Source/Tests/EngineTests.cpp Source/Audio/BmxEngine.cpp Source/Audio/BmxRecordings.cpp)
target_compile_features(omega-bmx-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-bmx-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: stereo out, the song's position, saved patterns.
juce_add_console_app(omega-bmx-processor-tests PRODUCT_NAME "omega-bmx-processor-tests")
target_sources(omega-bmx-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-bmx-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-bmx-processor-tests PRIVATE omega-bmx juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-bmx-engine-tests omega-bmx-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-bmx-preview PRODUCT_NAME "omega-bmx-preview")
target_sources(omega-bmx-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-bmx-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-bmx-preview PRIVATE omega-bmx juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
