# Omega Drumtraks: a digital drum machine of 1983 with a recorder of its own for patterns and songs, built on omega-core.
# The name people see is in product-names.json.
omega_add_plugin(omega-drumtraks
    PLUGIN_CODE Odtk
    CLAP_ID "com.transwarp.omega-drumtraks"   CLAP_FEATURES instrument drum drum-machine mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   NEEDS_MIDI_OUTPUT FALSE   INSTRUMENT)

# Unit tests for the circuit, the sequencer and its keys: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-drumtraks-engine-tests Source/Tests/EngineTests.cpp
    Source/Audio/DrumtraksEngine.cpp Source/Audio/DrumtraksRecordings.cpp Source/Sequencer/DrumtraksComposer.cpp)
target_compile_features(omega-drumtraks-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-drumtraks-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: the song's position, saved patterns, the keys, the presets.
juce_add_console_app(omega-drumtraks-processor-tests PRODUCT_NAME "omega-drumtraks-processor-tests")
target_sources(omega-drumtraks-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-drumtraks-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-drumtraks-processor-tests PRIVATE omega-drumtraks omega-core)

foreach(test omega-drumtraks-engine-tests omega-drumtraks-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-drumtraks-preview PRODUCT_NAME "omega-drumtraks-preview")
target_sources(omega-drumtraks-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-drumtraks-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-drumtraks-preview PRIVATE omega-drumtraks omega-core)
