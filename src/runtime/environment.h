#pragma once

#include "value.h"
#include "../lexer/token.h"

#include <string>
#include <unordered_map>

/** @brief Mutable bindings owned by one interpreter session. */
class Environment {
public:
    void define(const std::string& name, Value value);
    Value get(const Token& name) const;
    void assign(const Token& name, Value value);

private:
    std::unordered_map<std::string, Value> values;
};
