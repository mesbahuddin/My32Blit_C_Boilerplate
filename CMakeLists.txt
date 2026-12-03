cmake_minimum_required(VERSION 3.22)

project(my_game C ASM)

# 1. Include the Atlas OS / 32Blit C SDK v2.2
if(NOT DEFINED BLIT_SDK_DIR)
    get_filename_component(BLIT_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../My32Blit_AtlasOs/kernel/src" ABSOLUTE)
endif()
if(NOT DEFINED TOOLS_DIR)
    get_filename_component(TOOLS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../My32Blit_C_Tools" ABSOLUTE)
endif()
include("${BLIT_SDK_DIR}/My32Blit_C.cmake")

# 2. Define the game executable
blit_executable(${PROJECT_NAME} 
    "game.c;syscalls.c" 
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)

blit_track_allocations(${PROJECT_NAME})

# 3. Process assets
blit_assets_yaml(${PROJECT_NAME} "${CMAKE_CURRENT_SOURCE_DIR}/assets.yml")

option(BLIT_BUILD_P1_DIAGNOSTIC "Build standalone memory/startup hardware checks" OFF)
if(BLIT_BUILD_P1_DIAGNOSTIC)
    blit_executable(p1_memory "diagnostics/p1_memory.c;syscalls.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/diagnostics/metadata.yml")
endif()

option(BLIT_BUILD_P4_DIAGNOSTIC "Build standalone save/API/output hardware checks" OFF)
if(BLIT_BUILD_P4_DIAGNOSTIC)
    foreach(variant IN ITEMS a b)
        blit_executable(p4_${variant} "diagnostics/p4_contract.c;syscalls.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/diagnostics/p4_${variant}.yml")
        if(variant STREQUAL "a")
            set(p4_number 1)
        else()
            set(p4_number 2)
        endif()
        target_compile_definitions(p4_${variant} PRIVATE BLIT_P4_ID="p4_contract_${variant}" BLIT_P4_NUMBER=${p4_number})
    endforeach()
endif()
