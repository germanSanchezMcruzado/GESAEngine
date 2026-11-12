cmake_minimum_required(VERSION 3.20)
project(PROJECT_NAME)

add_subdirectory("ENGINE_PATH" engine_build)

add_executable(PROJECT_NAME
    src/main.cpp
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
