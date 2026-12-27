# Omega RD-78: a preset rhythm box of 1978 made programmable, built on omega-core. The name people see is in product-names.json.

# Unit tests for the rhythms and the engine: JUCE-free, so plain executables (run with ctest).
add_executable(omega-rd78-engine-tests Source/Tests/EngineTests.cpp Source/Audio/Rd78Engine.cpp)
target_compile_features(omega-rd78-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-rd78-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-rd78-engine-tests COMMAND omega-rd78-engine-tests)
set_tests_properties(omega-rd78-engine-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
