cmake_minimum_required(VERSION 3.20)
project(GESAEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(GESAEngine STATIC
    src/test.cpp
)

target_include_directories(GESAEngine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(GESAEngine PUBLIC
    GESACore
    GESAMath
    GESAIOS
    GESAResource
    GESAGLFW
)

target_link_libraries(GESAEngine PRIVATE GESAIOS_EngineAccess GESAResource_EngineAccess)