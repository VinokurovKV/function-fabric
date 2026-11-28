#include "root_finder.hpp"

#include <cmath>
#include <stdexcept>

RootFinder::RootFinder(double step, int iterations)
    : step_(step), iterations_(iterations) {
    // отклоняем некорректные настройки до начала вычислений
    if (!std::isfinite(step) || step <= 0) {
        throw std::invalid_argument("Step must be finite and positive");
    }
    if (iterations < 0) {
        throw std::invalid_argument("Iteration count must be nonnegative");
    }
}

double RootFinder::FindRoot(const TFunction& function, double initial) const {
    if (!std::isfinite(initial)) {
        throw std::invalid_argument("Initial point must be finite");
    }
    double x = initial;
    // минимизируем f(x)^2 / 2 за заданное число шагов
    for (int i = 0; i < iterations_; ++i) {
        x -= step_ * function(x) * function.GetDeriv(x);
    }
    return x;
}
