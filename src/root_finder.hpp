#pragma once

#include "function.hpp"

class RootFinder {
public:
    // задаём постоянный шаг и число итераций
    RootFinder(double step, int iterations);

    // ищем корень от начальной точки без проверки сходимости
    double FindRoot(const TFunction& function, double initial) const;

private:
    double step_;
    int iterations_;
};
