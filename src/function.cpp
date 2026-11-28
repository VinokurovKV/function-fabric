#include "function.hpp"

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
