cmake_minimum_required(VERSION 3.10)
project(minorb CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra)

add_library(minorb_lib src/lexer/lexer.cpp)
target_include_directories(minorb_lib PUBLIC src)

add_executable(minorb src/main.cpp)
target_link_libraries(minorb minorb_lib)

enable_testing()
add_executable(lexer_tests tests/lexer_tests.cpp)
target_link_libraries(lexer_tests minorb_lib)
add_test(NAME lexer_tests COMMAND lexer_tests)
