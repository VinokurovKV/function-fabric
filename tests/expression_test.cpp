#include "factory.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
// проверяем значения всех четырёх операций
TEST(ExpressionTest, EvaluatesArithmeticOperations) {
    FunctionFactory factory;
    const auto* f = factory.Create("power", 2);
    const auto* g = factory.Create("polynomial", {1, 1});
    EXPECT_DOUBLE_EQ((*f + *g)(3), 13);
    EXPECT_DOUBLE_EQ((*f - *g)(3), 5);
    EXPECT_DOUBLE_EQ((*f * *g)(3), 36);
    EXPECT_DOUBLE_EQ((*f / *g)(3), 2.25);
    EXPECT_DOUBLE_EQ((*g - *f)(3), -5);
    EXPECT_DOUBLE_EQ((*g / *f)(3), 4.0 / 9.0);
    EXPECT_EQ((*f - *g).ToString(), "(x^2) - (1 + x)");
}

// собираем вложенное выражение с временными промежуточными результатами
TEST(ExpressionTest, EvaluatesNestedExpressions) {
    FunctionFactory factory;
    const auto* f = factory.Create("power", 2);
    const auto* g = factory.Create("polynomial", {1, 1});
    const auto* c = factory.Create("const", 2);
    const auto expression = (*f + *g) * (*g - *f) / (*g + *c);
    EXPECT_NEAR(expression(2), -1.4, 1e-12);
    EXPECT_NEAR(expression(3), -65.0 / 6.0, 1e-12);
}

// проверяем производные выражений по известным формулам
TEST(ExpressionTest, DifferentiatesArithmeticOperations) {
    FunctionFactory factory;
    const auto* f = factory.Create("power", 2);
    const auto* g = factory.Create("polynomial", {1, 1});
    EXPECT_NEAR((*f + *g).GetDeriv(3), 7, 1e-6);
    EXPECT_NEAR((*f - *g).GetDeriv(3), 5, 1e-6);
    EXPECT_NEAR((*f * *g).GetDeriv(3), 33, 1e-6);
    EXPECT_NEAR((*f / *g).GetDeriv(3), 0.9375, 1e-6);
}

// проверяем сумму и производную из примера задания
TEST(ExpressionTest, SupportsClientExample) {
    FunctionFactory factory;
    const auto* f = factory.Create("power", 2);
    const auto* g = factory.Create("polynomial", {7, 0, 3, 15});
    const auto expression = *f + *g;
    EXPECT_DOUBLE_EQ(expression(1), 26);
    EXPECT_NEAR(expression.GetDeriv(1), 53, 1e-6);
}

// проверяем выражение после удаления локальных операндов
TEST(ExpressionTest, RetainsOperandsAfterLocalObjectsAreDestroyed) {
    FunctionFactory factory;
    const auto expression = [&factory] {
        const auto f = *factory.Create("power", 2);
        const auto g = *factory.Create("const", 2);
        return (f + g) * (f - g);
    }();
    EXPECT_DOUBLE_EQ(expression(3), 77);
    EXPECT_NEAR(expression.GetDeriv(3), 108, 1e-6);
}

// проверяем, что изменение операнда не меняет готовое выражение
TEST(ExpressionTest, KeepsSnapshotOfOperands) {
    FunctionFactory factory;
    auto f = *factory.Create("power", 2);
    const auto* c = factory.Create("const", 2);
    const auto expression = f + *c;
    f = *factory.Create("ident");
    EXPECT_DOUBLE_EQ(expression(3), 11);
    EXPECT_NEAR(expression.GetDeriv(3), 6, 1e-6);
}

// проверяем копирование, перемещение и присваивание выражений
TEST(ExpressionTest, CopiesMovesAndAssignmentsPreserveExpressions) {
    FunctionFactory factory;
    const auto* f = factory.Create("power", 2);
    const auto* c = factory.Create("const", 2);
    auto original = *f + *c;
    auto copy = original;
    auto moved = std::move(copy);
    auto assigned = *factory.Create("ident");
    assigned = original;
    original = *f - *c;
    EXPECT_DOUBLE_EQ(original(3), 7);
    EXPECT_DOUBLE_EQ(moved(3), 11);
    EXPECT_DOUBLE_EQ(assigned(3), 11);
    EXPECT_NEAR(moved.GetDeriv(3), 6, 1e-6);
    EXPECT_NEAR(assigned.GetDeriv(3), 6, 1e-6);
}

// используем старое значение выражения при присваивании самому себе
TEST(ExpressionTest, SupportsSelfReferencingAssignment) {
    FunctionFactory factory;
    const auto* x = factory.Create("ident");
    auto expression = *x + *x;
    expression = expression * expression;
    EXPECT_DOUBLE_EQ(expression(3), 36);
    EXPECT_NEAR(expression.GetDeriv(3), 24, 1e-6);
}

// проверяем сохранность выражения после роста контейнера фабрики
TEST(ExpressionTest, SurvivesStorageGrowth) {
    FunctionFactory factory;
    const auto* x = factory.Create("ident");
    const auto expression = (*x + *x) * (*x - *x);
    for (int i = 0; i < 1024; ++i) {
        const auto unused = *x + *x;
        (void)unused;
    }
    EXPECT_DOUBLE_EQ(expression(3), 0);
}

// проверяем неподдерживаемый тип с обеих сторон каждого оператора
template <class T>
void ExpectUnsupportedOperand(const TFunction& function, const T& value) {
    EXPECT_THROW((void)(function + value), std::logic_error);
    EXPECT_THROW((void)(value + function), std::logic_error);
    EXPECT_THROW((void)(function - value), std::logic_error);
    EXPECT_THROW((void)(value - function), std::logic_error);
    EXPECT_THROW((void)(function * value), std::logic_error);
    EXPECT_THROW((void)(value * function), std::logic_error);
    EXPECT_THROW((void)(function / value), std::logic_error);
    EXPECT_THROW((void)(value / function), std::logic_error);
}

// отклоняем числа, строки, указатели и произвольные объекты
TEST(ExpressionTest, RejectsUnsupportedOperandTypes) {
    FunctionFactory factory;
    const auto* f = factory.Create("ident");
    ExpectUnsupportedOperand(*f, 2);
    ExpectUnsupportedOperand(*f, 2.0);
    ExpectUnsupportedOperand(*f, "abc");
    ExpectUnsupportedOperand(*f, std::string("abc"));
    ExpectUnsupportedOperand(*f, f);
    ExpectUnsupportedOperand(*f, nullptr);
    struct Unsupported {};
    ExpectUnsupportedOperand(*f, Unsupported{});
    EXPECT_DOUBLE_EQ((*f + *f)(3), 6);
}

// запрещаем операции между функциями разных фабрик
TEST(ExpressionTest, RejectsDifferentFactories) {
    FunctionFactory first;
    FunctionFactory second;
    const auto* f = first.Create("ident");
    const auto* g = second.Create("ident");
    EXPECT_THROW((void)(*f + *g), std::logic_error);
    EXPECT_THROW((void)(*f - *g), std::logic_error);
    EXPECT_THROW((void)(*f * *g), std::logic_error);
    EXPECT_THROW((void)(*f / *g), std::logic_error);
    const auto expression = *f + *f;
    EXPECT_THROW((void)(expression + *g), std::logic_error);
}

// сохраняем NaN и бесконечность при делении на ноль
TEST(ExpressionTest, PreservesNonFiniteDivisionResults) {
    FunctionFactory factory;
    const auto* one = factory.Create("const", 1);
    const auto* zero = factory.Create("const", 0);
    EXPECT_TRUE(std::isinf((*one / *zero)(3)));
    EXPECT_TRUE(std::isnan((*zero / *zero)(3)));
}
}
