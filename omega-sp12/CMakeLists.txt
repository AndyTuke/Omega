# Omega SP-12: a sampling drum machine of 1985 with a recorder of its own for segments and songs, built on omega-core.
# The name people see is in product-names.json.
omega_add_plugin(omega-sp12
    PLUGIN_CODE Os12
    CLAP_ID "com.transwarp.omega-sp12"   CLAP_FEATURES instrument drum drum-machine sampler mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   NEEDS_MIDI_OUTPUT FALSE   INSTRUMENT)

# Unit tests for the circuit, the sequencer and its keys: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-sp12-engine-tests Source/Tests/EngineTests.cpp
    Source/Audio/Sp12Engine.cpp Source/Audio/Sp12Recordings.cpp Source/Sequencer/Sp12Composer.cpp)
target_compile_features(omega-sp12-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-sp12-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: the song's position, saved patterns, the keys, the presets.
juce_add_console_app(omega-sp12-processor-tests PRODUCT_NAME "omega-sp12-processor-tests")
target_sources(omega-sp12-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-sp12-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-sp12-processor-tests PRIVATE omega-sp12 omega-core)

foreach(test omega-sp12-engine-tests omega-sp12-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-sp12-preview PRODUCT_NAME "omega-sp12-preview")
target_sources(omega-sp12-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-sp12-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-sp12-preview PRIVATE omega-sp12 omega-core)
