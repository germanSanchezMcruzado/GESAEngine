cmake_minimum_required(VERSION 3.20)
project(GESAGLFW)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 CONFIG REQUIRED)

add_library(GESAGLFW STATIC
    src/internal/GLFWWindowSystem.cpp
    src/internal/GLFWInputProvider.cpp
)

add_library(GESAGLFW_EngineAccess INTERFACE)

target_include_directories(GESAGLFW_EngineAccess INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_include_directories(GESAGLFW PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_link_libraries(GESAGLFW_EngineAccess INTERFACE
    GESAGLFW
)

target_link_libraries(GESAGLFW PUBLIC GESACore glfw)