cmake_minimum_required(VERSION 3.20)
project(GESAIOS)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(GESAIOS STATIC
    src/test.cpp
)

target_include_directories(GESAIOS PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include 
)

target_link_libraries(GESAIOS PUBLIC GESACore)