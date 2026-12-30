# Omega V-FM: a synth of six operators and six voices, with programs of its own to edit, an arpeggiator, a chorus and a reverb, and a sequence of up to 64 steps, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-vfm
    PLUGIN_CODE Ovfm
    CLAP_ID "com.transwarp.omega-vfm"   CLAP_FEATURES instrument synthesizer
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)
target_link_libraries(omega-vfm-instrument INTERFACE plaits omega-effects)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-vfm-engine-tests Source/Tests/EngineTests.cpp Source/Audio/VFmEngine.cpp
    Source/Audio/FmVoices.cpp Source/Persistence/ProgramBank.cpp Source/Persistence/FactoryPrograms.cpp)
target_link_libraries(omega-vfm-engine-tests PRIVATE plaits omega-effects)
target_compile_features(omega-vfm-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-vfm-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, recorded knobs, the keys and the marks on steps, the presets.
juce_add_console_app(omega-vfm-processor-tests PRODUCT_NAME "omega-vfm-processor-tests")
target_sources(omega-vfm-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-vfm-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vfm-processor-tests PRIVATE omega-vfm juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-vfm-engine-tests omega-vfm-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-vfm-preview PRODUCT_NAME "omega-vfm-preview")
target_sources(omega-vfm-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-vfm-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-vfm-preview PRIVATE omega-vfm juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
