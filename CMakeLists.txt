cmake_minimum_required(VERSION 3.20)
project(GESAEngineSolution)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(GESALibs/GESAMath)
add_subdirectory(GESALibs/GESACore)
add_subdirectory(GESALibs/GESAWindow)
add_subdirectory(GESALibs/GESAScene)
add_subdirectory(GESALibs/GESASerial)
add_subdirectory(GESALibs/GESAIOS)
add_subdirectory(GESALibs/GESAResource)
add_subdirectory(GESALibs/GESAGLFW)    

add_subdirectory(GESAEngine) 
add_subdirectory(GESAEditor)
