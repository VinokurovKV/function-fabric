#include "factory.hpp"

#include <gmock/gmock.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
// задаём параметры функции и ожидаемые результаты
struct FunctionCase {
    std::string type;
    FunctionFactory::Parameter parameter;
    double x;
    double expected;
    std::string description;
};

class BasicFunctionTest : public ::testing::TestWithParam<FunctionCase> {};

// проверяем значение и строку функции для каждого набора параметров
TEST_P(BasicFunctionTest, EvaluatesAndDescribesFunction) {
    const auto& test = GetParam();
    FunctionFactory factory;
    const auto* function = factory.Create(test.type, test.parameter);
    EXPECT_DOUBLE_EQ((*function)(test.x), test.expected);
    EXPECT_EQ(function->ToString(), test.description);
}

// запускаем общий тест для пяти основных функций
INSTANTIATE_TEST_SUITE_P(
    Builtins, BasicFunctionTest,
    ::testing::Values(
        FunctionCase{"ident", {}, -2.5, -2.5, "x"},
        FunctionCase{"ident", {}, 0, 0, "x"},
        FunctionCase{"const", 3.5, -100, 3.5, "3.5"},
        FunctionCase{"const", -2.0, 0, -2, "-2"},
        FunctionCase{"power", 2.0, -3, 9, "x^2"},
        FunctionCase{"power", 0.0, 4, 1, "x^0"},
        FunctionCase{"power", -2.0, 2, 0.25, "x^(-2)"},
        FunctionCase{"power", 0.5, 4, 2, "x^0.5"},
        FunctionCase{"exp", {}, 0, 1, "exp(x)"},
        FunctionCase{"exp", {}, 1, std::exp(1.0), "exp(x)"},
        FunctionCase{"polynomial", std::vector<double>{7, 0, 3, 15}, 2, 139,
                     "7 + 3*x^2 + 15*x^3"},
        FunctionCase{"polynomial", std::vector<double>{7, 0, 3, 15}, -1, -5,
                     "7 + 3*x^2 + 15*x^3"},
        FunctionCase{"polynomial", std::vector<double>{0, -1, 1, -2}, 2, -14,
                     "-x + x^2 - 2*x^3"},
        FunctionCase{"polynomial", std::vector<double>{0, 0, 0}, 5, 0, "0"},
        FunctionCase{"polynomial", std::vector<double>{4}, -5, 4, "4"},
        FunctionCase{"polynomial", std::vector<double>{0, 1, 0}, 3, 3, "x"}));

// проверяем создание функций из примера задания
TEST(FunctionFactoryTest, AcceptsIntegerAndCoefficientListFromClientExample) {
    FunctionFactory factory;
    const auto* power = factory.Create("power", 2);
    const auto* polynomial = factory.Create("polynomial", {7, 0, 3, 15});
    EXPECT_DOUBLE_EQ((*power)(10), 100);
    EXPECT_DOUBLE_EQ((*polynomial)(10), 15307);
}

// проверяем исключения для неизвестных имён
TEST(FunctionFactoryTest, RejectsUnknownNames) {
    FunctionFactory factory;
    for (const auto* name : {"", "sin", "Power", "EXP"}) {
        SCOPED_TRACE(name);
        EXPECT_THROW(factory.Create(name), std::invalid_argument);
    }
}

// проверяем исключения для неподходящих типов параметра
TEST(FunctionFactoryTest, RejectsWrongParameterTypes) {
    FunctionFactory factory;
    const std::vector<std::string> types = {"ident", "const", "power", "exp", "polynomial"};
    const std::vector<FunctionFactory::Parameter> parameters = {
        std::monostate{}, 2.0, std::vector<double>{1, 2}};
    for (const auto& type : types) {
        SCOPED_TRACE(type);
        for (std::size_t i = 0; i < parameters.size(); ++i) {
            SCOPED_TRACE(i);
            // исключаем допустимые сочетания имени и параметра
            const bool valid = (i == 0 && (type == "ident" || type == "exp")) ||
                               (i == 1 && (type == "const" || type == "power")) ||
                               (i == 2 && type == "polynomial");
            if (!valid) {
                EXPECT_THROW(factory.Create(type, parameters[i]), std::invalid_argument);
            }
        }
    }
    // отдельно проверяем пустые коэффициенты
    EXPECT_THROW(factory.Create("polynomial", std::vector<double>{}), std::invalid_argument);
    EXPECT_THROW(factory.Create("polynomial", {}), std::invalid_argument);
}

// проверяем отказ при NaN и бесконечностях в параметрах
TEST(FunctionFactoryTest, RejectsNonFiniteParameters) {
    FunctionFactory factory;
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (double value : {infinity, -infinity, nan}) {
        EXPECT_THROW(factory.Create("const", value), std::invalid_argument);
        EXPECT_THROW(factory.Create("power", value), std::invalid_argument);
        EXPECT_THROW(factory.Create("polynomial", {1, value, 3}), std::invalid_argument);
    }
}

// проверяем работу полинома после изменения и удаления исходных коэффициентов
TEST(FunctionFactoryTest, OwnsAnIndependentCopyOfPolynomialCoefficients) {
    FunctionFactory factory;
    const TFunction* polynomial;
    {
        FunctionFactory::Parameter parameter = std::vector<double>{1, 2, 3};
        polynomial = factory.Create("polynomial", parameter);
        std::get<std::vector<double>>(parameter)[0] = 100;
    }
    EXPECT_DOUBLE_EQ((*polynomial)(2), 17);
    EXPECT_EQ(polynomial->ToString(), "1 + 2*x + 3*x^2");
}

// проверяем старые указатели после создания множества функций
TEST(FunctionFactoryTest, RetainsPointersWhileStorageGrows) {
    FunctionFactory factory;
    const auto* first = factory.Create("power", 2);
    std::vector<const TFunction*> functions;
    for (int i = 0; i < 1024; ++i) {
        functions.push_back(factory.Create("const", i));
    }
    EXPECT_DOUBLE_EQ((*first)(3), 9);
    for (std::size_t i = 0; i < functions.size(); ++i) {
        EXPECT_DOUBLE_EQ((*functions[i])(-5), static_cast<double>(i));
    }
}

// проверяем работу фабрики и функций после ошибок создания
TEST(FunctionFactoryTest, FailedCreationDoesNotInvalidateExistingFunctions) {
    FunctionFactory factory;
    const auto* function = factory.Create("ident");
    EXPECT_THROW(factory.Create("power"), std::invalid_argument);
    EXPECT_THROW(factory.Create("unknown"), std::invalid_argument);
    EXPECT_DOUBLE_EQ((*function)(2), 2);
    EXPECT_DOUBLE_EQ((*factory.Create("const", 4))(10), 4);
}

// проверяем независимость копий при присваивании другой функции
TEST(FunctionTest, CopiesAndAssignmentsPreserveValueAndDerivative) {
    FunctionFactory factory;
    auto copy = *factory.Create("power", 2);
    auto assigned = *factory.Create("const", 5);
    assigned = copy;
    copy = *factory.Create("ident");
    EXPECT_DOUBLE_EQ(copy(3), 3);
    EXPECT_NEAR(copy.GetDeriv(3), 1, 1e-8);
    EXPECT_DOUBLE_EQ(assigned(3), 9);
    EXPECT_EQ(assigned.ToString(), "x^2");
    EXPECT_NEAR(assigned.GetDeriv(3), 6, 1e-8);
}

// сравниваем численные производные с известными значениями с допуском
TEST(FunctionTest, NumericalDerivativeMatchesBasicFunctionFormulas) {
    FunctionFactory factory;
    EXPECT_NEAR(factory.Create("ident")->GetDeriv(-2), 1, 1e-8);
    EXPECT_DOUBLE_EQ(factory.Create("const", 7)->GetDeriv(1), 0);
    EXPECT_NEAR(factory.Create("power", 2)->GetDeriv(3), 6, 1e-8);
    EXPECT_NEAR(factory.Create("exp")->GetDeriv(1), std::exp(1.0), 1e-8);
    EXPECT_NEAR(factory.Create("polynomial", {7, 0, 3, 15})->GetDeriv(1), 51, 1e-7);
}

// проверяем возврат NaN и бесконечности при вычислении функций
TEST(FunctionTest, PreservesNonFiniteResultsForUndefinedOrOverflowingValues) {
    FunctionFactory factory;
    EXPECT_TRUE(std::isnan((*factory.Create("power", 0.5))(-1)));
    EXPECT_TRUE(std::isinf((*factory.Create("power", -1))(0)));
    EXPECT_TRUE(std::isinf((*factory.Create("exp"))(1000)));
}
}
