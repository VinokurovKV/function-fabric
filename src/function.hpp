#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace detail {
struct FunctionStorage;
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
}
