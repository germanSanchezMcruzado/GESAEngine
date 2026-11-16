cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(PROJECT_NAME)

add_subdirectory("ENGINE_PATH" engine_build)

file(GLOB_RECURSE CPP_SOURCE_FILES "${CMAKE_SOURCE_DIR}/*.cpp")
list(FILTER CPP_SOURCE_FILES EXCLUDE REGEX ".*/out/.*")

add_executable(PROJECT_NAME
    src/main.cpp
    ${CPP_SOURCE_FILES}
)

target_include_directories(PROJECT_NAME PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(PROJECT_NAME PRIVATE
    GESAEngine
)

add_custom_command(TARGET PROJECT_NAME POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/data
        $<TARGET_FILE_DIR:PROJECT_NAME>/data
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_CURRENT_SOURCE_DIR}/engineConfig.json
        $<TARGET_FILE_DIR:PROJECT_NAME>/engineConfig.json
)
