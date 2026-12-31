cmake_minimum_required(VERSION 3.25)
project(DeviousMechanics VERSION 1.2.0.3 LANGUAGES CXX)
option(DM_EXPERIMENTAL_1_7_104 "Enable experimental DD menu support on Steam AE 1.7.104" OFF)

set(COMMONLIB "" CACHE PATH "CommonLibSSE-NG (alandtse) source")
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(COMMONLIB_PREBUILT OFF CACHE BOOL "" FORCE)
set(FETCHCONTENT_FULLY_DISCONNECTED ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
if(NOT EXISTS "${COMMONLIB}/CMakeLists.txt" OR NOT EXISTS "${FETCHCONTENT_SOURCE_DIR_HDE64}/src/hde/hde64.c")
    message(FATAL_ERROR "Set COMMONLIB and FETCHCONTENT_SOURCE_DIR_HDE64 to local SDK source roots")
endif()
# CommonLib records source locations in both its objects and inline headers.
# Remap diagnostics at compile time, including the SDK precompiled header.
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    cmake_path(NATIVE_PATH COMMONLIB NORMALIZE sdk_path)
    add_compile_options(
        "$<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:CXX>>:/experimental:deterministic>"
        "$<$<AND:$<CONFIG:Release>,$<COMPILE_LANGUAGE:CXX>>:/pathmap:${sdk_path}=CommonLibSSE-NG>")
endif()
add_subdirectory("${COMMONLIB}" commonlib)
include("${COMMONLIB}/cmake/CommonLibSSE.cmake")

set(plugin_sources native/plugin.cpp native/Settings.cpp native/IniConfig.cpp native/Serialization.cpp native/PapyrusAPI.cpp native/StruggleModule.cpp native/Equipment.cpp native/OrgasmModule.cpp native/HudBridge.cpp native/MenuPick.cpp)
add_commonlibsse_plugin(DeviousMechanics NAME "DeviousMechanics" AUTHOR "Devious Mechanics" VERSION ${PROJECT_VERSION} SOURCES ${plugin_sources})
target_compile_definitions(DeviousMechanics PRIVATE NOMINMAX DM_VERSION="${PROJECT_VERSION}")
if(DM_EXPERIMENTAL_1_7_104)
    set_property(SOURCE native/MenuPick.cpp APPEND PROPERTY COMPILE_DEFINITIONS DM_EXPERIMENTAL_1_7_104)
endif()

# Keep dependency tracking reliable on localized MSVC installations.
file(GLOB headers CONFIGURE_DEPENDS "native/*.h" "native/*.hpp" "native/*.inc" "native/*.inl")
set_property(SOURCE ${plugin_sources} APPEND PROPERTY OBJECT_DEPENDS "${headers}")
target_compile_options(DeviousMechanics PRIVATE "/FI${CMAKE_CURRENT_SOURCE_DIR}/native/pch.h")
