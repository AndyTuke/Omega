# Omega LmDrum: a sampled drum machine of 1982, built on omega-core. The plugin target comes with the panel.

# Unit tests for the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-lmdrum-engine-tests Source/Tests/EngineTests.cpp Source/Audio/LmDrumEngine.cpp Source/Audio/LmDrumRecordings.cpp)
target_compile_features(omega-lmdrum-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-lmdrum-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-lmdrum-engine-tests COMMAND omega-lmdrum-engine-tests)
set_tests_properties(omega-lmdrum-engine-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
