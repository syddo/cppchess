add_library(chess_core STATIC version.cpp position.cpp)

target_include_directories(chess_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_features(chess_core PUBLIC cxx_std_20)

target_compile_definitions(
  chess_core PUBLIC CHESS_VERSION_STRING="${PROJECT_VERSION}")

chess_set_warnings(chess_core)
