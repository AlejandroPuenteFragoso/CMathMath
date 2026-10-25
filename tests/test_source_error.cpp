#include <doctest/doctest.h>

#include <string>

#include "error/sourceError.h"
#include "lexer/lexer.h"
#include "parser/parser.h"

TEST_CASE("SourceError: keeps position as structured data") {
    SourceError error(2, 3, "Unexpected character: @");

    CHECK(error.line == 2);
    CHECK(error.column == 3);
    CHECK(std::string(error.what()) ==
          "Error [line 2, column 3]: Unexpected character: @");
}

TEST_CASE("Lexer: throws SourceError with the invalid character position") {
    Lexer lexer("1 +\n  @");

    try {
        lexer.scanTokens();
        FAIL("Expected SourceError");
    }
    catch (const SourceError& error) {
        CHECK(error.line == 2);
        CHECK(error.column == 3);
    }
}

TEST_CASE("Parser: throws SourceError with the unexpected token position") {
    Lexer lexer("1 + * 2");
    lexer.scanTokens();
    Parser parser(lexer.getTokens());

    try {
        parser.parse();
        FAIL("Expected SourceError");
    }
    catch (const SourceError& error) {
        CHECK(error.line == 1);
        CHECK(error.column == 5);
    }
}
