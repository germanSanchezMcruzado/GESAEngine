cmake_minimum_required(VERSION 3.20)

project(GESAWindow)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(GESAWindow 
	src/main.cpp
)

add_library(GESAWindow_EngineAccess INTERFACE)

target_include_directories(GESAWindow PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/include/interface
)

target_include_directories(GESAWindow PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_include_directories(GESAWindow_EngineAccess INTERFACE
	${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_link_libraries(GESAWindow_EngineAccess INTERFACE GESAWindow)

target_link_libraries(GESAWindow PUBLIC GESACore)

target_link_libraries(GESAWindow PRIVATE GESACore)