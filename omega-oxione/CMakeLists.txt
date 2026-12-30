# Omega OXI ONE MKII: eight sequencers on a grid of 128 pads, with no sound of its own, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-oxione
    PLUGIN_CODE Oqg8
    CLAP_ID "com.transwarp.omega-oxione"   CLAP_FEATURES instrument note-effect
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   NEEDS_MIDI_OUTPUT TRUE   INSTRUMENT)

# Unit tests for the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-oxione-engine-tests Source/Tests/EngineTests.cpp Source/Audio/OxiOneEngine.cpp)
target_compile_features(omega-oxione-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-oxione-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: the song's position, the notes it sends, the panel.
juce_add_console_app(omega-oxione-processor-tests PRODUCT_NAME "omega-oxione-processor-tests")
target_sources(omega-oxione-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-oxione-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-oxione-processor-tests PRIVATE omega-oxione juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# What the pads, keys and knobs do, without a window: JUCE-free too.
add_executable(omega-oxione-surface-tests Source/Tests/SurfaceTests.cpp Source/UI/OxiOneSurface.cpp)
target_compile_features(omega-oxione-surface-tests PRIVATE cxx_std_20)
target_include_directories(omega-oxione-surface-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")

foreach(test omega-oxione-engine-tests omega-oxione-surface-tests omega-oxione-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-oxione-preview PRODUCT_NAME "omega-oxione-preview")
target_sources(omega-oxione-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-oxione-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-oxione-preview PRIVATE omega-oxione juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
