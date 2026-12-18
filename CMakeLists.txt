cmake_minimum_required(VERSION 3.20)

# Enable Emscripten shared-library support before the top-level project().
set(CMAKE_PROJECT_ar_script_INCLUDE
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/emscripten_shared.cmake"
)
project(ar_script LANGUAGES CXX)

include(FetchContent)

# godot-cpp currently has a stable 4.5 tag, but no godot-4.7-stable tag.
# A GDExtension built against an earlier minor API can run on later Godot 4.x
# minor versions, provided this project does not call APIs added after 4.5.
set(AR_GODOTCPP_TAG "godot-4.5-stable" CACHE STRING "godot-cpp tag")
set(AR_GODOTCPP_TARGET "template_debug" CACHE STRING
    "godot-cpp target: template_debug, template_release, or editor"
)
set_property(CACHE AR_GODOTCPP_TARGET PROPERTY STRINGS
    template_debug template_release editor
)

if(NOT AR_GODOTCPP_TARGET MATCHES "^(editor|template_debug|template_release)$")
    message(FATAL_ERROR
        "ar_script: invalid AR_GODOTCPP_TARGET='${AR_GODOTCPP_TARGET}'"
    )
endif()

# godot-cpp 4.5's CMake build exposes ONE library target named `godot-cpp`.
# Select its build flavor through GODOTCPP_TARGET; do not expect
# godot-cpp::template_debug / godot-cpp::template_release targets.
set(GODOTCPP_TARGET "${AR_GODOTCPP_TARGET}" CACHE STRING
    "godot-cpp build target" FORCE
)

FetchContent_Declare(
    godot-cpp
    GIT_REPOSITORY https://github.com/godotengine/godot-cpp.git
    GIT_TAG        ${AR_GODOTCPP_TAG}
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(godot-cpp)

if(NOT TARGET godot-cpp)
    message(FATAL_ERROR
        "ar_script: godot-cpp did not define the expected 'godot-cpp' target"
    )
endif()

file(GLOB_RECURSE AR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

if(WIN32)
    set(AR_PLATFORM "windows")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Android")
    set(AR_PLATFORM "android")
elseif(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(AR_PLATFORM "ios")
elseif(APPLE)
    set(AR_PLATFORM "macos")
elseif(EMSCRIPTEN)
    set(AR_PLATFORM "web")
else()
    set(AR_PLATFORM "linux")
endif()

set(AR_BIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/addons/ar_script/bin")
file(MAKE_DIRECTORY "${AR_BIN_DIR}")

set(_name "ar_script.${AR_GODOTCPP_TARGET}")
add_library(${_name} SHARED ${AR_SOURCES})
target_include_directories(${_name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(${_name} PRIVATE godot-cpp)
target_compile_features(${_name} PRIVATE cxx_std_17)
target_compile_options(${_name} PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)
set_target_properties(${_name} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

# Use godot-cpp's architecture metadata where available.
get_target_property(_arch godot-cpp GODOTCPP_ARCH)
if(NOT _arch)
    set(_arch "${CMAKE_SYSTEM_PROCESSOR}")
endif()

# Keep the filenames compatible with the addon's .gdextension manifest.
set(_out "ar_script.${AR_PLATFORM}.${AR_GODOTCPP_TARGET}.${_arch}")
if(AR_PLATFORM STREQUAL "macos")
    set(_out "ar_script.${AR_PLATFORM}.${AR_GODOTCPP_TARGET}")
endif()

set_target_properties(${_name} PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "${_out}"
    RUNTIME_OUTPUT_DIRECTORY "$<1:${AR_BIN_DIR}>"
    LIBRARY_OUTPUT_DIRECTORY "$<1:${AR_BIN_DIR}>"
    ARCHIVE_OUTPUT_DIRECTORY "$<1:${AR_BIN_DIR}>"
)

if(EMSCRIPTEN)
    set_target_properties(${_name} PROPERTIES SUFFIX ".wasm")
elseif(APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set_target_properties(${_name} PROPERTIES SUFFIX ".dylib")
endif()

message(STATUS
    "ar_script: platform=${AR_PLATFORM} godot-cpp=${AR_GODOTCPP_TAG} target=${AR_GODOTCPP_TARGET} arch=${_arch}"
)

add_custom_target(ar_script DEPENDS ${_name})

# Pure C++ tests do not require Godot or godot-cpp.
option(AR_BUILD_TESTS "Build pure-C++ core tests" OFF)
if(AR_BUILD_TESTS)
    enable_testing()
    add_executable(ar_core_test
        tests/ar_core_test.cpp
        src/ar_lint.cpp
        src/ar_transpiler.cpp
        src/ar_ast.cpp
        src/ar_bytecode.cpp
        src/ar_api_vm.cpp
    )
    target_compile_features(ar_core_test PRIVATE cxx_std_17)
    target_compile_options(ar_core_test PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
    )
    add_test(NAME ar_core COMMAND ar_core_test)
endif()
