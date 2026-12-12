cmake_minimum_required(VERSION 3.20)
project(cypher-engine VERSION 0.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)

# dependencies

FetchContent_Declare(
	nlohmann_json
	GIT_REPOSITORY https://github.com/nlohmann/json.git
	GIT_TAG v3.11.1
	GIT_SHALLOW TRUE
)

# final fetch

FetchContent_MakeAvailable(nlohmann_json)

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
