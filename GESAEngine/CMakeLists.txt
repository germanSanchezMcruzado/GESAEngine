cmake_minimum_required(VERSION 3.20)
project(GESAEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(GESAEngine STATIC
    src/internal/Engine.cpp
    src/internal/EngineConfigurator.cpp
    src/interface/GESA.cpp
)

target_include_directories(GESAEngine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include/interface
)

target_include_directories(GESAEngine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

if(WIN32)
    add_definitions(-DNOMINMAX)
endif()

target_link_libraries(GESAEngine PUBLIC
    GESACore
    GESAMath
    GESAWindow
    GESAScene
    GESASerial
    GESAIOS
    GESAResource
    GESAGLFW
)

target_link_libraries(GESAEngine PRIVATE
    GESAWindow_EngineAccess
    GESAIOS_EngineAccess
    GESAResource_EngineAccess
    GESAGLFW_EngineAccess
    GESAScene_EngineAccess
    GESASerial_EngineAccess
)
