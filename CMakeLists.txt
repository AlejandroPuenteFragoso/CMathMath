cmake_minimum_required(VERSION 3.10)

project(cpp_interpreter)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(
    interpreter
    src/main/main.cpp
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/ast/astPrinter.cpp
    src/runtime/interpreter.cpp
    src/runtime/environment.cpp
    "src/ast/expr.h" "src/ast/stmt.h" "src/parser/parser.h")

# Tests (opcional). Configurar con: cmake -B build -DBUILD_TESTING=ON
option(BUILD_TESTING "Compilar la suite de tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
