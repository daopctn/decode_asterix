cmake_minimum_required(VERSION 3.5)
project(asterix_decoder VERSION 1.0.0 LANGUAGES CXX)

# Set C++11 standard
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find Qt5
find_package(Qt5 REQUIRED COMPONENTS Core Xml)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files
set(ASTERIX_SOURCES
    src/xml_parser.cpp
    src/data_item.cpp
    src/category.cpp
    src/category_manager.cpp
    src/category_decoder.cpp
    src/decoder.cpp
    src/semantic_decoder.cpp
)

# Create library
add_library(asterix_decoder STATIC ${ASTERIX_SOURCES})

target_include_directories(asterix_decoder
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(asterix_decoder
    PUBLIC
        Qt5::Core
        Qt5::Xml
)

# Set library properties
set_target_properties(asterix_decoder PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
)

# Option to build tests
option(BUILD_TESTS "Build unit tests" ON)

# Option to build examples
option(BUILD_EXAMPLES "Build example programs" ON)

# Build tests
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

# Build examples
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
