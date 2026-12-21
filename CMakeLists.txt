cmake_minimum_required(VERSION 3.20)
project(mfy LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic)

add_library(mfy_common src/common/diagnostic.cpp src/common/source.cpp)
target_include_directories(mfy_common PUBLIC ${PROJECT_SOURCE_DIR}/src)
add_library(mfy_tokens src/tokens/token.cpp)
target_link_libraries(mfy_tokens PUBLIC mfy_common)
add_library(mfy_scanner src/scanner/cursor.cpp src/scanner/dfa.cpp src/scanner/automat_gen.cpp src/scanner/scanner.cpp src/scanner/BigInteger.cpp)
target_link_libraries(mfy_scanner PUBLIC mfy_tokens)

add_library(mfy_ast src/ast/print.cpp)
target_link_libraries(mfy_ast PUBLIC mfy_tokens)

add_library(mfy_parser src/parser/grammar.cpp src/parser/parser.cpp src/parser/ast_builder.cpp)
target_link_libraries(mfy_parser PUBLIC mfy_ast)

add_executable(mfy src/main.cpp)
target_link_libraries(mfy PRIVATE mfy_scanner mfy_parser)

if(BUILD_TESTING)
    add_executable(parser_api_tests tests/parser_api_tests.cpp)
    target_link_libraries(parser_api_tests PRIVATE mfy_scanner mfy_parser)
    add_test(NAME parser_api_tests COMMAND parser_api_tests)
    add_test(NAME ast_output
        COMMAND ${CMAKE_COMMAND} "-DMFY=$<TARGET_FILE:mfy>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_ast_output.cmake")
endif()
