cmake_minimum_required(VERSION 3.22)
project(ABDRU220 VERSION 0.1.0 LANGUAGES C CXX)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(DEFINED ENV{ABDSHARED_CODE_DIR} AND NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "$ENV{ABDSHARED_CODE_DIR}")
endif()
if(NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../ABDShared/Code")
endif()
set(ABDSHARED_CODE_DIR "${ABDSHARED_CODE_DIR}" CACHE PATH "Path to ABDShared Code directory")

include("${ABDSHARED_CODE_DIR}/PluginWrapper/PluginWrapper.cmake")
abd_init_dry_project()
add_subdirectory("${ABDSHARED_CODE_DIR}" "${CMAKE_BINARY_DIR}/ABDShared_build")
include("${ABDSHARED_CODE_DIR}/PluginWrapper/SynthFactory.cmake")

set(U220_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
include("${U220_ROOT}/DspSources.cmake")

abd_declare_synth_engine(
    TARGET abdru220_engine
    ROOT_DIR "${U220_ROOT}"
    SOURCES ${ABDRU220_ADAPTER_SOURCES}
    COMPILE_DEFS ABDRU220_HAS_WORKSPACE_SEEDER=1
    LINK_LIBS ABDShared::StructuredRompler ABDShared::SynthEngines ABDShared::SynthCore ABDShared::DspCore ABDShared::DspEffects ABDShared::DiagnosticProbe ABDShared::PluginWrapper
)

abd_declare_synth_plugin_from_manifest(
    TARGET ABDRU220
    ROOT_DIR "${U220_ROOT}"
    ENGINE_LIB abdru220_engine
    VERSION "0.1.0"
)

set(U220_ROM_BANK_SIDECAR "${U220_ROOT}/../WORKING FOLDER/ABDSynths/ABDRU220/Banks/Factory/Roland_U110_U220.abdbank")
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

enable_testing()
add_test(NAME ABDRU220_DrySmoke COMMAND ABDRU220_DrySmoke)
abd_add_synth_tier1_gate(TARGET ABDRU220_Tier1Gate PLUGIN_TARGET ABDRU220 ENGINE_LIB abdru220_engine GOLDEN_FILE "${U220_ROOT}/Tests/fixtures/golden_audio.json")
