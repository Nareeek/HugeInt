// Part of HugeInt — https://github.com/Nareeek/HugeInt
// Loads "<op> <a> <b> <expected>" vector files from tests/data.
#pragma once

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace hugeint::test {

struct BinaryCase {
    std::string op;
    std::string lhs;
    std::string rhs;
    std::string expected;
    int line = 0;
};

inline std::vector<BinaryCase> load_binary_cases(const std::string& file_name) {
    const std::string path = std::string{HUGEINT_TEST_DATA_DIR} + "/" + file_name;
    std::ifstream in{path};
    if (!in) {
        throw std::runtime_error("cannot open test data file: " + path);
    }
    std::vector<BinaryCase> cases;
    std::string line;
    int line_number = 0;
    while (std::getline(in, line)) {
        ++line_number;
        if (line.empty() || line.front() == '#') {
            continue;
        }
        std::istringstream fields{line};
        BinaryCase c;
        c.line = line_number;
        if (!(fields >> c.op >> c.lhs >> c.rhs >> c.expected)) {
            throw std::runtime_error(path + ":" + std::to_string(line_number) + ": malformed line");
        }
        cases.push_back(std::move(c));
    }
    return cases;
}

}  // namespace hugeint::test
