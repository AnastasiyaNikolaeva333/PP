cmake_minimum_required(VERSION 3.20)
project(blur CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(blur main.cpp stb_impl.cpp)
find_package(Threads REQUIRED)
target_link_libraries(blur PRIVATE Threads::Threads)