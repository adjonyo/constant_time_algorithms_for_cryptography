get_filename_component(RELATIVE_CURRENT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} NAME)
message("Running CMAKE in directory: " ${RELATIVE_CURRENT_DIRECTORY})

cmake_minimum_required(${MINIMUM_VERSION})
project(${PROJECT_NAME})

# measurement harness shared by all the benchmarks
file(GLOB SOURCE_LIST *.c)
include_directories(${CMAKE_SOURCE_DIR})
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Werror")
add_library(benchmark_${RELATIVE_CURRENT_DIRECTORY} ${SOURCE_LIST})
