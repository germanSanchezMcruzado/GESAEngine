cmake_minimum_required(VERSION 3.20)
project(GESAMath)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(GESAMath
    src/test.cpp
)

target_include_directories(GESAMath PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include/interface
)

target_include_directories(GESAMath PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)