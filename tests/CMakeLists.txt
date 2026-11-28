add_executable(function_fabric_tests main.cpp)
target_link_libraries(
    function_fabric_tests
    PRIVATE
        function_fabric::function_fabric
        GTest::gmock
)

add_test(NAME function_fabric_tests COMMAND function_fabric_tests)
