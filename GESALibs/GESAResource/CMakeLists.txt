cmake_minimum_required(VERSION 3.20)
project(GESAResource)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(nlohmann_json CONFIG REQUIRED)

add_library(GESAResource
    include/resources/ResourceRef.h 
    src/internal/ResourceManager.cpp
    src/internal/ResourceRegistry.cpp
    src/interface/Resources.cpp
    src/resources/Resource.cpp
    src/resources/JSON.cpp
    src/loaders/JSONLoader.cpp
)

target_link_options(GESAResource INTERFACE "/WHOLEARCHIVE:$<TARGET_FILE:GESAResource>")

add_library(GESAResource_EngineAccess INTERFACE)

target_include_directories(GESAResource_EngineAccess INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_include_directories(GESAResource PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include/interface
    ${CMAKE_CURRENT_SOURCE_DIR}/include/resources
    ${CMAKE_CURRENT_SOURCE_DIR}/include/loaders
)

target_include_directories(GESAResource PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_link_libraries(GESAResource PRIVATE nlohmann_json::nlohmann_json)

target_link_libraries(GESAResource_EngineAccess INTERFACE
    GESAResource
)

target_link_libraries(GESAResource PUBLIC GESACore GESAIOS)