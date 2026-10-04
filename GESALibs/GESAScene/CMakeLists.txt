cmake_minimum_required(VERSION 3.20)
project(GESAScene)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library( GESAScene
	src/interface/Component.cpp
	src/interface/GameObject.cpp
	src/interface/Activable.cpp
)

target_include_directories( GESAScene PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/include/interface
)

target_include_directories( GESAScene PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_link_libraries(GESAScene PUBLIC GESACore)
