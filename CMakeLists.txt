cmake_minimum_required(VERSION 3.20)
project(cypher-engine VERSION 0.5.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

option(CENG_CI_BUILD "Skip workflow-only functionality" OFF)
set(
    CENG_RELEASE_CHANNEL
    "alpha"
    CACHE STRING
    "Update channel: nightly, alpha, beta, rc, or stable"
)

include(FetchContent)

# Dependencies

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

FetchContent_MakeAvailable(nlohmann_json)

cmake_policy(PUSH)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(
    lua
    URL https://www.lua.org/ftp/lua-5.4.9.tar.gz
    URL_HASH SHA256=2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6
)
FetchContent_MakeAvailable(lua)
cmake_policy(POP)

file(GLOB LUA_SOURCES "${lua_SOURCE_DIR}/src/*.c")
list(FILTER LUA_SOURCES EXCLUDE REGEX "/(lua|luac)\\.c$")

add_library(ceng-lua STATIC ${LUA_SOURCES})
target_include_directories(ceng-lua PUBLIC "${lua_SOURCE_DIR}/src")
if(UNIX)
    target_link_libraries(ceng-lua PUBLIC m)
endif()

add_library(ceng-ui-script STATIC src/ui/ceng-ui-script.c)
target_compile_features(ceng-ui-script PUBLIC c_std_11)
target_include_directories(ceng-ui-script PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ui"
)
target_link_libraries(ceng-ui-script PRIVATE ceng-lua)

# UI libraries

find_package(EXPAT QUIET)
if(NOT EXPAT_FOUND)
    set(EXPAT_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
    set(EXPAT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(EXPAT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(EXPAT_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(EXPAT_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        expat
        GIT_REPOSITORY https://github.com/libexpat/libexpat.git
        GIT_TAG R_2_6_4
        GIT_SHALLOW TRUE
        SOURCE_SUBDIR expat
    )
    FetchContent_MakeAvailable(expat)
    add_library(EXPAT::EXPAT ALIAS expat)
endif()

add_library(ceng-ui STATIC
    src/ui/ceng-ui.c
    src/ui/ceng-ui-xml.c
    src/ui/ceng-ui-style.c
    src/ui/ceng-ui-project.c
)
target_compile_features(ceng-ui PUBLIC c_std_11)
target_link_libraries(ceng-ui PUBLIC EXPAT::EXPAT)
target_include_directories(ceng-ui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ui
)
target_link_libraries(ceng-ui-script PUBLIC ceng-ui)

add_executable(ceng-ui-xml-test EXCLUDE_FROM_ALL tests/ui-xml-test.c)
target_link_libraries(ceng-ui-xml-test PRIVATE ceng-ui)

add_executable(ceng-ui-style-test EXCLUDE_FROM_ALL tests/ui-style-test.c)
target_link_libraries(ceng-ui-style-test PRIVATE ceng-ui)

add_executable(ceng-lua-script-test EXCLUDE_FROM_ALL tests/lua-script-test.c)
target_link_libraries(ceng-lua-script-test PRIVATE ceng-ui-script)

if(NOT CENG_CI_BUILD)
    add_library(ceng-sdl3-ui STATIC src/ui/ceng-sdl3-ui.c)
    target_link_libraries(ceng-sdl3-ui PUBLIC
        ceng-ui
        SDL3::SDL3-static
    )

    add_executable(ceng-ui-runner src/ui/ceng-ui-runner.c)
    target_link_libraries(ceng-ui-runner PRIVATE ceng-sdl3-ui ceng-ui-script)

    add_executable(ceng-ui-test EXCLUDE_FROM_ALL tests/main.c)
    target_link_libraries(ceng-ui-test PRIVATE ceng-sdl3-ui ceng-ui-script)
    configure_file(tests/ui.xml tests/ui.xml COPYONLY)
    configure_file(tests/ui.css tests/ui.css COPYONLY)
endif()

set(CENG_SOURCES
    src/main.cpp
    src/cli/CLI.cpp
    src/cli/Updater.cpp
    src/core/ReadFile.cpp
    src/core/CyphPackage.cpp
    src/core/ExecutablePath.cpp
)

add_custom_target(ceng-templates
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/templates/basic"
        "$<TARGET_FILE_DIR:ceng>/templates/basic"
    VERBATIM
)

if(NOT CENG_CI_BUILD)
    list(APPEND CENG_SOURCES src/studio/Studio.cpp)
endif()

# CLI executable

add_executable(ceng ${CENG_SOURCES})

add_dependencies(ceng ceng-templates)
if(NOT CENG_CI_BUILD)
    add_dependencies(ceng ceng-ui-runner)
endif()

target_compile_definitions(ceng PRIVATE
    CENG_VERSION="${PROJECT_VERSION}"
    CENG_RELEASE_CHANNEL="${CENG_RELEASE_CHANNEL}"
)

if(CENG_CI_BUILD)
    target_compile_definitions(ceng PRIVATE CENG_CI_BUILD=1)
else()
    target_link_libraries(ceng PRIVATE
        SDL3::SDL3-static
        CURL::libcurl
    )
endif()

target_link_libraries(ceng PRIVATE
    nlohmann_json::nlohmann_json
)

target_include_directories(ceng PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(ceng PRIVATE /W4)
else()
    target_compile_options(ceng PRIVATE -Wall -Wextra -Wpedantic)
endif()

# macOS application bundle

if(APPLE AND NOT CENG_CI_BUILD)
    add_executable(ceng-app MACOSX_BUNDLE ${CENG_SOURCES})

    set_target_properties(ceng-app PROPERTIES
        OUTPUT_NAME "Cypher Studio"
        MACOSX_BUNDLE_BUNDLE_NAME "Cypher Studio"
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.cypherhub.cypher-engine"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
		MACOSX_BUNDLE_ICON_FILE "ceng.icns"
    )

	target_sources(ceng-app PRIVATE
    	"${CMAKE_CURRENT_SOURCE_DIR}/branding/ceng.icns"
	)

	set_source_files_properties(
		"${CMAKE_CURRENT_SOURCE_DIR}/branding/ceng.icns"
		PROPERTIES
			MACOSX_PACKAGE_LOCATION Resources
	)

    target_compile_definitions(ceng-app PRIVATE
        CENG_APP_BUNDLE=1
        CENG_VERSION="${PROJECT_VERSION}"
        CENG_RELEASE_CHANNEL="${CENG_RELEASE_CHANNEL}"
    )

    target_link_libraries(ceng-app PRIVATE
        SDL3::SDL3-static
        CURL::libcurl
        nlohmann_json::nlohmann_json
    )

    target_include_directories(ceng-app PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    if(MSVC)
        target_compile_options(ceng-app PRIVATE /W4)
    else()
        target_compile_options(ceng-app PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

# Installation

if(APPLE AND NOT CENG_CI_BUILD)
    install(TARGETS ceng-app
        BUNDLE DESTINATION .
    )

    install(DIRECTORY templates/basic
        DESTINATION "Cypher Studio.app/Contents/MacOS/templates"
    )      
	
    install(TARGETS ceng ceng-ui-runner
        RUNTIME DESTINATION "Cypher Studio.app/Contents/MacOS"
    )

    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_PACKAGE_NAME "Cypher Studio")
    set(CPACK_PACKAGE_VENDOR "Dr9nja")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_FILE_NAME "Cypher-Studio-${PROJECT_VERSION}")
    set(CPACK_DMG_VOLUME_NAME "Cypher Studio")
    set(CPACK_DMG_DISABLE_APPLICATIONS_SYMLINK OFF)

    # Visual polish hooks
    set(CPACK_DMG_BACKGROUND_IMAGE "${CMAKE_CURRENT_SOURCE_DIR}/branding/packaging/macOS/dmg-bg.tiff")
    set(CPACK_DMG_DS_STORE_SETUP_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/branding/packaging/macOS/setup_dmg.applescript")
    set(CPACK_PACKAGE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/branding/ceng.icns")

    include(CPack)
else()
    install(TARGETS ceng
        RUNTIME DESTINATION bin
    )
    if(NOT CENG_CI_BUILD)
        install(TARGETS ceng-ui-runner
            RUNTIME DESTINATION bin
        )
    endif()
    install(DIRECTORY templates/basic DESTINATION bin/templates)
endif()
