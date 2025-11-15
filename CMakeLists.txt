cmake_minimum_required(VERSION 3.15)
project(SpecterCC VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -pedantic)
endif()

include_directories(${CMAKE_SOURCE_DIR}/include)

set(LEXER_SOURCES
    src/lexer/Lexer.cpp
)

set(PARSER_SOURCES
    src/parser/Parser.cpp
)

set(AST_SOURCES
    src/ast/Type.cpp
)

set(SEMANTIC_SOURCES
    src/semantic/SemanticAnalyzer.cpp
)

set(CODEGEN_SOURCES
    src/codegen/CodeGenerator.cpp
)

set(ALL_SOURCES
    ${LEXER_SOURCES}
    ${PARSER_SOURCES}
    ${AST_SOURCES}
    ${SEMANTIC_SOURCES}
    ${CODEGEN_SOURCES}
)

add_executable(spectercc
    src/main.cpp
    ${ALL_SOURCES}
)

target_include_directories(spectercc PRIVATE ${CMAKE_SOURCE_DIR}/include)
