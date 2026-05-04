# CMake build for Ship Navigation Simulation

cmake_minimum_required(VERSION 3.10)
project(ShipSim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set the source and include directories
set(SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

include_directories(${INCLUDE_DIR})

# Find all source files
file(GLOB_RECURSE SOURCES "${SOURCE_DIR}/*.cpp")

# Add the executable
add_executable(ShipSim ${SOURCES})

# For Emscripten build to WASM
# To use, you would run cmake with the Emscripten toolchain file, e.g.:
# emcmake cmake .
# emmake make
if(CMAKE_TOOLCHAIN_FILE MATCHES "emscripten")
    set(CMAKE_EXECUTABLE_SUFFIX ".html")
    # Options for Emscripten compilation
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -s WASM=1 -s USE_SDL=2")
    target_link_options(ShipSim PUBLIC
        "SHELL:-s WASM=1"
        "SHELL:-s EXPORTED_FUNCTIONS=['_init_simulation','_update_simulation','_get_ship','_get_obstacles','_get_obstacle_count','_get_path','_get_path_count','_set_destination']"
        "SHELL:-s EXPORTED_RUNTIME_METHODS=['ccall','cwrap','HEAPF32']"
        "SHELL:-s ALLOW_MEMORY_GROWTH=1"
    )
endif()
