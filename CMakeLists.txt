cmake_minimum_required(VERSION 3.17)

set(CMAKE_CXX_STANDARD 17)  # Set the C++ standard to 11
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS_DEBUG "-Wall -Wextra -Og -g -ggdb3 -Werror")

set(LIB_NAME cxserver)

# Set the project version by reading from a file
set(FILE_PATH "${CMAKE_SOURCE_DIR}/version")
file(READ ${FILE_PATH} PROJECT_VERSION)
string(STRIP ${PROJECT_VERSION} PROJECT_VERSION)

execute_process(COMMAND sh -c "echo $(date +%Y%m%d%H%M%S)"
                OUTPUT_VARIABLE BUILD_TIMESTAMP
                OUTPUT_STRIP_TRAILING_WHITESPACE
)
message(STATUS "Build started at: ${BUILD_TIMESTAMP}")

project(libcxserver VERSION ${PROJECT_VERSION})
message(STATUS "Project version: ${PROJECT_VERSION}")


# Set the source files
set(SOURCE_FILE ${CMAKE_SOURCE_DIR}/src/cxserver.cpp)

# Create a shared library
add_library(${LIB_NAME} SHARED ${SOURCE_FILE})

# Specify include directories for both libraries
target_include_directories(${LIB_NAME} PUBLIC ${CMAKE_SOURCE_DIR}/include/)

# Optionally set the C++ standard and other properties if needed
set_target_properties(${LIB_NAME} PROPERTIES VERSION ${PROJECT_VERSION})


# Only for building example usage code
add_subdirectory(example) # No need to copy if want to use the library