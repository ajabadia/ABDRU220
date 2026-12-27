cmake_minimum_required(VERSION 3.22)
project(ABDRU220_Headless VERSION 0.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

if(NOT ABDSHARED_CODE_DIR AND DEFINED ENV{ABDSHARED_CODE_DIR})
    set(ABDSHARED_CODE_DIR "$ENV{ABDSHARED_CODE_DIR}")
endif()
if(NOT ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "${CMAKE_CURRENT_LIST_DIR}/../ABDShared/Code")
endif()
set(ABDSHARED_BUILD_SYNTHCORE_TESTS OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_SYNTHENGINES_TESTS OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_DSPCORE_TESTS OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_DSPEFFECTS_TESTS OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_HARDWAREDRIVERS OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_HARDWAREMIDIDETECT OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_BANKMANAGER OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_PLUGINWRAPPER OFF CACHE BOOL "" FORCE)

add_subdirectory("${ABDSHARED_CODE_DIR}" "${CMAKE_BINARY_DIR}/ABDShared_build")
include("${CMAKE_CURRENT_LIST_DIR}/DspSources.cmake")

add_executable(ABDRU220_DrySmoke
    Tests/U220DrySmoke.cpp
    ${ABDRU220_ADAPTER_SOURCES}
)
target_include_directories(ABDRU220_DrySmoke PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/Source"
    "${ABDSHARED_CODE_DIR}"
    "${ABDSHARED_CODE_DIR}/../SDKs/choc"
)
target_compile_definitions(ABDRU220_DrySmoke PRIVATE
    ABDRU220_TEST_BANK_PATH="${CMAKE_CURRENT_LIST_DIR}/../WORKING FOLDER/ABDSynths/ABDRU220/Banks/Factory/Roland_U110_U220.abdbank"
)
target_link_libraries(ABDRU220_DrySmoke PRIVATE
    ABDShared::StructuredRompler
    ABDShared::SynthEngines
    ABDShared::SynthCore
    ABDShared::DspCore
    ABDShared::DspEffects
    ABDShared::DiagnosticProbe
    ABDShared::Testing
)
add_test(NAME ABDRU220_DrySmoke COMMAND ABDRU220_DrySmoke)

add_executable(ABDRU220_PluginAdapterTests
    Tests/U220PluginAdapterTests.cpp
    ${ABDRU220_ADAPTER_SOURCES}
)
target_include_directories(ABDRU220_PluginAdapterTests PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/Source"
    "${ABDSHARED_CODE_DIR}"
    "${ABDSHARED_CODE_DIR}/../SDKs/choc"
)
target_compile_definitions(ABDRU220_PluginAdapterTests PRIVATE
    ABDRU220_TEST_BANK_PATH="${CMAKE_CURRENT_LIST_DIR}/../WORKING FOLDER/ABDSynths/ABDRU220/Banks/Factory/Roland_U110_U220.abdbank"
)
target_link_libraries(ABDRU220_PluginAdapterTests PRIVATE
    ABDShared::StructuredRompler
    ABDShared::SynthEngines
    ABDShared::SynthCore
    ABDShared::DspCore
    ABDShared::DspEffects
    ABDShared::DiagnosticProbe
    ABDShared::Testing
)
add_test(NAME ABDRU220_PluginAdapterTests COMMAND ABDRU220_PluginAdapterTests)
