cmake_minimum_required(VERSION 3.22)
project(ABDRU220 VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(ABDSHARED_BUILD_AUTOUPDATER OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_HARDWAREDRIVERS OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_BANKMANAGER OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_AUDIOCOMPARATOR OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_PLUGINWRAPPER ON CACHE BOOL "" FORCE)

if(DEFINED ENV{ABDSHARED_CODE_DIR} AND NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "$ENV{ABDSHARED_CODE_DIR}")
endif()
if(NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../ABDShared/Code")
endif()
set(ABDSHARED_CODE_DIR "${ABDSHARED_CODE_DIR}" CACHE PATH "Path to ABDShared Code directory")
get_filename_component(ABDSHARED_SOURCE_ROOT "${ABDSHARED_CODE_DIR}" DIRECTORY)
add_subdirectory("${ABDSHARED_CODE_DIR}" "${CMAKE_BINARY_DIR}/ABDShared_build")
set(U220_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
include("${U220_ROOT}/DspSources.cmake")

add_library(abdru220_engine STATIC ${ABDRU220_ADAPTER_SOURCES})
target_compile_definitions(abdru220_engine PRIVATE ABDRU220_HAS_WORKSPACE_SEEDER=1)
target_include_directories(abdru220_engine PUBLIC "${U220_ROOT}/Source" "${ABDSHARED_CODE_DIR}" "${ABDSHARED_SOURCE_ROOT}/SDKs/choc")
if(MSVC)
    target_compile_options(abdru220_engine PRIVATE /W4 /wd4324 /permissive- /Zc:__cplusplus /Zc:inline)
else()
    target_compile_options(abdru220_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()
target_link_libraries(abdru220_engine PUBLIC ABDShared::StructuredRompler ABDShared::SynthEngines ABDShared::SynthCore ABDShared::DspCore ABDShared::DspEffects ABDShared::DiagnosticProbe ABDShared::PluginWrapper)

abd_add_synth_plugin(
    TARGET ABDRU220
    OUTPUT_NAME "ABDRU220"
    ENGINE_LIB abdru220_engine
    WEBUI_DIST_DIR "${U220_ROOT}/WebUI/dist"
    WEBUI_SOURCE_DIR "${U220_ROOT}/WebUI"
    BUNDLE_IDENTIFIER "com.abdsynths.abdru220"
    BUNDLE_VERSION "0.1.0"
    VST3_TUID "414244535532323053594E5448303031"
    AU_MANUFACTURER_NAME "ABD Synths"
    AU_MANUFACTURER_CODE "ABDS"
    AU_SUBTYPE_CODE "U220"
)

if(WIN32 AND TARGET ABDRU220_Standalone AND EXISTS "${U220_ROOT}/Assets/icons/abdru220.rc")
    target_sources(ABDRU220_Standalone PRIVATE "${U220_ROOT}/Assets/icons/abdru220.rc")
endif()

set(U220_ROM_BANK_SIDECAR "${U220_ROOT}/Roland_U110_U220.abdbank")
if(EXISTS "${U220_ROM_BANK_SIDECAR}")
    foreach(_tgt IN ITEMS ABDRU220_Standalone ABDRU220_VST3 ABDRU220_CLAP)
        if(TARGET ${_tgt})
            add_custom_command(TARGET ${_tgt} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${_tgt}>/FactoryBanks/ABDRU220"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${U220_ROM_BANK_SIDECAR}" "$<TARGET_FILE_DIR:${_tgt}>/FactoryBanks/ABDRU220/Roland_U110_U220.abdbank"
                COMMENT "Staging Roland_U110_U220.abdbank sidecar seed next to ${_tgt}"
            )
        endif()
    endforeach()
endif()

add_executable(ABDRU220_DrySmoke "${U220_ROOT}/Tests/U220DrySmoke.cpp")
target_link_libraries(ABDRU220_DrySmoke PRIVATE abdru220_engine)
target_compile_definitions(ABDRU220_DrySmoke PRIVATE ABDRU220_TEST_BANK_PATH="${U220_ROM_BANK_SIDECAR}")
