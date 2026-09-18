cmake_minimum_required(VERSION 3.20)
project(GESAGLFW)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 CONFIG REQUIRED)

add_library( GESAGLFW STATIC
	src/internal/GLFWWindowProvider.cpp
	src/internal/GLFWInputProvider.cpp
	src/internal/GLFWManager.cpp
	src/interfaces/GESAGLFWInterface.cpp
)

target_include_directories( GESAGLFW PUBLIC
   ${CMAKE_CURRENT_SOURCE_DIR}/include/interfaces 
)

target_include_directories( GESAGLFW PRIVATE
   ${CMAKE_CURRENT_SOURCE_DIR}/include/internal 
)

target_link_libraries(GESAGLFW PUBLIC GESACore glfw)