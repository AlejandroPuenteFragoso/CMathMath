#pragma once

#include "expr.h"

#include <memory>
#include <utility>
#include <vector>

struct ExpressionStmt;
struct VarStmt;

/** @brief Operation over every statement node in the AST. */
struct StmtVisitor {
    virtual ~StmtVisitor() = default;
    virtual void visitExpressionStmt(ExpressionStmt& stmt) = 0;
    virtual void visitVarStmt(VarStmt& stmt) = 0;
};

/** @brief Base node for executable statements. */
struct Stmt {
    virtual ~Stmt() = default;
    virtual void accept(StmtVisitor& visitor) = 0;
};

/** @brief Statement that evaluates an expression. */
struct ExpressionStmt : Stmt {
    std::unique_ptr<Expr> expression;

    explicit ExpressionStmt(std::unique_ptr<Expr> expression)
        : expression(std::move(expression)) {}

    void accept(StmtVisitor& visitor) override {
        visitor.visitExpressionStmt(*this);
    }
};

/** @brief Declares a variable, optionally with an initializer. */
struct VarStmt : Stmt {
    Token name;
    std::unique_ptr<Expr> initializer;

    VarStmt(Token name, std::unique_ptr<Expr> initializer)
        : name(std::move(name)), initializer(std::move(initializer)) {}

    void accept(StmtVisitor& visitor) override { visitor.visitVarStmt(*this); }
};

using Program = std::vector<std::unique_ptr<Stmt>>;
