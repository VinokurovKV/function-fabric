#pragma once

#include "function.hpp"

#include <initializer_list>
#include <string>
#include <variant>
#include <vector>

class FunctionFactory {
public:
    // принимаем отсутствие параметра, число или вектор коэффициентов
    using Parameter = std::variant<std::monostate, double, std::vector<double>>;

    FunctionFactory() = default;
    // запрещаем копирование и перемещение фабрики
    FunctionFactory(const FunctionFactory&) = delete;
    FunctionFactory& operator=(const FunctionFactory&) = delete;
    FunctionFactory(FunctionFactory&&) = delete;
    FunctionFactory& operator=(FunctionFactory&&) = delete;

    // создаём функцию по имени и параметрам
    const TFunction* Create(const std::string& type, const Parameter& parameter = {});
    const TFunction* Create(const std::string& type, double parameter);
    const TFunction* Create(const std::string& type,
                            std::initializer_list<double> coefficients);

private:
    detail::FunctionStorage storage_;
};
