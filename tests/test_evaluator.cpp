// Tests de evaluación: comprueban los valores producidos por el AST.
#include <doctest/doctest.h>
#include <stdexcept>
#include <string>
#include "error/sourceError.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "runtime/interpreter.h"

// Helper: de texto fuente al valor evaluado.
static Value eval(const std::string& src) {
    Lexer lexer(src);
    lexer.scanTokens();
    Parser parser(lexer.getTokens());
    auto ast = parser.parse();
    Interpreter interpreter;
    return interpreter.evaluate(*ast);
}

static double evalNumber(const std::string& src) {
    return std::get<double>(eval(src));
}

static bool evalBoolean(const std::string& src) {
    return std::get<bool>(eval(src));
}

static SourceError evalSourceError(const std::string& src) {
    try {
        eval(src);
    }
    catch (const SourceError& error) {
        return error;
    }
    throw std::runtime_error("Expected SourceError");
}

TEST_CASE("Evaluador: aritmética básica") {
    CHECK(evalNumber("2 + 3")  == doctest::Approx(5.0));
    CHECK(evalNumber("10 - 4") == doctest::Approx(6.0));
    CHECK(evalNumber("6 * 7")  == doctest::Approx(42.0));
    CHECK(evalNumber("8 / 2")  == doctest::Approx(4.0));
}

TEST_CASE("Evaluador: respeta la precedencia y los paréntesis") {
    CHECK(evalNumber("2 + 3 * 4")   == doctest::Approx(14.0));
    CHECK(evalNumber("(2 + 3) * 4") == doctest::Approx(20.0));
}

TEST_CASE("Evaluador: resta y división son asociativas por la izquierda") {
    CHECK(evalNumber("10 - 3 - 2") == doctest::Approx(5.0));
    CHECK(evalNumber("16 / 4 / 2") == doctest::Approx(2.0));
}

TEST_CASE("Evaluador: el menos unario funciona") {
    CHECK(evalNumber("-5")     == doctest::Approx(-5.0));
    CHECK(evalNumber("3 * -2") == doctest::Approx(-6.0));
}

TEST_CASE("Evaluador: la división por cero lanza error") {
    CHECK_THROWS_WITH(
        eval("1 / 0"),
        "Error [line 1, column 3]: Division by zero error"
    );
}

TEST_CASE("Evaluator: validates numeric operands before division-specific rules") {
    CHECK_THROWS_WITH(
        eval("true / 0"),
        "Error [line 1, column 6]: Operand must be a number"
    );
    CHECK_THROWS_WITH(
        eval("nil / 0"),
        "Error [line 1, column 5]: Operand must be a number"
    );
    CHECK_THROWS_WITH(
        eval("1 / false"),
        "Error [line 1, column 3]: Operand must be a number"
    );
    CHECK_THROWS_WITH(
        eval("true < 1"),
        "Error [line 1, column 6]: Operand must be a number"
    );
    CHECK(evalBoolean("true == true"));
    CHECK(evalBoolean("nil == nil"));
}

TEST_CASE("Evaluator: runtime errors carry the operator position") {
    const auto division = evalSourceError("1 / 0");
    CHECK(division.line == 1);
    CHECK(division.column == 3);
    CHECK(std::string(division.what()) ==
          "Error [line 1, column 3]: Division by zero error");

    const auto binaryType = evalSourceError("true + 1");
    CHECK(binaryType.line == 1);
    CHECK(binaryType.column == 6);
    CHECK(std::string(binaryType.what()) ==
          "Error [line 1, column 6]: Operand must be a number");

    const auto unaryType = evalSourceError("-nil");
    CHECK(unaryType.line == 1);
    CHECK(unaryType.column == 1);

    const auto multiline = evalSourceError("1 +\n true / 0");
    CHECK(multiline.line == 2);
    CHECK(multiline.column == 7);
}

TEST_CASE("Evaluator: defensive operator errors carry their token position") {
    Interpreter interpreter;

    Binary binary(
        std::make_unique<Literal>(1.0),
        Token(tokenType::EOF_TOKEN, "?", 4, 7),
        std::make_unique<Literal>(2.0)
    );
    try {
        interpreter.evaluate(binary);
        FAIL("Expected SourceError");
    }
    catch (const SourceError& error) {
        CHECK(error.line == 4);
        CHECK(error.column == 7);
        CHECK(std::string(error.what()) ==
              "Error [line 4, column 7]: Unknown operator");
    }

    Unary unary(
        Token(tokenType::EOF_TOKEN, "?", 5, 9),
        std::make_unique<Literal>(1.0)
    );
    try {
        interpreter.evaluate(unary);
        FAIL("Expected SourceError");
    }
    catch (const SourceError& error) {
        CHECK(error.line == 5);
        CHECK(error.column == 9);
    }
}

TEST_CASE("Evaluador: comparaciones devuelven booleanos") {
    CHECK(evalBoolean("3 < 4"));
    CHECK_FALSE(evalBoolean("4 < 3"));
    CHECK(evalBoolean("3 <= 3"));
    CHECK_FALSE(evalBoolean("4 <= 3"));
    CHECK(evalBoolean("4 > 3"));
    CHECK_FALSE(evalBoolean("3 > 4"));
    CHECK(evalBoolean("3 >= 3"));
    CHECK_FALSE(evalBoolean("3 >= 4"));
}

TEST_CASE("Evaluador: igualdad y desigualdad devuelven booleanos") {
    CHECK(evalBoolean("5 == 5"));
    CHECK_FALSE(evalBoolean("5 == 4"));
    CHECK(evalBoolean("5 != 4"));
    CHECK_FALSE(evalBoolean("5 != 5"));
}

TEST_CASE("Evaluador: respeta precedencia en expresiones relacionales") {
    CHECK(evalBoolean("1 + 1 == 2"));
    CHECK(evalBoolean("1 + 2 * 3 == 7"));
    CHECK_FALSE(evalBoolean("1 + 2 > 2 * 2"));
    CHECK(evalBoolean("(1 + 2) * 3 <= 9"));
    CHECK(evalBoolean("1 < 2 == true"));
    CHECK(evalBoolean("(1 < 2) == true"));
}

TEST_CASE("Evaluador: reconoce booleanos y nil") {
    CHECK(evalBoolean("true"));
    CHECK_FALSE(evalBoolean("false"));
    CHECK(std::holds_alternative<std::monostate>(eval("nil")));
}

TEST_CASE("Evaluador: aplica truthiness al operador lógico") {
    CHECK_FALSE(evalBoolean("!true"));
    CHECK(evalBoolean("!false"));
    CHECK(evalBoolean("!nil"));
    CHECK_FALSE(evalBoolean("!0"));
    CHECK(evalBoolean("!!true"));
}

TEST_CASE("Evaluador: compara booleanos y nil") {
    CHECK(evalBoolean("true == true"));
    CHECK(evalBoolean("false != true"));
    CHECK(evalBoolean("nil == nil"));
    CHECK_FALSE(evalBoolean("nil == false"));
}

TEST_CASE("Evaluador: rechaza tipos no numéricos en aritmética") {
    CHECK_THROWS(eval("true + 1"));
    CHECK_THROWS(eval("-nil"));
}

TEST_CASE("Evaluador: no acepta ! como operador binario") {
    CHECK_THROWS(eval("3 ! 2"));
}

TEST_CASE("Interpreter: evaluates separate trees with one instance") {
    Interpreter interpreter;

    Lexer numberLexer("1 + 2");
    numberLexer.scanTokens();
    Parser numberParser(numberLexer.getTokens());
    auto numberAst = numberParser.parse();
    CHECK(std::get<double>(interpreter.evaluate(*numberAst)) == doctest::Approx(3.0));

    Lexer booleanLexer("!nil");
    booleanLexer.scanTokens();
    Parser booleanParser(booleanLexer.getTokens());
    auto booleanAst = booleanParser.parse();
    CHECK(std::get<bool>(interpreter.evaluate(*booleanAst)));
}

// TODO(Alex, #17): tras corregir la doble evaluación, añadir un test con efectos
//   secundarios que falle si el operando derecho se evalúa dos veces.
