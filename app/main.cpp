#include "factory.hpp"

#include <iostream>
#include <vector>

int main() {
    FunctionFactory factory;
    const std::vector<const TFunction*> functions = {
        factory.Create("ident"),
        factory.Create("const", 5),
        factory.Create("power", 2),
        factory.Create("exp"),
        factory.Create("polynomial", {7, 0, 3, 15}),
    };

    const double x = 3;
    std::cout << "x = " << x << '\n';
    for (const auto* function : functions) {
        std::cout << function->ToString()
                  << ": value = " << (*function)(x)
                  << ", derivative = " << function->GetDeriv(x) << '\n';
    }
}
