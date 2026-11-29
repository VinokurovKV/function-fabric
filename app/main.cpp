#include "factory.hpp"
#include "plotter.hpp"

#include <cmath>
#include <exception>
#include <iostream>

int main() {
    try {
        FunctionFactory factory;

        // меняем эти строки, чтобы задать другую функцию
        const auto function = *factory.Create("power", 2)
                            - *factory.Create("const", 4);

        std::cout << "f(x) = " << function.ToString() << '\n';

        // считываем точку для значения и производной
        double x;
        std::cout << "введите x: ";
        if (!(std::cin >> x) || !std::isfinite(x)) {
            std::cerr << "ошибка: x должен быть конечным числом\n";
            return 1;
        }

        // считываем отрезок для графика
        double a, b;
        std::cout << "введите a и b: ";
        if (!(std::cin >> a >> b) || !std::isfinite(a) || !std::isfinite(b) || a >= b) {
            std::cerr << "ошибка: нужны конечные числа a < b\n";
            return 1;
        }

        std::cout << "f(" << x << ") = " << function(x) << '\n'
                  << "f'(" << x << ") = " << function.GetDeriv(x) << '\n';

        // сохраняем график выбранной функции на введённом отрезке
        PlotOptions options;
        options.title = function.ToString();
        Plotter{}.PlotSvg(function, a, b, 401, "function.svg", 1e6, options);
        std::cout << "график сохранён в function.svg\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ошибка: " << error.what() << '\n';
        return 1;
    }
}
