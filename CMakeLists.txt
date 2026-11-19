cmake_minimum_required(VERSION 3.10)
project(minorb CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra)

add_library(minorb_lib
  src/lexer/lexer.cpp
  src/ast/ast_printer.cpp
  src/parser/parser.cpp
  src/highlighter/highlighter.cpp)
target_include_directories(minorb_lib PUBLIC src)

add_executable(minorb src/main.cpp)
target_link_libraries(minorb minorb_lib)

enable_testing()
add_executable(lexer_tests tests/lexer_tests.cpp)
target_link_libraries(lexer_tests minorb_lib)
add_test(NAME lexer_tests COMMAND lexer_tests)

add_executable(parser_tests tests/parser_tests.cpp)
target_link_libraries(parser_tests minorb_lib)
add_test(NAME parser_tests COMMAND parser_tests)

add_executable(highlighter_tests tests/highlighter_tests.cpp)
target_link_libraries(highlighter_tests minorb_lib)
add_test(NAME highlighter_tests COMMAND highlighter_tests)
