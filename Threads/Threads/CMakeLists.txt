cmake_minimum_required(VERSION 3.20)
project(Threads LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(threads main.cpp)

if (MSVC)
    target_compile_options(threads PRIVATE /W4 /permissive- /EHsc /utf-8)
else()
    target_compile_options(threads PRIVATE -Wall -Wextra -Wpedantic)
endif()