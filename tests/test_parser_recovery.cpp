#include <doctest/doctest.h>

#include <sstream>
#include <stdexcept>
#include <string>

#include "error/parseErrors.h"
#include "lexer/lexer.h"
#include "parser/parser.h"

static ParseErrors parseErrors(const std::string& source) {
    Lexer lexer(source);
    lexer.scanTokens();
    Parser parser(lexer.getTokens());

    try {
        parser.parseProgram();
    }
    catch (const ParseErrors& errors) {
        return errors;
    }
    throw std::runtime_error("Expected ParseErrors");
}

TEST_CASE("Parser recovery: reports errors from multiple declarations") {
    const auto errors = parseErrors(
        "var first = ;\n"
        "var second = ;\n"
        "42"
    );

    REQUIRE(errors.errors().size() == 2);
    CHECK(errors.errors()[0].line == 1);
    CHECK(errors.errors()[0].column == 13);
    CHECK(errors.errors()[1].line == 2);
    CHECK(errors.errors()[1].column == 14);
    CHECK(errors.suppressed() == 0);
}

TEST_CASE("Parser recovery: resumes at var after a missing semicolon") {
    const auto errors = parseErrors(
        "var first = 1\n"
        "var second = ;"
    );

    REQUIRE(errors.errors().size() == 2);
    CHECK(errors.errors()[0].line == 2);
    CHECK(errors.errors()[0].column == 1);
    CHECK(errors.errors()[1].line == 2);
    CHECK(errors.errors()[1].column == 14);
}

TEST_CASE("Parser recovery: advances past an error after a valid statement") {
    const auto errors = parseErrors("1; ; var x = ;");

    REQUIRE(errors.errors().size() == 2);
    CHECK(errors.errors()[0].column == 4);
    CHECK(errors.errors()[1].column == 14);
}

TEST_CASE("Parser recovery: caps reported diagnostics") {
    std::ostringstream source;
    for (int index = 0; index < 12; ++index) {
        source << "var item" << index << " = ;\n";
    }

    const auto errors = parseErrors(source.str());
    CHECK(errors.errors().size() == 10);
    CHECK(errors.suppressed() == 2);
    CHECK(std::string(errors.what()).find("12 parse errors:") == 0);
    CHECK(std::string(errors.what()).find("2 additional errors suppressed") !=
          std::string::npos);
}

TEST_CASE("Parser recovery: valid programs still produce every statement") {
    Lexer lexer("var x = 1; x = 2; x");
    lexer.scanTokens();
    Parser parser(lexer.getTokens());

    const auto program = parser.parseProgram();
    CHECK(program.size() == 3);
}
