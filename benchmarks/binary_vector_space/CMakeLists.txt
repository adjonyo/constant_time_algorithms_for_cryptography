get_filename_component(RELATIVE_CURRENT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} NAME)
message("Running CMAKE in directory: " ${RELATIVE_CURRENT_DIRECTORY})

cmake_minimum_required(${MINIMUM_VERSION})
project(${PROJECT_NAME})

# the benchmarks call the library through the wrappers of the constant-time tests
file(GLOB SOURCE_LIST *.c ${CMAKE_SOURCE_DIR}/ct_tests/wrappers/ctw_${RELATIVE_CURRENT_DIRECTORY}.c)
file(GLOB HEADER_LIST *.h)

include_directories(${CMAKE_SOURCE_DIR})
include_directories(${CMAKE_SOURCE_DIR}/ct_tests/wrappers)
include_directories(${CMAKE_SOURCE_DIR}/benchmarks/common)

add_library(benchmark_${RELATIVE_CURRENT_DIRECTORY} ${SOURCE_LIST})
target_link_libraries(benchmark_${RELATIVE_CURRENT_DIRECTORY} benchmark_common)

install(FILES ${HEADER_LIST} DESTINATION include/${RELATIVE_CURRENT_DIRECTORY})
