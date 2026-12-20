// Part of HugeInt — https://github.com/Nareeek/HugeInt
//
// hugeint-cli: evaluate "<a> <op> <b>" with arbitrary-size integers.
//
//   hugeint-cli 123456789012345678901234567890 '*' 987654321
//   echo "2 * 3" | hugeint-cli          (one expression per line)
//
// Exit codes: 0 success, 1 invalid input, 2 usage error.
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

#include "hugeint/hugeint.hpp"

namespace {

constexpr int exit_ok = 0;
constexpr int exit_invalid_input = 1;
constexpr int exit_usage = 2;

void print_usage(std::ostream& os) {
    os << "hugeint-cli " << HUGEINT_VERSION_STRING << "\n"
       << "Usage: hugeint-cli <a> <op> <b>     op is one of: + - *\n"
       << "       hugeint-cli                  read \"<a> <op> <b>\" lines from stdin\n";
}

std::optional<hugeint::BigInt> parse_operand(std::string_view text, std::ostream& err) {
    hugeint::ParseResult parsed = hugeint::BigInt::parse(text);
    if (!parsed) {
        err << "error: '" << text << "': " << hugeint::to_string(parsed.error) << "\n";
        return std::nullopt;
    }
    return std::move(parsed.value);
}

/// Evaluates one binary expression; prints the result or an error.
int evaluate(std::string_view lhs_text, std::string_view op, std::string_view rhs_text) {
    const auto lhs = parse_operand(lhs_text, std::cerr);
    const auto rhs = parse_operand(rhs_text, std::cerr);
    if (!lhs || !rhs) {
        return exit_invalid_input;
    }
    if (op == "+") {
        std::cout << (*lhs + *rhs) << "\n";
    } else if (op == "-") {
        std::cout << (*lhs - *rhs) << "\n";
    } else if (op == "*" || op == "x") {
        std::cout << (*lhs * *rhs) << "\n";
    } else {
        std::cerr << "error: unknown operator '" << op << "' (expected + - *)\n";
        return exit_invalid_input;
    }
    return exit_ok;
}

int run_stdin() {
    int status = exit_ok;
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream tokens{line};
        std::string lhs;
        std::string op;
        std::string rhs;
        std::string extra;
        if (!(tokens >> lhs)) {
            continue;  // blank line
        }
        if (!(tokens >> op >> rhs) || (tokens >> extra)) {
            std::cerr << "error: expected \"<a> <op> <b>\", got: " << line << "\n";
            status = exit_invalid_input;
            continue;
        }
        if (evaluate(lhs, op, rhs) != exit_ok) {
            status = exit_invalid_input;
        }
    }
    return status;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc == 1) {
        return run_stdin();
    }
    if (argc == 2 && (std::string_view{argv[1]} == "--help" || std::string_view{argv[1]} == "-h")) {
        print_usage(std::cout);
        return exit_ok;
    }
    if (argc != 4) {
        print_usage(std::cerr);
        return exit_usage;
    }
    return evaluate(argv[1], argv[2], argv[3]);
}
