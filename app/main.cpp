#include "factory.hpp"
#include "root_finder.hpp"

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

    // собираем выражение из функций одной фабрики
    const auto* f = factory.Create("power", 2);
    const auto* g = factory.Create("polynomial", {7, 0, 3, 15});
    const auto expression = (*f + *g) / *factory.Create("const", 2);
    std::cout << expression.ToString()
              << ": value = " << expression(x)
              << ", derivative = " << expression.GetDeriv(x) << '\n';

    // ищем корень x^2 - 4 из точки 3
    const auto equation = *f - *factory.Create("const", 4);
    const RootFinder finder(0.01, 300);
    const double root = finder.FindRoot(equation, 3);
    std::cout << "root of " << equation.ToString() << " = 0: " << root
              << ", residual = " << equation(root) << '\n';
}
