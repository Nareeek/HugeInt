// Smoke test: a separate project that uses an installed HugeInt via find_package.
#include <hugeint/hugeint.hpp>
#include <iostream>
int main() {
    using namespace hugeint::literals;
    auto a = 12345678901234567890_big;
    hugeint::BigInt b{"98765432109876543210"};
    std::cout << std::format("{} * {} = {}\n", a, b, a * b);
}
