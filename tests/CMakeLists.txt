add_executable(function_fabric_tests
    main.cpp
    factory_test.cpp
    expression_test.cpp
    root_finder_test.cpp
    plotter_test.cpp
)
target_link_libraries(
    function_fabric_tests
    PRIVATE
        function_fabric::function_fabric
        GTest::gmock
)

include(GoogleTest)
# регистрируем тесты в CTest с числовыми индексами параметров
gtest_discover_tests(function_fabric_tests NO_PRETTY_VALUES)
