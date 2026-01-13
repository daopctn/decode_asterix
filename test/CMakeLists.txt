# Simple test executable - không cần Qt Test framework

add_executable(asterix_tests main.cpp)

target_link_libraries(asterix_tests
    PRIVATE
        asterix_decoder
)

set_target_properties(asterix_tests PROPERTIES
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED ON
)

# Copy test data to build directory
add_custom_command(TARGET asterix_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/data ${CMAKE_CURRENT_BINARY_DIR}/../data
)

# Add as CTest
add_test(NAME asterix_tests COMMAND asterix_tests)
