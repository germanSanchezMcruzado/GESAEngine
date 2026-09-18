cmake_minimum_required(VERSION 3.20)
project(GESAIOS)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(GESAIOS STATIC
    src/internal/InputManager.cpp
    src/internal/FileManager.cpp
    src/interface/Input.cpp
    src/interface/File.cpp
)

add_library(GESAIOS_EngineAccess INTERFACE)

target_include_directories(GESAIOS_EngineAccess INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_include_directories(GESAIOS PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include/interface
)

target_include_directories(GESAIOS PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_link_libraries(GESAIOS_EngineAccess INTERFACE
    GESAIOS
)

target_link_libraries(GESAIOS PUBLIC GESACore)