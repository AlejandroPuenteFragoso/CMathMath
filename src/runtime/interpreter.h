#pragma once

#include "../ast/expr.h"
#include "../ast/stmt.h"
#include "environment.h"

#include <optional>

/**
 * @brief Executes statements, evaluates expressions and owns session state.
 *
 * The environment persists for the lifetime of the interpreter. Expression
 * results are kept as visitor state while recursive visits use eval().
 */
class Interpreter final : public ExprVisitor, public StmtVisitor {
public:
    /**
     * @brief Evaluates an expression tree.
     * @return A number, boolean or nil value.
     * @throws SourceError at the operator position if a numeric operator
     *         receives a boolean or nil operand, division uses a zero divisor,
     *         or an operator is unsupported. Equality accepts all Value types,
     *         and logical negation uses truthiness rather than numeric conversion.
     */
    Value evaluate(Expr& expr);

    /**
     * @brief Executes every statement in a program using this environment.
     * @return The last expression statement value, or no value when the last
     *         statement is a declaration or the program is empty.
     */
    std::optional<Value> interpret(Program& program);

private:
    /**
     * @brief Evaluates arithmetic, order comparison or equality.
     * @throws SourceError at the operator position if an arithmetic or order
     *         comparison operand is not a number, the divisor is zero, or the
     *         operator is unsupported. Equality accepts numbers, booleans and nil.
     */
    void visitBinary(Binary& expr) override;
    void visitGrouping(Grouping& expr) override;
    void visitLiteral(Literal& expr) override;
    /**
     * @brief Evaluates numeric unary operations or logical negation.
     * @throws SourceError at the operator position if unary plus or minus
     *         receives a boolean or nil operand, or the operator is unsupported.
     *         Logical negation accepts every Value type.
     */
    void visitUnary(Unary& expr) override;
    void visitVariable(Variable& expr) override;
    void visitAssign(Assign& expr) override;
    void visitExpressionStmt(ExpressionStmt& stmt) override;
    void visitVarStmt(VarStmt& stmt) override;

    Value eval(Expr& expr);
    void execute(Stmt& stmt);

    Environment environment;
    Value result;
    std::optional<Value> statementResult;
};
