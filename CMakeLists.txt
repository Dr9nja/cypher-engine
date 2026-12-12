cmake_minimum_required(VERSION 3.20)
project(cypher-engine VERSION 0.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# dependencies

find_package(nlohmann_json 3.11 REQUIRED)

# ------------

add_executable(ceng 
	src/main.cpp
	src/ReadFile.cpp
	src/CyphPackage.cpp
)

# dependencies usage

target_link_libraries(ceng PRIVATE nlohmann_json::nlohmann_json)

# ------------------

if(MSVC)
	target_compile_options(ceng PRIVATE /W4)
else()
	target_compile_options(ceng PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_include_directories(ceng PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/include
)

install(TARGETS ceng DESTINATION bin)
