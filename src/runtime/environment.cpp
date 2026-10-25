#include "environment.h"
#include "../error/sourceError.h"

#include <utility>

void Environment::define(const std::string& name, Value value) {
    values[name] = std::move(value);
}

Value Environment::get(const Token& name) const {
    const auto found = values.find(name.lexeme);
    if (found == values.end()) {
        throw SourceError(
            name.line,
            name.column,
            "Undefined variable '" + name.lexeme + "'"
        );
    }
    return found->second;
}

void Environment::assign(const Token& name, Value value) {
    const auto found = values.find(name.lexeme);
    if (found == values.end()) {
        throw SourceError(
            name.line,
            name.column,
            "Undefined variable '" + name.lexeme + "'"
        );
    }
    found->second = std::move(value);
}
