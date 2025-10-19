cmake_minimum_required(VERSION 3.17)

# Set the project name
set(NAME ExampleServer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS_DEBUG "-Wall -Wextra -Og -g -ggdb3")

# Specify the path to the pre-built library and its include files
set(LIBCXSERVER_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../include/")
set(LIBCXSERVER_LIB_PATH    "${CMAKE_CURRENT_SOURCE_DIR}/../build/")

# Check if the current CMake file is the top-level CMakeLists.txt
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    project(ExampleServer VERSION 1.0)
    message(STATUS "Project version: 1.0")

    # Find the library
    find_library(LIBCXS_LIBRARIES NAMES cxserver HINTS ${LIBCXSERVER_LIB_PATH})

    # If the library is not found, print an error message
    if(NOT LIBCXS_LIBRARIES)
        message(FATAL_ERROR "libcxserver_shared not found in specified path.")
    endif()
else()
    set(LIBCXS_LIBRARIES cxserver)
endif()

# Add your application executable
add_executable(${NAME} example.cpp)

if(NOT DEFINED BUILD_TIMESTAMP)
    execute_process(COMMAND sh -c "echo $(date +%Y%m%d%H%M%S)"
                    OUTPUT_VARIABLE BUILD_TIMESTAMP
                    OUTPUT_STRIP_TRAILING_WHITESPACE
    )
endif()
message(STATUS "Build started at: ${BUILD_TIMESTAMP}")

# Include the headers
target_include_directories(${NAME} PRIVATE ${LIBCXSERVER_INCLUDE_DIR})

# Link the pre-built library
target_link_libraries(${NAME} PRIVATE ${LIBCXS_LIBRARIES} pthread)

target_compile_definitions(${NAME} PRIVATE
                           -DPACKAGE_NAME="${NAME}"
                           -DVERSION="${PROJECT_VERSION}"
                           -DBUILD_TIMESTAMP="${BUILD_TIMESTAMP}"
                           -DPROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../"
                           -D_GNU_SOURCE
)

