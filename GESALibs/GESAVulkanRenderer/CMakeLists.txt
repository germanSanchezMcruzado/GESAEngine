cmake_minimum_required(VERSION 3.20)
project(GESAVulkanRenderer)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)

find_package(glfw3 CONFIG REQUIRED)

add_executable(GESAVulkanRenderer src/main.cpp)

target_link_libraries(GESAVulkanRenderer PRIVATE
    Vulkan::Vulkan
    glfw
)

target_include_directories(GESAVulkanRenderer PRIVATE
    ${Vulkan_INCLUDE_DIRS}
)