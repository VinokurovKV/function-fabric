#include "factory.hpp"
#include "root_finder.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
// проверяем один шаг для x^2 - 4: из точки 3 получаем 2.7
TEST(RootFinderTest, TakesGradientStepUsingValueAndDerivative) {
    FunctionFactory factory;
    const auto function = *factory.Create("power", 2) - *factory.Create("const", 4);
    const RootFinder finder(0.01, 1);
    EXPECT_NEAR(finder.FindRoot(function, 3), 2.7, 1e-9);
}

// возвращаем начальную точку без вычисления функции при нуле итераций
TEST(RootFinderTest, ZeroIterationsPreserveInitialPoint) {
    FunctionFactory factory;
    const auto* function = factory.Create("power", 0.5);
    const RootFinder finder(0.1, 0);
    EXPECT_DOUBLE_EQ(finder.FindRoot(*function, -1), -1);
}

// проверяем число шагов по известному результату для линейной функции
TEST(RootFinderTest, UsesRequestedIterationCount) {
    FunctionFactory factory;
    const auto* function = factory.Create("polynomial", {-4, 2});
    for (int iterations : {1, 2, 5, 20}) {
        SCOPED_TRACE(iterations);
        const RootFinder finder(0.1, iterations);
        EXPECT_NEAR(finder.FindRoot(*function, 10), 2 + 8 * std::pow(0.6, iterations), 1e-8);
    }
}

// ищем оба корня x^2 - 4 из разных начальных точек
TEST(RootFinderTest, FindsQuadraticRoots) {
    FunctionFactory factory;
    const auto function = *factory.Create("power", 2) - *factory.Create("const", 4);
    const RootFinder finder(0.01, 300);
    const double positive = finder.FindRoot(function, 3);
    const double negative = finder.FindRoot(function, -3);
    EXPECT_NEAR(positive, 2, 1e-8);
    EXPECT_NEAR(negative, -2, 1e-8);
    EXPECT_NEAR(function(positive), 0, 1e-8);
    EXPECT_NEAR(function(negative), 0, 1e-8);
}

// используем одни настройки для разных функций и повторных вызовов
TEST(RootFinderTest, ReusesSettingsWithoutRetainingPreviousPoint) {
    FunctionFactory factory;
    const auto* first = factory.Create("polynomial", {-3, 1});
    const auto* second = factory.Create("polynomial", {2, 1});
    const RootFinder finder(0.1, 300);
    EXPECT_NEAR(finder.FindRoot(*first, 10), 3, 1e-8);
    EXPECT_NEAR(finder.FindRoot(*second, 10), -2, 1e-8);
    EXPECT_DOUBLE_EQ(finder.FindRoot(*first, 10), finder.FindRoot(*first, 10));
}

// сохраняем точный корень при последующих шагах
TEST(RootFinderTest, PreservesInitialRoot) {
    FunctionFactory factory;
    const RootFinder finder(0.1, 10);
    EXPECT_DOUBLE_EQ(finder.FindRoot(*factory.Create("ident"), 0), 0);
}

// возвращаем текущую точку при нулевой производной без исключения
TEST(RootFinderTest, DoesNotRequireExistenceOfRoot) {
    FunctionFactory factory;
    const RootFinder finder(0.1, 20);
    EXPECT_DOUBLE_EQ(finder.FindRoot(*factory.Create("const", 5), 3), 3);
    EXPECT_DOUBLE_EQ(finder.FindRoot(*factory.Create("polynomial", {1, 0, 1}), 0), 0);
}

// выполняем все шаги даже при удалении от корня
TEST(RootFinderTest, DoesNotStopWhenIterationsDiverge) {
    FunctionFactory factory;
    const RootFinder finder(3, 3);
    EXPECT_NEAR(finder.FindRoot(*factory.Create("ident"), 1), -8, 1e-8);
}

// возвращаем неконечный результат без проверки сходимости
TEST(RootFinderTest, PropagatesNonFiniteCalculations) {
    FunctionFactory factory;
    const RootFinder finder(0.1, 2);
    EXPECT_TRUE(std::isnan(finder.FindRoot(*factory.Create("power", 0.5), -1)));
}

// отклоняем неположительный или неконечный шаг и отрицательное число итераций
TEST(RootFinderTest, RejectsInvalidSettings) {
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (double step : {0.0, -0.1, infinity, -infinity, nan}) {
        EXPECT_THROW((void)RootFinder(step, 10), std::invalid_argument);
    }
    EXPECT_THROW((void)RootFinder(0.1, -1), std::invalid_argument);
}

// отклоняем NaN и бесконечность в начальной точке
TEST(RootFinderTest, RejectsNonFiniteInitialPoint) {
    FunctionFactory factory;
    const RootFinder finder(0.1, 10);
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (double initial : {infinity, -infinity, nan}) {
        EXPECT_THROW(finder.FindRoot(*factory.Create("ident"), initial), std::invalid_argument);
    }
}
}
