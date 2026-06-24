cmake_minimum_required(VERSION 3.22)

project(my_game C ASM)

# 1. Include the My32Blit_C SDK
include("${CMAKE_CURRENT_SOURCE_DIR}/../My32Blit_C/My32Blit_C.cmake")

# 2. Define the game executable
blit_executable(${PROJECT_NAME} 
    "game.c;syscalls.c" 
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)

# 3. Process assets
blit_assets_yaml(${PROJECT_NAME} "${CMAKE_CURRENT_SOURCE_DIR}/assets.yml")
