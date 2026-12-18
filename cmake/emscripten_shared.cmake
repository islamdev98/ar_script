# Emscripten مش بيدعم SHARED libs في CMake افتراضيًا. نفس حيلة godot-cpp (cmake/emsdkHack.cmake)،
# بتتحمّل بعد toolchain وقبل أول target عن طريق CMAKE_PROJECT_ar_script_INCLUDE.
if(EMSCRIPTEN)
    set_property(GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS TRUE)
    set(CMAKE_SHARED_LIBRARY_CREATE_C_FLAGS "-sSIDE_MODULE=1")
    set(CMAKE_SHARED_LIBRARY_CREATE_CXX_FLAGS "-sSIDE_MODULE=1")
    set(CMAKE_SHARED_LIBRARY_SUFFIX)
    set(CMAKE_STRIP FALSE)
    set(CMAKE_SYSTEM_PROCESSOR "wasm32")
endif()
