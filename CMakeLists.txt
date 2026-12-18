cmake_minimum_required(VERSION 3.20)

# CMake 3.30+ can populate FetchContent directly during configure.
# This avoids the legacy godot-cpp-populate sub-build (and its extra
# Visual Studio/Ninja project) that was failing in CI.
if(POLICY CMP0168)
    cmake_policy(SET CMP0168 NEW)
endif()

# لازم قبل project(): بيفعّل SHARED libs على Emscripten (الويب).
set(CMAKE_PROJECT_ar_script_INCLUDE ${CMAKE_CURRENT_SOURCE_DIR}/cmake/emscripten_shared.cmake)
project(ar_script LANGUAGES CXX)

# godot-cpp: غيّر GIT_TAG ليطابق إصدار Godot الأدنى المدعوم (وغيّر compatibility_minimum في .gdextension).
set(AR_GODOTCPP_TAG "godot-4.7-stable" CACHE STRING "godot-cpp tag/branch")

# أهداف البناء. godot-cpp بيعرّف الأهداف التلاتة في configure واحد، فبنبني اللي محتاجينه منهم مع بعض.
#   template_debug   → المحرر + نسخ debug (debug في .gdextension)
#   template_release → التصدير (release في .gdextension)
set(AR_TARGETS "template_debug;template_release" CACHE STRING "godot-cpp targets to build (template_debug;template_release;editor)")

include(FetchContent)
FetchContent_Declare(
    godot-cpp
    GIT_REPOSITORY https://github.com/godotengine/godot-cpp.git
    GIT_TAG        ${AR_GODOTCPP_TAG}
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
)
FetchContent_MakeAvailable(godot-cpp)

# ملاحظة مهمة: في godot-cpp 4.4 الـ alias `godot::cpp` دايمًا بيشاور على template_debug،
# فاستخدامه في بناء release كان بيربط الـ DLL بنسخة debug. لازم نربط `godot-cpp::<target>` صراحةً.

file(GLOB_RECURSE AR_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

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

set(AR_BIN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/addons/ar_script/bin)
set(AR_OUTPUTS "")

foreach(_t IN LISTS AR_TARGETS)
    if(NOT _t MATCHES "^(editor|template_debug|template_release)$")
        message(FATAL_ERROR "ar_script: هدف غير معروف '${_t}' في AR_TARGETS")
    endif()
    set(_link godot-cpp::${_t})
    if(NOT TARGET ${_link})
        message(FATAL_ERROR "ar_script: لم أجد ${_link} — تأكد من إصدار godot-cpp (${AR_GODOTCPP_TAG})")
    endif()

    set(_name ar_script.${_t})
    add_library(${_name} SHARED ${AR_SOURCES})
    target_include_directories(${_name} PRIVATE src)
    target_link_libraries(${_name} PRIVATE ${_link})
    target_compile_options(${_name} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

    # الـ arch بيجي من godot-cpp نفسه (x86_64 / arm64 / arm32 / x86_32 / wasm32).
    get_target_property(_arch ${_link} GODOTCPP_ARCH)
    if(NOT _arch)
        set(_arch ${CMAKE_SYSTEM_PROCESSOR})
    endif()

    # الاسم لازم يطابق ar_script.gdextension. بادئة lib مطلوبة على أندرويد (jniLibs/lib*.so)
    # وبنستخدمها في كل المنصات زي أمثلة godot-cpp الرسمية.
    # macOS: ملف dylib واحد (universal) من غير arch في الاسم، زي ما بيتوقع .gdextension.
    set(_out "ar_script.${AR_PLATFORM}.${_t}.${_arch}")
    if(AR_PLATFORM STREQUAL "macos")
        set(_out "ar_script.${AR_PLATFORM}.${_t}")
    endif()

    set_target_properties(${_name} PROPERTIES
        CXX_STANDARD 17
        CXX_EXTENSIONS OFF
        POSITION_INDEPENDENT_CODE ON
        PREFIX "lib"
        OUTPUT_NAME "${_out}"
        RUNTIME_OUTPUT_DIRECTORY         "$<1:${AR_BIN_DIR}>"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG   "$<1:${AR_BIN_DIR}>"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "$<1:${AR_BIN_DIR}>"
        LIBRARY_OUTPUT_DIRECTORY         "$<1:${AR_BIN_DIR}>"
        LIBRARY_OUTPUT_DIRECTORY_DEBUG   "$<1:${AR_BIN_DIR}>"
        LIBRARY_OUTPUT_DIRECTORY_RELEASE "$<1:${AR_BIN_DIR}>"
    )
    if(EMSCRIPTEN)
        set_target_properties(${_name} PROPERTIES SUFFIX ".wasm")
    elseif(APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
        set_target_properties(${_name} PROPERTIES SUFFIX ".dylib")
    endif()
    list(APPEND AR_OUTPUTS ${_name})
endforeach()

message(STATUS "ar_script: platform=${AR_PLATFORM} targets=${AR_TARGETS}")

# `cmake --build <dir> --target ar_script` يبني كل الأهداف المطلوبة.
add_custom_target(ar_script DEPENDS ${AR_OUTPUTS})

# اختبارات النواة النقية (التطبيع + lint) بدون godot: `ctest` بعد `-DAR_BUILD_TESTS=ON`
option(AR_BUILD_TESTS "Build pure-C++ core tests" OFF)
if(AR_BUILD_TESTS)
    enable_testing()
    add_executable(ar_core_test tests/ar_core_test.cpp src/ar_lint.cpp src/ar_transpiler.cpp src/ar_ast.cpp src/ar_bytecode.cpp src/ar_api_vm.cpp)
    target_compile_features(ar_core_test PRIVATE cxx_std_17)
    target_compile_options(ar_core_test PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    add_test(NAME ar_core COMMAND ar_core_test)
endif()
