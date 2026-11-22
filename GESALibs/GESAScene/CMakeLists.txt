cmake_minimum_required(VERSION 3.20)
project(GESAScene)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(nlohmann_json CONFIG REQUIRED)

add_library( GESAScene
	src/interface/Component.cpp
	src/interface/GameObject.cpp
	src/interface/Transform.cpp
	src/interface/Activable.cpp
	src/interface/Scenes.cpp
	src/interface/Scene.cpp
	src/internal/SceneManager.cpp
	src/internal/SceneSerializer.cpp
	src/internal/SceneRegistry.cpp
 )

add_library( GESAScene_EngineAccess INTERFACE)

target_include_directories( GESAScene PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/include/interface
)

target_include_directories(GESAScene_EngineAccess INTERFACE
	${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_include_directories(GESAScene PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/include/internal
)

target_link_libraries(GESAScene_EngineAccess INTERFACE GESAScene)

target_link_libraries(GESAScene PRIVATE GESASerial)

target_link_libraries(GESAScene PRIVATE nlohmann_json::nlohmann_json)

target_link_libraries(GESAScene PUBLIC GESACore GESAIOS GESAMath)
