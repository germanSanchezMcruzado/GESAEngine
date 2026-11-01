cmake_minimum_required(VERSION 3.20)
project(GESAMath)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glm CONFIG REQUIRED)

add_library(GESAMath STATIC
    src/test.cpp
)

target_include_directories(GESAMath PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include/interface
)

target_include_directories(GESAMath PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

option(ZERO_TO_ONE_DEPTH_PROJECTION "Use Vulkan-style [0,1] depth range instead of OpenGL-style [-1,1]" ON)

if(ZERO_TO_ONE_DEPTH_PROJECTION)
    target_compile_definitions(GESAMath PUBLIC ZERO_TO_ONE_DEPTH_PROJECTION)
endif()

target_link_libraries(GESAMath PUBLIC glm::glm)
# Header-only dependency on GESACore for InputVec2.h conversion support
target_include_directories(GESAMath PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/../GESACore/include
)
