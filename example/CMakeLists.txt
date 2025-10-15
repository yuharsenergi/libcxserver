cmake_minimum_required(VERSION 3.17)

# Set the project name
set(NAME ExampleServer)
project(${NAME})

# Set the C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS_DEBUG "-Wall -Wextra -Og -g -ggdb3")

# Specify the path to the pre-built library and its include files
set(LIBCXSERVER_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../include/")
set(LIBCXSERVER_LIB_PATH    "${CMAKE_CURRENT_SOURCE_DIR}/../build/")

# Find the library
find_library(LIBCXS_LIBRARIES NAMES cxserver HINTS ${LIBCXSERVER_LIB_PATH})

# If the library is not found, print an error message
if(NOT LIBCXS_LIBRARIES)
    message(FATAL_ERROR "libcxserver_shared not found in specified path.")
endif()

# Add your application executable
add_executable(${NAME} example.cpp)

option(ENABLE_CLANG_TIDY "Enable clang-tidy static analysis" OFF)

if(ENABLE_CLANG_TIDY)
    find_program(CLANG_TIDY_BIN clang-tidy)
    # Assuming you have a library target named `${NAME}`
    # Set the clang-tidy tool for the library target when enabled.
    # Set up clang-tidy
    if(NOT CLANG_TIDY_BIN)
        message(WARNING "clang-tidy not found. Skipping static analysis.")
    else()
        set_target_properties(${NAME} PROPERTIES
            CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_BIN};-checks=-*,clang-analyzer-*"
        )
    endif()
endif()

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

