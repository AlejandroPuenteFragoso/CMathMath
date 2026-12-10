#include "interpreter.h"
#include "../error/sourceError.h"

#include <utility>

namespace {

using NumericOperation = Value (*)(double, double);

struct NumericOperator {
    tokenType type;
    NumericOperation operation;
};

const NumericOperator numericOperators[] = {
    {tokenType::PLUS, [](double a, double b) -> Value { return a + b; }},
    {tokenType::MINUS, [](double a, double b) -> Value { return a - b; }},
    {tokenType::STAR, [](double a, double b) -> Value { return a * b; }},
    {tokenType::SLASH, [](double a, double b) -> Value { return a / b; }},
    {tokenType::LESS, [](double a, double b) -> Value { return a < b; }},
    {tokenType::LESS_EQUAL, [](double a, double b) -> Value { return a <= b; }},
    {tokenType::GREATER, [](double a, double b) -> Value { return a > b; }},
    {tokenType::GREATER_EQUAL, [](double a, double b) -> Value { return a >= b; }}
};

const NumericOperator* findNumericOperator(tokenType type) {
    for (const auto& op : numericOperators) {
        if (op.type == type) {
            return &op;
        }
    }
    return nullptr;
}

double checkNumberOperand(const Value& value, const Token& op) {
    if (const auto number = std::get_if<double>(&value)) {
        return *number;
    }
    throw SourceError(op.line, op.column, "Operand must be a number");
}

std::pair<double, double> checkNumberOperands(
    const Value& left,
    const Value& right,
    const Token& op
) {
    const double leftNumber = checkNumberOperand(left, op);
    const double rightNumber = checkNumberOperand(right, op);
    return {leftNumber, rightNumber};
}

} // namespace

Value Interpreter::evaluate(Expr& expr) {
    return eval(expr);
}

std::optional<Value> Interpreter::interpret(Program& program) {
    statementResult.reset();
    for (auto& statement : program) {
        statementResult.reset();
        execute(*statement);
    }
    return statementResult;
}

Value Interpreter::eval(Expr& expr) {
    expr.accept(*this);
    return result;
}

void Interpreter::execute(Stmt& stmt) {
    stmt.accept(*this);
}

void Interpreter::visitBinary(Binary& expr) {
    Value leftValue = eval(*expr.left);
    Value rightValue = eval(*expr.right);

    if (expr.op.type == tokenType::EQUAL_EQUAL) {
        result = valuesEqual(leftValue, rightValue);
        return;
    }
    if (expr.op.type == tokenType::BANG_EQUAL) {
        result = !valuesEqual(leftValue, rightValue);
        return;
    }
    const NumericOperator* op = findNumericOperator(expr.op.type);
    if (op == nullptr) {
        throw SourceError(expr.op.line, expr.op.column, "Unknown operator");
    }

    const auto [leftNumber, rightNumber] = checkNumberOperands(
        leftValue,
        rightValue,
        expr.op
    );

    if (expr.op.type == tokenType::SLASH && rightNumber == 0.0) {
        throw SourceError(expr.op.line, expr.op.column, "Division by zero error");
    }
    result = op->operation(leftNumber, rightNumber);
}

void Interpreter::visitGrouping(Grouping& expr) {
    result = eval(*expr.expression);
}

void Interpreter::visitLiteral(Literal& expr) {
    result = expr.value;
}

void Interpreter::visitUnary(Unary& expr) {
    Value value = eval(*expr.right);

    switch (expr.op.type) {
    case tokenType::PLUS:
        result = checkNumberOperand(value, expr.op);
        break;
    case tokenType::MINUS:
        result = -checkNumberOperand(value, expr.op);
        break;
    case tokenType::BANG:
        result = !isTruthy(value);
        break;
    default:
        throw SourceError(expr.op.line, expr.op.column, "Unknown operator");
    }
}

void Interpreter::visitVariable(Variable& expr) {
    result = environment.get(expr.name);
}

void Interpreter::visitAssign(Assign& expr) {
    Value value = eval(*expr.value);
    environment.assign(expr.name, value);
    result = std::move(value);
}

void Interpreter::visitExpressionStmt(ExpressionStmt& stmt) {
    statementResult = eval(*stmt.expression);
}

void Interpreter::visitVarStmt(VarStmt& stmt) {
    Value value = std::monostate{};
    if (stmt.initializer) {
        value = eval(*stmt.initializer);
    }
    environment.define(stmt.name.lexeme, std::move(value));
    statementResult.reset();
}
