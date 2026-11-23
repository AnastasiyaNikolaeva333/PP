cmake_minimum_required(VERSION 3.20)
project(bank CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_library(bank_core
    Bank/Bank.cpp
    Bank/Wallet.cpp
    Bank/Economy.cpp
)
target_include_directories(bank_core PUBLIC Bank)
target_link_libraries(bank_core PUBLIC Threads::Threads)

add_executable(bank main.cpp)
target_link_libraries(bank PRIVATE bank_core)

enable_testing()
add_executable(bank_tests Tests/Tests.cpp)
target_link_libraries(bank_tests PRIVATE bank_core)
target_include_directories(bank_tests PRIVATE Bank Tests .)
add_test(NAME bank_tests COMMAND bank_tests)