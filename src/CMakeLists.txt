# To build from the main dir:
# - Create a `build/` dir if there isn't one already
# - Run: `cd build/ && cmake ..`
# - To rebuild, you can do so from the main dir: `cmake --build build/`
#
# Then, to run:
# - `cd build/ ; make && ./eoq`

############
# Preamble #
############

cmake_minimum_required(VERSION 3.13)
project(eoq VERSION 0.1.0)

#################
# Project setup #
#################

# Compiler settings
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED True)
set(CMAKE_C_FLAGS "-Wall -Wextra -Werror -pedantic-errors")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -g3 -Og")
set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -O3 -DNDEBUG")

set(CMAKE_BUILD_TYPE Debug)
#set(CMAKE_BUILD_TYPE Release)

################
# Dependencies #
################

# TODO: GTK stuff here

################
# Main targets #
################

# This program is organized as a number of modules.
#
# Each module is defined as a CMake "object library".
#
# Modules that are dependencies of multiple modules are in a "common" directory.
set(COMMON_DIR "${PROJECT_SOURCE_DIR}/common")

add_library(FILE_HANDLING OBJECT)
set(FILE_HANDLING_DIR "${COMMON_DIR}/file_handling")
target_sources(FILE_HANDLING PRIVATE "${FILE_HANDLING_DIR}/file_handling.c")
target_include_directories(FILE_HANDLING PUBLIC "${FILE_HANDLING_DIR}")

add_library(CORNEA OBJECT)
set(CORNEA_DIR "${PROJECT_SOURCE_DIR}/cornea")
target_sources(CORNEA PRIVATE "${CORNEA_DIR}/cornea.c")
target_include_directories(CORNEA PUBLIC "${CORNEA_DIR}")
target_link_libraries(CORNEA PRIVATE FILE_HANDLING)

add_library(RETINA OBJECT)
set(RETINA_DIR "${PROJECT_SOURCE_DIR}/retina")
target_sources(RETINA PRIVATE "${RETINA_DIR}/retina.c")
target_include_directories(RETINA PUBLIC "${RETINA_DIR}")
target_link_libraries(RETINA PRIVATE FILE_HANDLING)

# Main executable
add_executable("${PROJECT_NAME}")
target_sources(
    "${PROJECT_NAME}" PRIVATE
    "${PROJECT_SOURCE_DIR}/main.c"
)
target_link_libraries(
    "${PROJECT_NAME}" PRIVATE
    FILE_HANDLING
    CORNEA
    RETINA
)
