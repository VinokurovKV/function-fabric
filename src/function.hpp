#pragma once

#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

class TFunction;

namespace detail {
struct FunctionStorage;
using Operand = std::variant<std::monostate, std::reference_wrapper<const TFunction>>;
TFunction MakeExpression(const Operand& left, const Operand& right, char operation);
}

class FunctionFactory;

// храним вычисление значения, производной и строку функции
class TFunction {
public:
    TFunction(const TFunction&) = default;
    TFunction(TFunction&&) = default;
    TFunction& operator=(const TFunction&) = default;
    TFunction& operator=(TFunction&&) = default;

    double operator()(double x) const;
    double GetDeriv(double x) const;
    const std::string& ToString() const;

private:
    friend class FunctionFactory;
    friend TFunction detail::MakeExpression(const detail::Operand&, const detail::Operand&, char);

    TFunction(std::function<double(double)> value, std::string description,
              detail::FunctionStorage* storage);

    std::function<double(double)> value_;
    std::function<double(double)> derivative_;
    std::string description_;
    // запоминаем контейнер фабрики, не владея им
    detail::FunctionStorage* storage_;
};

namespace detail {
struct FunctionStorage {
    // храним функции в отдельных объектах со стабильными адресами
    std::vector<std::unique_ptr<TFunction>> functions;
};

// сохраняем ссылку на функцию, остальные типы отмечаем как недопустимые
template <class T>
Operand ToOperand(const T& value) {
    if constexpr (std::is_same_v<T, TFunction>) {
        return std::cref(value);
    } else {
        return std::monostate{};
    }
}

// включаем перегрузки только для операций с участием TFunction
template <class Left, class Right>
using EnableFunctionOperand = std::enable_if_t<
    std::is_same_v<std::decay_t<Left>, TFunction> ||
    std::is_same_v<std::decay_t<Right>, TFunction>, int>;
}

template <class Left, class Right, detail::EnableFunctionOperand<Left, Right> = 0>
TFunction operator+(const Left& left, const Right& right) {
    return detail::MakeExpression(detail::ToOperand(left), detail::ToOperand(right), '+');
}

template <class Left, class Right, detail::EnableFunctionOperand<Left, Right> = 0>
TFunction operator-(const Left& left, const Right& right) {
    return detail::MakeExpression(detail::ToOperand(left), detail::ToOperand(right), '-');
}

template <class Left, class Right, detail::EnableFunctionOperand<Left, Right> = 0>
TFunction operator*(const Left& left, const Right& right) {
    return detail::MakeExpression(detail::ToOperand(left), detail::ToOperand(right), '*');
}

template <class Left, class Right, detail::EnableFunctionOperand<Left, Right> = 0>
TFunction operator/(const Left& left, const Right& right) {
    return detail::MakeExpression(detail::ToOperand(left), detail::ToOperand(right), '/');
}
