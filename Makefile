.DEFAULT_GOAL := build

# загружаем локальный путь к CMake, если он задан
-include Makefile.local

CMAKE ?= cmake

.PHONY: build run test

# собираем библиотеку и приложение без загрузки тестовых зависимостей
build:
	"$(CMAKE)" -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF
	"$(CMAKE)" --build build --parallel

# пересобираем и запускаем приложение
run: build
	./build/function_fabric_app

# собираем и запускаем тесты в отдельной папке
test:
	"$(CMAKE)" -S . -B build-tests -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
	"$(CMAKE)" --build build-tests --parallel
	"$(CMAKE)" -E env CTEST_OUTPUT_ON_FAILURE=1 "$(CMAKE)" --build build-tests --target test
