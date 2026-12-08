cmake_minimum_required(VERSION 3.20)
project(GESASerial)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(nlohmann_json CONFIG REQUIRED)

add_library(GESASerial
    src/interface/JSONSerializer.cpp
    src/interface/Serial.cpp
)

add_library(GESASerial_EngineAccess INTERFACE)

target_include_directories(GESASerial PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include/interface
)

target_include_directories(GESASerial_EngineAccess INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_include_directories(GESASerial PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_link_libraries(GESASerial_EngineAccess INTERFACE GESASerial)

target_link_libraries(GESASerial PUBLIC GESACore)
target_link_libraries(GESASerial PRIVATE nlohmann_json::nlohmann_json)
