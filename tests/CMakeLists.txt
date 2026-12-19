add_executable(chess_tests core/version_test.cpp)

target_link_libraries(chess_tests PRIVATE chess_core GTest::gtest_main)

target_compile_features(chess_tests PRIVATE cxx_std_20)

chess_set_warnings(chess_tests)

gtest_discover_tests(chess_tests)
