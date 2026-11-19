cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(GESAEditor)

find_package(imgui CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

file(GLOB_RECURSE EDITOR_SOURCES "src/*.cpp")
file(GLOB_RECURSE EDITOR_C_SOURCES "src/*.c")
file(GLOB_RECURSE THIRD_SOURCES "third_party/*.cpp")
file(GLOB_RECURSE THIRD_C_SOURCES "third_party/*.c")

add_executable(GESAEditor
	${EDITOR_SOURCES}
	${EDITOR_C_SOURCES}
	${THIRD_C_SOURCES}
	${THIRD_SOURCES}
)

target_include_directories(GESAEditor PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

if(WIN32)
    add_definitions(-DNOMINMAX)
endif()

target_link_libraries(GESAEditor PRIVATE
	GESAEngine
	GESAIOS
	GESAWindow
	GESAResource
	GESAGLFW
	GESAScene
	GESASerial
	imgui::imgui
	glfw
	OpenGL::GL
)

# Copy resources to output directory
add_custom_command(TARGET GESAEditor POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory
	${CMAKE_CURRENT_SOURCE_DIR}/resources
	$<TARGET_FILE_DIR:GESAEditor>/resources
)
