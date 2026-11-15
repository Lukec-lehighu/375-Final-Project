cmake_minimum_required(VERSION 3.28)

PROJECT (scribble LANGUAGES CXX)

add_compile_options(-O3)
file( GLOB SOURCES "*.cpp")

add_executable( main ${SOURCES} )