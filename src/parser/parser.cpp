#include "parser.h"
#include "../error/parseErrors.h"
#include "../error/sourceError.h"

namespace {

std::string describeToken(const Token& token)
{
    if (token.type == tokenType::EOF_TOKEN) {
        return "<end of input>";
    }
    return "'" + token.lexeme + "'";
}

bool isEqualityOperator(tokenType type)
{
    return type == tokenType::EQUAL_EQUAL || type == tokenType::BANG_EQUAL;
}

bool isComparisonOperator(tokenType type)
{
    return type == tokenType::LESS ||
           type == tokenType::LESS_EQUAL ||
           type == tokenType::GREATER ||
           type == tokenType::GREATER_EQUAL;
}

} // namespace

Parser::Parser(const std::vector<Token>& tokens)
    : tokens(tokens), current(0) {
}

std::unique_ptr<Expr> Parser::parse() {
    auto expr = expression();
    if (!isAtEnd() || peek().type != tokenType::EOF_TOKEN) {
        Token token = peek();
        throw SourceError(
            token.line,
            token.column,
            "Unexpected token " + describeToken(token) + " after expression"
        );
    }
    return expr;
}

Program Parser::parseProgram() {
    Program program;
    std::vector<SourceError> errors;
    std::size_t suppressed = 0;

    while (!isAtEnd()) {
        try {
            program.push_back(declaration());
        }
        catch (const SourceError& error) {
            if (errors.size() < MAX_REPORTED_ERRORS) {
                errors.push_back(error);
            }
            else {
                ++suppressed;
            }
            synchronize();
        }
    }

    if (!errors.empty()) {
        throw ParseErrors(std::move(errors), suppressed);
    }
    return program;
}

Token Parser::peek() {
    if (isAtEnd()) {
        return tokens.back();  // Return EOF_TOKEN
    }
    return tokens[current];
}

Token Parser::advance() {
    if (!isAtEnd()) current++;
    return tokens[current - 1];
}

bool Parser::isAtEnd() {
    return current >= tokens.size() || tokens[current].type == tokenType::EOF_TOKEN;
}

bool Parser::check(tokenType type) {
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(tokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

Token Parser::consume(tokenType type, const std::string& message) {
    if (check(type)) {
        return advance();
    }
    const Token token = peek();
    throw SourceError(token.line, token.column, message);
}

void Parser::synchronize() {
    if (isAtEnd()) {
        return;
    }

    while (!isAtEnd()) {
        if (check(tokenType::VAR)) {
            return;
        }
        if (advance().type == tokenType::SEMICOLON) {
            return;
        }
    }
}

// Grammar:
// expression -> assignment
std::unique_ptr<Expr> Parser::expression() {
    return assignment();
}

// assignment -> IDENTIFIER "=" assignment | equality
std::unique_ptr<Expr> Parser::assignment() {
    auto expr = equality();

    if (match(tokenType::EQUAL)) {
        const Token equals = tokens[current - 1];
        auto value = assignment();

        if (auto* variable = dynamic_cast<Variable*>(expr.get())) {
            return std::make_unique<Assign>(
                variable->name,
                std::move(value)
            );
        }

        throw SourceError(
            equals.line,
            equals.column,
            "Invalid assignment target"
        );
    }

    return expr;
}

// factor → unary (("*" | "/") unary)*
std::unique_ptr<Expr> Parser::factor() {
    auto expr = unary();

    while (match(tokenType::STAR) || match(tokenType::SLASH)) {
        Token op = tokens[current - 1];
        auto right = unary();
        expr = std::make_unique<Binary>(std::move(expr), op, std::move(right));
    }

    return expr;
}

// unary → ("!" | "+" | "-") unary | primary
std::unique_ptr<Expr> Parser::unary() {
    if (match(tokenType::BANG) || match(tokenType::PLUS) || match(tokenType::MINUS)) {
        Token op = tokens[current - 1];
        auto expr = unary();
        return std::make_unique<Unary>(op, std::move(expr));
    }

    return primary();
}

// primary → NUMBER | "true" | "false" | "nil" | '(' expression ')'
std::unique_ptr<Expr> Parser::primary() {
    if (match(tokenType::FALSE)) {
        return std::make_unique<Literal>(false);
    }

    if (match(tokenType::TRUE)) {
        return std::make_unique<Literal>(true);
    }

    if (match(tokenType::NIL)) {
        return std::make_unique<Literal>(std::monostate{});
    }

    if (match(tokenType::NUMBER)) {
        double value = std::stod(tokens[current - 1].lexeme);
        return std::make_unique<Literal>(value);
    }

    if (match(tokenType::IDENTIFIER)) {
        return std::make_unique<Variable>(tokens[current - 1]);
    }

    if (match(tokenType::LPAREN)) {
        auto expr = expression();
        if (!match(tokenType::RPAREN)) {
            const Token token = peek();
            throw SourceError(token.line, token.column, "Expected ')' after expression");
        }
        return std::make_unique<Grouping>(std::move(expr));
    }

    Token token = peek();
    throw SourceError(
        token.line,
        token.column,
        "Expected expression, found " + describeToken(token)
    );
}

// equality -> comparison (("==" | "!=") comparison)?
std::unique_ptr<Expr> Parser::equality() {
    auto expr = comparison();

    if (isEqualityOperator(peek().type)) {
        Token op = advance();
        auto right = comparison();
        expr = std::make_unique<Binary>(
            std::move(expr),
            op,
            std::move(right)
        );
    }

    if (isEqualityOperator(peek().type)) {
        const Token token = peek();
        throw SourceError(token.line, token.column, "Chained comparisons are not supported");
    }

    return expr;
}

// comparison -> term ((">" | ">=" | "<" | "<=") term)?
std::unique_ptr<Expr> Parser::comparison() {
    auto expr = term();

    if (isComparisonOperator(peek().type)) {
        Token op = advance();
        auto right = term();

        expr = std::make_unique<Binary>(
            std::move(expr),
            op,
            std::move(right)
        );
    }

    if (isComparisonOperator(peek().type)) {
        const Token token = peek();
        throw SourceError(token.line, token.column, "Chained comparisons are not supported");
    }

    return expr;
}

// term -> factor (("+" | "-") factor)*
std::unique_ptr<Expr> Parser::term() {
    auto expr = factor();

    while (match(tokenType::PLUS) || match(tokenType::MINUS)) {
        Token op = tokens[current - 1];
        auto right = factor();

        expr = std::make_unique<Binary>(
            std::move(expr),
            op,
            std::move(right)
        );
    }

    return expr;
}

std::unique_ptr<Stmt> Parser::declaration() {
    if (match(tokenType::VAR)) {
        return varDeclaration();
    }
    return statement();
}

std::unique_ptr<Stmt> Parser::varDeclaration() {
    const Token name = consume(
        tokenType::IDENTIFIER,
        "Expected variable name after 'var'"
    );

    std::unique_ptr<Expr> initializer;
    if (match(tokenType::EQUAL)) {
        initializer = expression();
    }

    consume(tokenType::SEMICOLON, "Expected ';' after variable declaration");
    return std::make_unique<VarStmt>(name, std::move(initializer));
}

std::unique_ptr<Stmt> Parser::statement() {
    auto expr = expression();

    if (match(tokenType::SEMICOLON)) {
        return std::make_unique<ExpressionStmt>(std::move(expr));
    }
    if (!isAtEnd()) {
        const Token token = peek();
        throw SourceError(
            token.line,
            token.column,
            "Expected ';' after expression"
        );
    }

    return std::make_unique<ExpressionStmt>(std::move(expr));
}
