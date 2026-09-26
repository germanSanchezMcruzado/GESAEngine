cmake_minimum_required(VERSION 3.20)
project(GESACore)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(GESACore STATIC
    src/test.cpp
 "include/Log/Log.h")

target_include_directories(GESACore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(GESACore PUBLIC 
    GESAMath
)