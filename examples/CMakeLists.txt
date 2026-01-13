# Examples

# Simple decode example
add_executable(simple_decode simple_decode.cpp)

target_link_libraries(simple_decode
    PRIVATE
        asterix_decoder
)

# Make sure to build with C++11
set_target_properties(simple_decode PROPERTIES
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED ON
)
