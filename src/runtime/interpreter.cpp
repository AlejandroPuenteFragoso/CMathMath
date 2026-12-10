#include "interpreter.h"
#include "../error/sourceError.h"

#include <utility>

namespace {

bool isNumericOperator(tokenType type) {
    switch (type) {
    case tokenType::PLUS:
    case tokenType::MINUS:
    case tokenType::STAR:
    case tokenType::SLASH:
    case tokenType::LESS:
    case tokenType::LESS_EQUAL:
    case tokenType::GREATER:
    case tokenType::GREATER_EQUAL:
        return true;
    default:
        return false;
    }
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
    if (!isNumericOperator(expr.op.type)) {
        throw SourceError(expr.op.line, expr.op.column, "Unknown operator");
    }

    const auto [leftNumber, rightNumber] = checkNumberOperands(
        leftValue,
        rightValue,
        expr.op
    );

    switch (expr.op.type) {
    case tokenType::PLUS:
        result = leftNumber + rightNumber;
        break;
    case tokenType::MINUS:
        result = leftNumber - rightNumber;
        break;
    case tokenType::STAR:
        result = leftNumber * rightNumber;
        break;
    case tokenType::SLASH: {
        if (rightNumber == 0.0) {
            throw SourceError(
                expr.op.line,
                expr.op.column,
                "Division by zero error"
            );
        }
        result = leftNumber / rightNumber;
        break;
    }
    case tokenType::LESS:
        result = leftNumber < rightNumber;
        break;
    case tokenType::LESS_EQUAL:
        result = leftNumber <= rightNumber;
        break;
    case tokenType::GREATER:
        result = leftNumber > rightNumber;
        break;
    case tokenType::GREATER_EQUAL:
        result = leftNumber >= rightNumber;
        break;
    default:
        throw SourceError(expr.op.line, expr.op.column, "Unknown operator");
    }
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
