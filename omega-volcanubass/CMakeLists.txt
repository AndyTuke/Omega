# Omega Volca Nubass: a bass machine with a valve oscillator, an overdrive and a sequence of up to 64 steps, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-volcanubass
    PLUGIN_CODE Ovtb
    CLAP_ID "com.transwarp.omega-volcanubass"   CLAP_FEATURES instrument synthesizer mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-volcanubass-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VolcaNubassEngine.cpp)
target_compile_features(omega-volcanubass-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-volcanubass-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the keys and the marks on steps, the presets.
juce_add_console_app(omega-volcanubass-processor-tests PRODUCT_NAME "omega-volcanubass-processor-tests")
target_sources(omega-volcanubass-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-volcanubass-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcanubass-processor-tests PRIVATE omega-volcanubass juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-volcanubass-engine-tests omega-volcanubass-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-volcanubass-preview PRODUCT_NAME "omega-volcanubass-preview")
target_sources(omega-volcanubass-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-volcanubass-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-volcanubass-preview PRIVATE omega-volcanubass juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
