# Function Fabric

Библиотека функций одной переменной для второго задания практикума по C++.
Архитектурные решения описаны в [docs/adr.md](docs/adr.md).

## Сборка и запуск тестов

Требуются компилятор с поддержкой C++17, CMake 3.24 или новее и инструмент
сборки (например, Make или Ninja). При первой конфигурации с тестами нужен
доступ к GitHub: CMake загружает GoogleTest/GoogleMock с зафиксированного коммита.
Подключение сделано через FetchContent по
[официальной инструкции GoogleTest](https://google.github.io/googletest/quickstart-cmake.html).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Сейчас подготовлена только инфраструктура: `function_fabric` — интерфейсная
цель без реализации, а `function_fabric_tests` — исполняемый файл gtest/gmock
без тестов библиотеки. CTest запускает этот файл; успешный запуск пока
подтверждает только работоспособность сборки и тестового окружения.

При добавлении реализации цель `function_fabric` станет компилируемой
библиотекой. Файлы тестов нужно явно добавлять в `tests/CMakeLists.txt`.

Для конфигурации без тестов и без загрузки GoogleTest:

```sh
cmake -S . -B build-no-tests -DBUILD_TESTING=OFF
cmake --build build-no-tests --parallel
```
