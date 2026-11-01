cmake_minimum_required(VERSION 3.20)
project(GESATestApp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(GESATestApp
    src/main.cpp
    src/components/TestComponent1.cpp
    include/tests/SceneTests.h
)

if(MSVC)
    target_link_options(GESATestApp PRIVATE /WHOLEARCHIVE:GESAGLFW)
else()
    target_link_libraries(GESATestApp PRIVATE -Wl,--whole-archive GESAGLFW -Wl,--no-whole-archive)
endif()


target_include_directories(GESATestApp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(GESATestApp PRIVATE
    GESAEngine
)

add_custom_command(TARGET GESATestApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${CMAKE_CURRENT_SOURCE_DIR}/config.json
    $<TARGET_FILE_DIR:GESATestApp>/config.json
)

add_custom_command(TARGET GESATestApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
    ${CMAKE_CURRENT_SOURCE_DIR}/data
    $<TARGET_FILE_DIR:GESATestApp>/data
)   