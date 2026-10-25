#pragma once

#include "sourceError.h"

#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

/** @brief Collection of syntax errors found during one parser pass. */
class ParseErrors : public std::runtime_error {
public:
    ParseErrors(std::vector<SourceError> errors, std::size_t suppressed)
        : std::runtime_error(format(errors, suppressed)),
          reported(std::move(errors)),
          suppressedCount(suppressed) {}

    const std::vector<SourceError>& errors() const { return reported; }
    std::size_t suppressed() const { return suppressedCount; }

private:
    static std::string format(
        const std::vector<SourceError>& errors,
        std::size_t suppressed
    ) {
        std::ostringstream output;
        output << errors.size() + suppressed << " parse error";
        if (errors.size() + suppressed != 1) {
            output << 's';
        }
        output << ":\n";

        for (const auto& error : errors) {
            output << error.what() << '\n';
        }
        if (suppressed > 0) {
            output << suppressed << " additional error";
            if (suppressed != 1) {
                output << 's';
            }
            output << " suppressed";
        }
        else {
            std::string text = output.str();
            if (!text.empty() && text.back() == '\n') {
                text.pop_back();
            }
            return text;
        }

        return output.str();
    }

    std::vector<SourceError> reported;
    std::size_t suppressedCount;
};
