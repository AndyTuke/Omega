# Omega LmDrum: a sampled drum machine of 1982, built on omega-core. The plugin target comes with the panel.

# Unit tests for the engine and its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-lmdrum-engine-tests Source/Tests/EngineTests.cpp Source/Audio/LmDrumEngine.cpp Source/Audio/LmDrumRecordings.cpp)
target_compile_features(omega-lmdrum-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-lmdrum-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: stereo out, the song's position, saved patterns.
juce_add_console_app(omega-lmdrum-processor-tests PRODUCT_NAME "omega-lmdrum-processor-tests")
target_sources(omega-lmdrum-processor-tests PRIVATE
    Source/Tests/ProcessorTests.cpp Source/Plugin/LmDrumProcessor.cpp Source/Audio/LmDrumEngine.cpp Source/Audio/LmDrumRecordings.cpp)
target_include_directories(omega-lmdrum-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_link_libraries(omega-lmdrum-processor-tests PRIVATE omega-core
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
target_compile_definitions(omega-lmdrum-processor-tests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)

foreach(test omega-lmdrum-engine-tests omega-lmdrum-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()
