cmake_minimum_required(VERSION 3.24)

project(chess VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(CHESS_BUILD_APP "Build the chess GUI application" ON)
option(CHESS_BUILD_TESTS "Build the test suite" ON)
option(CHESS_SANITIZE "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if(CHESS_SANITIZE AND NOT MSVC)
  add_compile_options(-fsanitize=address,undefined)
  add_link_options(-fsanitize=address,undefined)
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Warnings.cmake)

if(CHESS_BUILD_APP)
  include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Raylib.cmake)
endif()

if(CHESS_BUILD_TESTS)
  enable_testing()
  include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/GoogleTest.cmake)
endif()

add_subdirectory(src/core)

if(CHESS_BUILD_APP)
  add_subdirectory(src/app)
endif()

if(CHESS_BUILD_TESTS)
  add_subdirectory(tests)
endif()
