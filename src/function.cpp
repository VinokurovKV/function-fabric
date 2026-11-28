#include "function.hpp"

#include <stdexcept>
#include <utility>

TFunction::TFunction(std::function<double(double)> value, std::string description,
                     detail::FunctionStorage* storage)
    : value_(std::move(value)),
      // копируем вычисление значения в функтор производной
      derivative_([value = value_](double x) {
          // вычисляем производную по значениям слева и справа от x
          constexpr double step = 1e-5;
          return (value(x + step) - value(x - step)) / (2 * step);
      }),
      description_(std::move(description)),
      storage_(storage) {}

double TFunction::operator()(double x) const {
    return value_(x);
}

double TFunction::GetDeriv(double x) const {
    return derivative_(x);
}

const std::string& TFunction::ToString() const {
    return description_;
}

TFunction detail::MakeExpression(const Operand& left, const Operand& right, char operation) {
    // отклоняем неподдерживаемые типы до создания выражения
    const auto* left_function = std::get_if<std::reference_wrapper<const TFunction>>(&left);
    const auto* right_function = std::get_if<std::reference_wrapper<const TFunction>>(&right);
    if (!left_function || !right_function) {
        throw std::logic_error("Arithmetic operands must be TFunction objects");
    }
    const auto& lhs = left_function->get();
    const auto& rhs = right_function->get();
    if (lhs.storage_ != rhs.storage_) {
        throw std::logic_error("Arithmetic operands must belong to the same factory");
    }

    // выбираем вычисление для нужного оператора
    std::function<double(double, double)> calculate;
    switch (operation) {
        case '+': calculate = std::plus<double>{}; break;
        case '-': calculate = std::minus<double>{}; break;
        case '*': calculate = std::multiplies<double>{}; break;
        case '/': calculate = std::divides<double>{}; break;
        default: throw std::logic_error("Unknown arithmetic operation");
    }

    // копируем операнды, чтобы выражение не зависело от временных объектов
    auto left_copy = std::make_unique<TFunction>(lhs);
    auto right_copy = std::make_unique<TFunction>(rhs);
    const auto* left_ptr = left_copy.get();
    const auto* right_ptr = right_copy.get();
    TFunction expression(
        [left_ptr, right_ptr, calculate](double x) {
            return calculate((*left_ptr)(x), (*right_ptr)(x));
        },
        "(" + lhs.ToString() + ") " + operation + " (" + rhs.ToString() + ")",
        lhs.storage_);

    // храним копии у фабрики, а выражение возвращаем по значению
    lhs.storage_->functions.push_back(std::move(left_copy));
    lhs.storage_->functions.push_back(std::move(right_copy));
    return expression;
}
