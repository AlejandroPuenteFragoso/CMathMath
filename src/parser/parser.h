#pragma once
#include "../lexer/token.h"
#include "../ast/expr.h"
#include "../ast/stmt.h"
#include <vector>
#include <memory>
#include <cstddef>

/**
 * @brief Recursive-descent parser that turns a token list into an AST.
 *
 * Each private method implements one rule of the grammar (docs/grammar.md),
 * from lowest to highest precedence:
 *
 *   program    -> declaration* EOF
 *   declaration -> "var" IDENTIFIER ("=" expression)? ";" | statement
 *   statement  -> expression (";" | EOF)
 *   expression -> assignment
 *   assignment -> IDENTIFIER "=" assignment | equality
 *   equality   -> comparison (("==" | "!=") comparison)?
 *   comparison -> term ((">" | ">=" | "<" | "<=") term)?
 *   term       -> factor (("+" | "-") factor)*
 *   factor     -> unary (("*" | "/") unary)*
 *   unary      -> ("!" | "+" | "-") unary | primary
 *   primary    -> NUMBER | IDENTIFIER | "true" | "false" | "nil"
 *               | "(" expression ")"
 *
 * The input must come from Lexer::getTokens(), so it always ends with an
 * EOF_TOKEN sentinel.
 */
class Parser {
public:
    /**
     * @brief Prepares a parser over a token stream; nothing is parsed yet.
     * @param tokens Token list ending in EOF_TOKEN. The parser keeps a copy.
     */
    explicit Parser(const std::vector<Token>& tokens);

    /**
     * @brief Parses the whole token stream as a single expression.
     * @return Root of the resulting AST; evaluate it with Interpreter.
     * @throws SourceError if the stream is not one well-formed
     *         expression: unexpected token, missing ')', chained comparisons
     *         or trailing tokens after the expression (e.g. "1 2").
     */
    std::unique_ptr<Expr> parse();

    /**
     * @brief Parses declarations and expression statements through EOF.
     * @return An executable program. A variable declaration requires `;`;
     *         the final expression statement may omit it for REPL use.
     * @throws ParseErrors after collecting malformed declarations or statements.
     */
    Program parseProgram();

private:
    std::vector<Token> tokens; ///< Input stream, always terminated by EOF_TOKEN.
    size_t current = 0;        ///< Index of the next token to consume.

    /// @brief expression -> assignment. Entry rule, lowest precedence.
    std::unique_ptr<Expr> expression();
    /// @brief assignment -> IDENTIFIER "=" assignment | equality.
    std::unique_ptr<Expr> assignment();
    /// @brief term -> factor (("+" | "-") factor)*. Left-associative.
    std::unique_ptr<Expr> term();
    /// @brief factor -> unary (("*" | "/") unary)*. Left-associative.
    std::unique_ptr<Expr> factor();
    /// @brief unary -> ("!" | "+" | "-") unary | primary. Right-associative by recursion.
    std::unique_ptr<Expr> unary();
    /**
     * @brief primary -> NUMBER | IDENTIFIER | "true" | "false" | "nil"
     *                  | "(" expression ")".
     * @throws SourceError on any other token, or if the ')' is missing.
     */
    std::unique_ptr<Expr> primary();
    /// @brief equality -> comparison (("==" | "!=") comparison)?.
    std::unique_ptr<Expr> equality();
    /// @brief comparison -> term ((">" | ">=" | "<" | "<=") term)?.
    std::unique_ptr<Expr> comparison();
    /// @brief declaration -> "var" IDENTIFIER ("=" expression)? ";" | statement.
    std::unique_ptr<Stmt> declaration();
    std::unique_ptr<Stmt> varDeclaration();
    /// @brief statement -> expression (";" | EOF).
    std::unique_ptr<Stmt> statement();

    /// @brief Consumes the current token. @return The token just consumed.
    Token advance();
    /// @return The current token without consuming it; EOF_TOKEN at the end.
    Token peek();
    /// @return true when the current token is EOF_TOKEN (or the stream ran out).
    bool isAtEnd();
    /// @return true if the current token is of the given type. Consumes nothing.
    bool check(tokenType type);
    /**
     * @brief Consumes the current token only if it matches the given type.
     * @return true if it matched and was consumed; false leaves the cursor untouched.
     */
    bool match(tokenType type);
    /// @brief Consumes type or throws a positioned parse error.
    Token consume(tokenType type, const std::string& message);
    /// @brief Discards tokens through `;` or stops before the next `var`.
    void synchronize();

    static constexpr std::size_t MAX_REPORTED_ERRORS = 10;
};
