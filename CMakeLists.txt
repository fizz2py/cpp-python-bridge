cmake_minimum_required(VERSION 3.15)
project(CppPythonBridge CXX)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()


add_compile_options(-Wall -Wextra -Werror)


include(FetchContent)

FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11.git
    GIT_TAG        v3.0.0
)
FetchContent_MakeAvailable(pybind11)

pybind11_add_module(
    cpp_math_engine
    src/bindings.cpp
    src/math_engine.cpp
    src/data_processor.cpp
)

target_include_directories(cpp_math_engine PRIVATE include)

set_target_properties(cpp_math_engine PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
)
