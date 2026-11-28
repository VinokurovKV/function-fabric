#include "factory.hpp"

#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace {
using Parameter = FunctionFactory::Parameter;

struct Definition {
    std::function<double(double)> value;
    std::string description;
};

std::string Number(double value) {
    std::ostringstream out;
    // записываем число с точкой и точностью double
    out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return out.str();
}

void RequireNoParameter(const Parameter& parameter) {
    if (!std::holds_alternative<std::monostate>(parameter)) {
        throw std::invalid_argument("This function takes no parameter");
    }
}

double RequireNumber(const Parameter& parameter) {
    const auto* number = std::get_if<double>(&parameter);
    if (!number || !std::isfinite(*number)) {
        throw std::invalid_argument("Expected a finite numeric parameter");
    }
    return *number;
}

std::string PolynomialString(const std::vector<double>& coefficients) {
    // собираем строку полинома: {7, 0, 3} → "7 + 3*x^2"
    std::string result;
    for (std::size_t i = 0; i < coefficients.size(); ++i) {
        const double coefficient = coefficients[i];
        if (coefficient == 0) {
            continue;
        }
        if (result.empty()) {
            if (coefficient < 0) result += "-";
        } else {
            result += coefficient < 0 ? " - " : " + ";
        }
        const double magnitude = std::abs(coefficient);
        if (i == 0 || magnitude != 1) {
            result += Number(magnitude);
            if (i != 0) result += "*";
        }
        if (i != 0) {
            result += "x";
            if (i != 1) result += "^" + std::to_string(i);
        }
    }
    return result.empty() ? "0" : result;
}

// связываем имена функций с кодом их создания
const std::unordered_map<std::string, std::function<Definition(const Parameter&)>> creators = {
    {"ident", [](const Parameter& parameter) -> Definition {
        RequireNoParameter(parameter);
        return {[](double x) { return x; }, "x"};
    }},
    {"const", [](const Parameter& parameter) -> Definition {
        const double value = RequireNumber(parameter);
        return {[value](double) { return value; }, Number(value)};
    }},
    {"power", [](const Parameter& parameter) -> Definition {
        const double exponent = RequireNumber(parameter);
        const std::string power = Number(exponent);
        return {[exponent](double x) { return std::pow(x, exponent); },
                "x^" + (exponent < 0 ? "(" + power + ")" : power)};
    }},
    {"exp", [](const Parameter& parameter) -> Definition {
        RequireNoParameter(parameter);
        return {[](double x) { return std::exp(x); }, "exp(x)"};
    }},
    {"polynomial", [](const Parameter& parameter) -> Definition {
        const auto* coefficients = std::get_if<std::vector<double>>(&parameter);
        if (!coefficients || coefficients->empty()) {
            throw std::invalid_argument("Expected a nonempty coefficient vector");
        }
        for (double coefficient : *coefficients) {
            if (!std::isfinite(coefficient)) {
                throw std::invalid_argument("Polynomial coefficients must be finite");
            }
        }
        // копируем коэффициенты внутрь функтора
        return {[coefficients = *coefficients](double x) {
                    double result = 0;
                    // вычисляем полином последовательным умножением на x
                    for (auto it = coefficients.rbegin(); it != coefficients.rend(); ++it) {
                        result = result * x + *it;
                    }
                    return result;
                },
                PolynomialString(*coefficients)};
    }},
};
}

const TFunction* FunctionFactory::Create(const std::string& type, const Parameter& parameter) {
    const auto creator = creators.find(type);
    if (creator == creators.end()) {
        throw std::invalid_argument("Unknown function type: " + type);
    }
    auto definition = creator->second(parameter);
    // создаём функцию через закрытый конструктор
    auto function = std::unique_ptr<TFunction>(new TFunction(
        std::move(definition.value), std::move(definition.description), &storage_));
    const TFunction* result = function.get();
    // передаём функцию на хранение фабрике
    storage_.functions.push_back(std::move(function));
    return result;
}

const TFunction* FunctionFactory::Create(const std::string& type, double parameter) {
    return Create(type, Parameter{parameter});
}

const TFunction* FunctionFactory::Create(const std::string& type,
                                        std::initializer_list<double> coefficients) {
    return Create(type, Parameter{std::vector<double>(coefficients)});
}
