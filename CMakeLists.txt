
cmake_minimum_required(VERSION 3.21)

project(AdagCore
        VERSION 0.1.0
        DESCRIPTION "Cross-platform system resource monitor"
        LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Platform sources
if(WIN32)
    set(PLATFORM_SOURCES src/platform/windows/platform.c)
elseif(APPLE)
    set(PLATFORM_SOURCES src/platform/macos/platform.c)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(PLATFORM_SOURCES src/platform/linux/platform.c)
else()
    message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")
endif()

# Main executable
add_executable(AdagCore
        src/main.c
        src/format.c
        ${PLATFORM_SOURCES}
)

target_include_directories(AdagCore PRIVATE include)
target_compile_features(AdagCore PRIVATE c_std_17)

# Platform dependencies
if(WIN32)
    target_link_libraries(AdagCore PRIVATE psapi)
endif()

# Compiler warnings
if(MSVC)
    target_compile_options(AdagCore PRIVATE /W4)
else()
    target_compile_options(AdagCore PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )
endif()

# Tests
enable_testing()

add_executable(test_format
        tests/test_format.c
        src/format.c
)

target_include_directories(test_format PRIVATE include)
target_compile_features(test_format PRIVATE c_std_17)

if(MSVC)
    target_compile_options(test_format PRIVATE /W4)
else()
    target_compile_options(test_format PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )
endif()

add_test(NAME format COMMAND test_format)
