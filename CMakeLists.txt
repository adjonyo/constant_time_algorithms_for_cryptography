get_filename_component(RELATIVE_CURRENT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} NAME)
message("Running CMAKE in directory: " ${RELATIVE_CURRENT_DIRECTORY})

cmake_minimum_required(VERSION 3.7)
set(PROJECT_NAME constant_time_algorithms_for_cryptography)
set(MINIMUM_VERSION VERSION 3.7)
project(${PROJECT_NAME})

# GENERATE testall.c FILE
# -----------------------

# TODO

# -----------------------

enable_testing()

message(STATUS "BUILDING IN ${CMAKE_BUILD_TYPE} MODE")
message(STATUS "COMPILATION FLAGS: ${CMAKE_C_FLAGS}")

# INCLUDE SUBDIRECTORIES
# ----------------------

set(SRC_DIRECTORY_NAME src)
set(TESTS_DIRECTORY_NAME tests)
set(EXAMPLES_DIRECTORY_NAME examples)
set(BENCHMARKS_DIRECTORY_NAME benchmarks)
set(MAIN_DIRECTORY_NAME main)

file(GLOB SRC_DIRECTORY_LIST ${SRC_DIRECTORY_NAME}/* )
file(GLOB TESTS_DIRECTORY_LIST  ${TESTS_DIRECTORY_NAME}/*)
file(GLOB EXAMPLES_DIRECTORY_LIST  ${EXAMPLES_DIRECTORY_NAME}/*)
file(GLOB BENCHMARKS_DIRECTORY_LIST  ${BENCHMARKS_DIRECTORY_NAME}/*)
#file(GLOB MAIN_DIRECTORY_LIST ${MAIN_DIRECTORY_NAME}/*)

message( STATUS "Adding the following directories to the project: ")
FOREACH(DIR ${SRC_DIRECTORY_LIST})
    add_subdirectory(${DIR})
ENDFOREACH()

FOREACH(DIR ${TESTS_DIRECTORY_LIST})
    add_subdirectory(${DIR})
ENDFOREACH()

FOREACH(DIR ${EXAMPLES_DIRECTORY_LIST})
    add_subdirectory(${DIR})
ENDFOREACH()

# benchmarks/ also contains scripts, results and documents: only the folders with a CMakeLists.txt are modules
FOREACH(DIR ${BENCHMARKS_DIRECTORY_LIST})
    IF (EXISTS ${DIR}/CMakeLists.txt)
        add_subdirectory(${DIR})
    ENDIF ()
ENDFOREACH()

add_subdirectory(${MAIN_DIRECTORY_NAME})
#FOREACH(DIR ${MAIN_DIRECTORY_LIST})
#    add_subdirectory(${DIR})
#ENDFOREACH()

message("Back to main cmake:")

# ADD TARGET TO LIBRARY
# ---------------------

message( STATUS "Adding the following targets to the project: ")
set(TARGET_LIST "" main/main.c main/constants.h)

FOREACH(DIR ${SRC_DIRECTORY_LIST})
    get_filename_component(RELATIVE_DIR ${DIR} NAME)
    message("    " ${RELATIVE_DIR} )
    list(APPEND TARGET_LIST "$<TARGET_OBJECTS:${RELATIVE_DIR}>")
ENDFOREACH()

message("Targets list:" ${TARGET_LIST})
add_library(${PROJECT_NAME} STATIC ${TARGET_LIST})

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME ${PROJECT_NAME})

install(TARGETS ${PROJECT_NAME}
        LIBRARY
        ARCHIVE
        DESTINATION lib)

install(FILES DESTINATION include)



