#pragma once

#include <stdexcept>
#include <string>

/**
 * @brief Error tied to a position in the source text.
 *
 * The position remains available as data while what() keeps the existing
 * user-facing representation used by the REPL.
 */
class SourceError : public std::runtime_error {
public:
    SourceError(int line, int column, const std::string& message)
        : std::runtime_error(
              "Error [line " + std::to_string(line) +
              ", column " + std::to_string(column) + "]: " + message),
          line(line),
          column(column) {}

    int line;   ///< One-based source line where the error was detected.
    int column; ///< One-based source column where the error was detected.
};
