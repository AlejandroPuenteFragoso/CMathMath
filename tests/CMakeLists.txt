# Esqueleto de tests para CMathMath.
# Usa doctest (single-header) traído con FetchContent: no hay que instalar nada.
include(FetchContent)

# doctest v2.4.11 declara un cmake_minimum_required antiguo; este ajuste permite
# que sea configurable por versiones modernas de CMake (>= 4.0).
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.4.11
)
FetchContent_MakeAvailable(doctest)

add_executable(cmathmath_tests
    test_main.cpp
    test_lexer.cpp
    test_parser.cpp
    test_evaluator.cpp
    test_ast_printer.cpp
    test_source_error.cpp
    test_variables.cpp
    test_parser_recovery.cpp
    # Fuentes del proyecto bajo prueba:
    ${CMAKE_SOURCE_DIR}/src/lexer/lexer.cpp
    ${CMAKE_SOURCE_DIR}/src/parser/parser.cpp
    ${CMAKE_SOURCE_DIR}/src/ast/astPrinter.cpp
    ${CMAKE_SOURCE_DIR}/src/runtime/interpreter.cpp
    ${CMAKE_SOURCE_DIR}/src/runtime/environment.cpp
)

# Permite incluir como "lexer/lexer.h", "parser/parser.h", etc.
target_include_directories(cmathmath_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(cmathmath_tests PRIVATE doctest::doctest)

add_test(NAME cmathmath_tests COMMAND cmathmath_tests)
