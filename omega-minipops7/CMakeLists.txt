# Omega Mini Pops 7: a preset drum machine. Only its rhythms exist so far; the plugin target comes with its sound.
add_executable(omega-minipops7-tests Source/Tests/RhythmTests.cpp)
target_compile_features(omega-minipops7-tests PRIVATE cxx_std_20)
target_include_directories(omega-minipops7-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")
add_test(NAME omega-minipops7-tests COMMAND omega-minipops7-tests)
set_tests_properties(omega-minipops7-tests PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
