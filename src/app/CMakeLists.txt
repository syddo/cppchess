add_executable(chess_app main.cpp)

set_target_properties(chess_app PROPERTIES OUTPUT_NAME chess)

target_link_libraries(chess_app PRIVATE chess_core raylib)

target_compile_features(chess_app PRIVATE cxx_std_20)

chess_set_warnings(chess_app)
