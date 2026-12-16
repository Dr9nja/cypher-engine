cmake_minimum_required(VERSION 3.20)
project(cypher-engine VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

option(CENG_CI_BUILD "Skip workflow-only functionality" OFF)
set(CENG_RELEASE_CHANNEL "stable" CACHE STRING "Update channel: nightly, alpha, beta, rc, or stable")

include(FetchContent)

# dependencies

FetchContent_Declare(
	nlohmann_json
	GIT_REPOSITORY https://github.com/nlohmann/json.git
	GIT_TAG v3.11.1
	GIT_SHALLOW TRUE
)

if(NOT CENG_CI_BUILD)
	set(SDL_SHARED OFF CACHE BOOL "Build SDL3 as a shared library" FORCE)
	set(SDL_STATIC ON CACHE BOOL "Build SDL3 as a static library" FORCE)

	FetchContent_Declare(
		SDL3
		GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
		GIT_TAG release-3.2.0
		GIT_SHALLOW TRUE
	)
	FetchContent_MakeAvailable(SDL3)

	find_package(CURL QUIET)

	if(NOT CURL_FOUND)
		FetchContent_Declare(
			curl
			GIT_REPOSITORY https://github.com/curl/curl.git
			GIT_TAG curl-8_11_1
			GIT_SHALLOW TRUE
		)

		set(BUILD_CURL_EXE OFF CACHE BOOL "" FORCE)
		set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
		set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
		set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
		set(CURL_USE_SCHANNEL ON CACHE BOOL "" FORCE)

		FetchContent_MakeAvailable(curl)
	endif()
endif()

# final fetch

FetchContent_MakeAvailable(nlohmann_json)

# ------------

add_executable(ceng 
	src/main.cpp
	src/CLI.cpp
	src/ReadFile.cpp
	src/CyphPackage.cpp
	src/Updater.cpp
)

# dependencies usage

target_compile_definitions(ceng PRIVATE
	CENG_VERSION="${PROJECT_VERSION}"
	CENG_RELEASE_CHANNEL="${CENG_RELEASE_CHANNEL}"
)

if(NOT CENG_CI_BUILD)
    target_link_libraries(ceng PRIVATE
		SDL3::SDL3-static
		CURL::libcurl
	)
else()
    target_compile_definitions(ceng PRIVATE CENG_CI_BUILD=1)
endif()

target_link_libraries(ceng PRIVATE 
		nlohmann_json::nlohmann_json
		)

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
