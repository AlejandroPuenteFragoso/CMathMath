#include <iostream>
#include <string>
#include <iomanip>
#include "../lexer/lexer.h"
#include "../lexer/tokenType.h"
#include "../parser/parser.h"
#include "../runtime/interpreter.h"
#include "../ast/astPrinter.h"
#include "../error/sourceError.h"
#include "../error/parseErrors.h"

int main() {
    std::string input;
    Interpreter interpreter;

    while (true) {
        std::cout << "\nInput: ";
        if (!std::getline(std::cin, input)) {
            std::cout << "Bye!\n";
            break;
        }

        if (input == "exit") {
            std::cout << "Bye!\n";
            break;
        }

        if (input.empty()) {
            continue;
        }

        try {
            Lexer lexer(input);
            lexer.scanTokens();

            std::cout << "\nTokens found:\n";
            std::cout << "------------------\n";

            for (const auto& token : lexer.getTokens()) {
                std::cout << std::left << std::setw(15)
                    << tokenTypeToString(token.type)
                    << " -> '" << token.lexeme << "'"
                    << " [line " << token.line
                    << ", column " << token.column << "]\n";
            }

            std::cout << "------------------\n";

            Parser parser(lexer.getTokens());
            auto program = parser.parseProgram();
            auto result = interpreter.interpret(program);

            std::cout << "AST created successfully\n";
            AstPrinter printer(std::cout);
            printer.print(program);
            if (result) {
                std::cout << "Result: " << valueToString(*result) << "\n";
            }
        }
        catch (const ParseErrors& e) {
            std::cout << e.what() << "\n";
        }
        catch (const SourceError& e) {
            std::cout << e.what() << "\n";
        }
        catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";
        }
    }

    return 0;
}
