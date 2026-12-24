
cmake_minimum_required(VERSION 3.20)

project(Nexvion LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Automatically collect all CPP modules
file(GLOB_RECURSE NEX_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
)

# Check main entry point
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/src/main.cpp")
    message(FATAL_ERROR "src/main.cpp not found!")
endif()

add_executable(nex ${NEX_SOURCES})

target_include_directories(nex PRIVATE
    "${CMAKE_SOURCE_DIR}/src"
)

target_compile_options(nex PRIVATE
    -O2
    -fPIE
    -D_FILE_OFFSET_BITS=64
)

target_link_options(nex PRIVATE
    -pie
)

# First executable: build/nex
set_target_properties(nex PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

# Second executable: Debian package directory
add_custom_command(TARGET nex POST_BUILD

    COMMAND ${CMAKE_COMMAND} -E make_directory
        "${CMAKE_SOURCE_DIR}/debian/data/data/com.termux/files/usr/bin"

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:nex>"
        "${CMAKE_SOURCE_DIR}/debian/data/data/com.termux/files/usr/bin/nex"

    COMMENT "Updating Nexvion package executable"
)

message(STATUS "Nexvion modular build configured")
message(STATUS "Source files: ${NEX_SOURCES}")
