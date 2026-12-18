cmake_minimum_required(VERSION 3.20)
project(ar_script LANGUAGES CXX)

# godot-cpp: غيّر GIT_TAG ليطابق إصدار Godot الأدنى المدعوم.
set(GODOTCPP_TARGET "template_debug" CACHE STRING "editor | template_debug | template_release")

include(FetchContent)
FetchContent_Declare(
    godot-cpp
    GIT_REPOSITORY https://github.com/godotengine/godot-cpp.git
    GIT_TAG        godot-4.4-stable
)
FetchContent_MakeAvailable(godot-cpp)

file(GLOB_RECURSE AR_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(ar_script SHARED ${AR_SOURCES})
target_include_directories(ar_script PRIVATE src)
target_link_libraries(ar_script PRIVATE godot-cpp)
target_compile_options(ar_script PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

if(WIN32)
    set(AR_PLATFORM "windows")
elseif(APPLE)
    set(AR_PLATFORM "macos")
else()
    set(AR_PLATFORM "linux")
endif()

set(AR_BIN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/addons/ar_script/bin)
set_target_properties(ar_script PROPERTIES
    PREFIX ""
    OUTPUT_NAME "ar_script.${AR_PLATFORM}.${GODOTCPP_TARGET}.x86_64"
    RUNTIME_OUTPUT_DIRECTORY         ${AR_BIN_DIR}
    RUNTIME_OUTPUT_DIRECTORY_DEBUG   ${AR_BIN_DIR}
    RUNTIME_OUTPUT_DIRECTORY_RELEASE ${AR_BIN_DIR}
    LIBRARY_OUTPUT_DIRECTORY         ${AR_BIN_DIR}
)
