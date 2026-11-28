# Function Fabric

Библиотека функций одной переменной для второго задания практикума по C++.
Архитектурные решения описаны в [docs/adr.md](docs/adr.md).

## Сборка и запуск тестов

Из корня проекта:

```sh
make       # собираем библиотеку и приложение
make run   # собираем и запускаем приложение
make test  # собираем и запускаем тесты
```

`make` и `make run` используют папку `build`, а `make test` — `build-tests`.
После изменения кода достаточно повторить нужную команду.

Требуются компилятор с поддержкой C++17, CMake 3.24 или новее и инструмент
сборки (Make для коротких команд выше). При первой конфигурации с тестами нужен
доступ к GitHub: CMake загружает GoogleTest/GoogleMock с зафиксированного коммита.
Подключение сделано через FetchContent по
[официальной инструкции GoogleTest](https://google.github.io/googletest/quickstart-cmake.html).

Если CMake не находится в PATH, его путь можно указать в локальном файле
`Makefile.local` (он исключён из Git):

```make
CMAKE := /путь/к/cmake
```

На текущем компьютере этот файл уже указывает на временную установку CMake
в `/tmp/function-fabric-build-tools/cmake/data/bin/cmake`. Если временная папка
будет удалена, потребуется установить CMake и обновить либо удалить `Makefile.local`.

Те же действия напрямую через CMake:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF
cmake --build build --parallel
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build-tests --parallel
ctest --test-dir build-tests --output-on-failure
```

`function_fabric` — компилируемая библиотека, `function_fabric_tests` —
исполняемый файл gtest/gmock. CTest обнаруживает и запускает отдельные тесты.
Файлы тестов нужно явно добавлять в `tests/CMakeLists.txt`.

Для конфигурации без тестов и без загрузки GoogleTest:

```sh
cmake -S . -B build-no-tests -DBUILD_TESTING=OFF
cmake --build build-no-tests --parallel
```

## Основные функции

Программа в `app/main.cpp` создаёт пять функций и печатает их значения и производные в точке 3:

```sh
make run
```

Чтобы попробовать свои параметры и другую точку, измените `app/main.cpp`
и повторите сборку и запуск. Программа собирается также с `BUILD_TESTING=OFF`.

```cpp
#include "factory.hpp"

FunctionFactory factory;
const auto* f = factory.Create("power", 2);
const auto* g = factory.Create("polynomial", {7, 0, 3, 15});
const double value = (*f)(3);       // 9
const double derivative = f->GetDeriv(3); // примерно 6
const auto text = g->ToString();    // "7 + 3*x^2 + 15*x^3"
```

| Имя | Параметр | Значение |
| --- | --- | --- |
| `ident` | отсутствует | `x` |
| `const` | число `c` | `c` |
| `power` | число `p` | `x^p` |
| `exp` | отсутствует | `exp(x)` |
| `polynomial` | непустой вектор `c` | `c[0] + c[1]*x + ...` |

Параметры также можно передавать через `FunctionFactory::Parameter`
(`std::variant<std::monostate, double, std::vector<double>>`). Неизвестное имя,
неподходящий тип параметра, пустой вектор, NaN или бесконечность в параметрах
вызывают `std::invalid_argument`. Неконечные результаты вычисления возвращаются
как есть: например, дробная степень отрицательного числа даёт NaN.

Фабрика владеет функциями и возвращает невладеющие указатели. Указатели
сохраняют адрес при создании новых функций. Копии `TFunction` разрешены;
все функции и их копии должны использоваться только при живой фабрике.
Саму фабрику нельзя копировать или перемещать.

Производная считается центральной разностью с шагом `1e-5` согласно ADR.

## Арифметические выражения

```cpp
const auto sum = *f + *g;
const auto expression = sum / *factory.Create("const", 2);
const double result = expression(1);            // 13
const double derivative = expression.GetDeriv(1); // примерно 26.5
```

Операторы `+`, `-`, `*`, `/` возвращают `TFunction` по значению.
Операнды должны быть функциями одной фабрики; неподдерживаемые типы
и разные фабрики вызывают `std::logic_error`. Числа нужно явно создавать
через `Create("const", число)`.

Фабрика сохраняет копии операндов: временные выражения и последующее
присваивание исходным объектам не меняют уже построенное выражение.
Копирование выражений не копирует всё дерево вычислений. Фабрика должна
жить дольше всех выражений. При делении на ноль возвращается NaN или
бесконечность по правилам арифметики `double`.

## Поиск корня

```cpp
#include "root_finder.hpp"

const auto equation = *factory.Create("power", 2) - *factory.Create("const", 4);
const RootFinder finder(0.01, 300); // шаг и число итераций
const double root = finder.FindRoot(equation, 3); // примерно 2
```

`FindRoot` минимизирует `f(x)^2 / 2`, выполняя заданное число обновлений
`x -= step * f(x) * f.GetDeriv(x)`. Настройки можно использовать повторно
с разными функциями и начальными точками. При нуле итераций возвращается
начальная точка без вычисления функции.

Шаг должен быть конечным и положительным, число итераций — неотрицательным,
начальная точка — конечной. Нарушения вызывают `std::invalid_argument`.
Сходимость и наличие корня не проверяются: возвращается последняя точка,
включая NaN или бесконечность при неконечных результатах вычислений.

Графики будут добавлены на следующем этапе.
