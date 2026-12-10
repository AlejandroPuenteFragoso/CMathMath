#include <doctest/doctest.h>

#include <memory>
#include <string>

#include "ast/stmt.h"
#include "error/parseErrors.h"
#include "error/sourceError.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "runtime/environment.h"
#include "runtime/interpreter.h"

static Program parseProgram(const std::string& source) {
    Lexer lexer(source);
    lexer.scanTokens();
    Parser parser(lexer.getTokens());
    return parser.parseProgram();
}

static std::optional<Value> interpretProgram(
    Interpreter& interpreter,
    const std::string& source
) {
    auto program = parseProgram(source);
    return interpreter.interpret(program);
}

TEST_CASE("Parser: builds variable and expression statements") {
    auto program = parseProgram("var x = 5; x * 2");

    REQUIRE(program.size() == 2);
    auto* declaration = dynamic_cast<VarStmt*>(program[0].get());
    REQUIRE(declaration != nullptr);
    CHECK(declaration->name.lexeme == "x");
    REQUIRE(declaration->initializer != nullptr);

    auto* expression = dynamic_cast<ExpressionStmt*>(program[1].get());
    REQUIRE(expression != nullptr);
    auto* multiplication = dynamic_cast<Binary*>(expression->expression.get());
    REQUIRE(multiplication != nullptr);
    auto* variable = dynamic_cast<Variable*>(multiplication->left.get());
    REQUIRE(variable != nullptr);
    CHECK(variable->name.lexeme == "x");
}

TEST_CASE("Parser: assignment is right-associative") {
    auto program = parseProgram("a = b = 3");

    REQUIRE(program.size() == 1);
    auto* statement = dynamic_cast<ExpressionStmt*>(program[0].get());
    REQUIRE(statement != nullptr);
    auto* outer = dynamic_cast<Assign*>(statement->expression.get());
    REQUIRE(outer != nullptr);
    CHECK(outer->name.lexeme == "a");
    auto* inner = dynamic_cast<Assign*>(outer->value.get());
    REQUIRE(inner != nullptr);
    CHECK(inner->name.lexeme == "b");
}

TEST_CASE("Parser: rejects invalid assignment targets") {
    CHECK_THROWS_WITH(
        parseProgram("(a + b) = 3"),
        "1 parse error:\n"
        "Error [line 1, column 9]: Invalid assignment target"
    );
}

TEST_CASE("Parser: variable declarations require a semicolon") {
    CHECK_THROWS_WITH(
        parseProgram("var x = 5"),
        "1 parse error:\n"
        "Error [line 1, column 10]: Expected ';' after variable declaration"
    );
}

TEST_CASE("Environment: defines, reads and assigns values") {
    Environment environment;
    const Token name(tokenType::IDENTIFIER, "score", 2, 4);

    environment.define("score", 10.0);
    CHECK(std::get<double>(environment.get(name)) == doctest::Approx(10.0));

    environment.assign(name, 12.0);
    CHECK(std::get<double>(environment.get(name)) == doctest::Approx(12.0));
}

TEST_CASE("Environment: undefined variables carry their source position") {
    Environment environment;
    const Token name(tokenType::IDENTIFIER, "missing", 3, 7);

    try {
        environment.get(name);
        FAIL("Expected SourceError");
    }
    catch (const SourceError& error) {
        CHECK(error.line == 3);
        CHECK(error.column == 7);
        CHECK(std::string(error.what()) ==
              "Error [line 3, column 7]: Undefined variable 'missing'");
    }
}

TEST_CASE("Interpreter: declares, reads and reassigns variables") {
    Interpreter interpreter;
    auto result = interpretProgram(
        interpreter,
        "var x = 5; var y = x * 2; y + 1"
    );

    REQUIRE(result.has_value());
    CHECK(std::get<double>(*result) == doctest::Approx(11.0));

    Interpreter assignmentInterpreter;
    auto assigned = interpretProgram(
        assignmentInterpreter,
        "var value = 1; value = 7; value"
    );
    REQUIRE(assigned.has_value());
    CHECK(std::get<double>(*assigned) == doctest::Approx(7.0));
}

TEST_CASE("Interpreter: declarations without initializers contain nil") {
    Interpreter interpreter;
    auto result = interpretProgram(interpreter, "var empty; empty");

    REQUIRE(result.has_value());
    CHECK(std::holds_alternative<std::monostate>(*result));
}

TEST_CASE("Interpreter: evaluates chained assignments") {
    Interpreter interpreter;
    auto result = interpretProgram(
        interpreter,
        "var a; var b; a = b = 3; a + b"
    );

    REQUIRE(result.has_value());
    CHECK(std::get<double>(*result) == doctest::Approx(6.0));
}

TEST_CASE("Interpreter: undeclared variables report the identifier position") {
    Interpreter interpreter;

    try {
        interpretProgram(interpreter, "missing + 1");
        FAIL("Expected SourceError");
    }
    catch (const SourceError& error) {
        CHECK(error.line == 1);
        CHECK(error.column == 1);
        CHECK(std::string(error.what()) ==
              "Error [line 1, column 1]: Undefined variable 'missing'");
    }
}

TEST_CASE("Interpreter: assignment does not create undeclared variables") {
    Interpreter interpreter;

    try {
        interpretProgram(interpreter, "missing = 3");
        FAIL("Expected SourceError");
    }
    catch (const SourceError& error) {
        CHECK(error.line == 1);
        CHECK(error.column == 1);
        CHECK(std::string(error.what()) ==
              "Error [line 1, column 1]: Undefined variable 'missing'");
    }
}

TEST_CASE("Interpreter: variables persist across separate inputs") {
    Interpreter interpreter;

    const auto declaration = interpretProgram(interpreter, "var x = 5;");
    CHECK_FALSE(declaration.has_value());

    const auto use = interpretProgram(interpreter, "x * 2");
    REQUIRE(use.has_value());
    CHECK(std::get<double>(*use) == doctest::Approx(10.0));
}

TEST_CASE("Interpreter: environments are isolated between sessions") {
    Interpreter firstSession;
    Interpreter secondSession;

    interpretProgram(firstSession, "var x = 5;");
    CHECK_THROWS_AS(
        interpretProgram(secondSession, "x"),
        SourceError
    );
}
