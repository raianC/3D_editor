cmake_minimum_required(VERSION 3.14)
project(computer_science)

set(CMAKE_CXX_STANDARD 17)

if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE debug)
endif()

set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")


include_directories(include/)
include_directories(include/3D_model)

add_subdirectory(glfw-3.5.1)

# --- Bibliothèques du projet -------------------------------------------------
add_library(Face src/3D_model/Face.cpp)
add_library(Editor3D src/Editor3D.cpp)
add_library(Mesh src/3D_model/Mesh.cpp)
add_library(Scene src/Scene.cpp)
add_library(Vertex src/3D_model/Vertex.cpp)
add_library(HalfEdge src/3D_model/HalfEdge.cpp)
add_library(PlyLoader src/PLYLoader.cpp)
add_library(ObjLoader src/ObjLoader.cpp)
add_library(glad src/glad.c)
add_library(cam src/camera.cpp)
add_library(tool src/ToolBox.cpp)
add_library(algo src/Algorithms.cpp)
add_library(inspector src/Inspector.cpp)
find_package(OpenGL REQUIRED)

# --- Dépendances entre bibliothèques (CMake en déduit l'ordre de link) -------
target_link_libraries(Mesh PRIVATE Vertex Face HalfEdge)

target_link_libraries(algo PUBLIC Vertex HalfEdge Face)

target_link_libraries(tool PUBLIC algo Mesh Vertex HalfEdge Face)

target_link_libraries(cam PUBLIC glfw)

target_link_libraries(Scene PUBLIC
    glfw
    glad
    OpenGL::GL
    cam
    tool
    inspector
)

target_link_libraries(Editor3D PUBLIC Scene tool algo PlyLoader ObjLoader)

add_executable(main src/main.cpp)

target_link_libraries(main Editor3D Scene Mesh Face Vertex HalfEdge glad glfw cam PlyLoader ObjLoader tool algo inspector OpenGL::GL)
