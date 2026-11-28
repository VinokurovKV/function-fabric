cmake_minimum_required(VERSION 3.24)

project(function_fabric VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The implementation sources will be added in the next stage.
add_library(function_fabric INTERFACE)
add_library(function_fabric::function_fabric ALIAS function_fabric)
target_compile_features(function_fabric INTERFACE cxx_std_17)

include(CTest)

if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://codeload.github.com/google/googletest/zip/03597a01ee50ed33e9dfd640b249b4be3799d395
        DOWNLOAD_NAME googletest.zip
        TIMEOUT 120
        INACTIVITY_TIMEOUT 30
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK ON CACHE BOOL "" FORCE)
    if(MSVC)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    endif()
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(tests)
endif()
