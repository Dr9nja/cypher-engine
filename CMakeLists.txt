cmake_minimum_required(VERSION 3.20)
project(cypher-engine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(ceng src/main.cpp)

if(APPLE OR UNIX)
	target_compile_options(ceng PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS ceng DESTINATION bin)
