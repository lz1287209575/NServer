cmake_minimum_required(VERSION 3.20)
project(nserver VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Output directories
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Platform detection
if(WIN32)
    set(PLATFORM_NAME "Windows")
elseif(APPLE)
    set(PLATFORM_NAME "macOS")
else()
    set(PLATFORM_NAME "Linux")
endif()

message(STATUS "Building NServer for: ${PLATFORM_NAME}")
message(STATUS "C Standard: ${CMAKE_C_STANDARD}")

# Compiler flags
if(MSVC)
    add_compile_options(/W4 /WX /std:c17 /O2)
elseif(CMAKE_C_COMPILER_ID MATCHES "Clang")
    add_compile_options(-std=c17 -Wall -Werror -O2)
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU")
    add_compile_options(-std=c17 -Wall -Werror -O2)
endif()

# Include directories - moved to targets to avoid shadowing system headers

# Source files
set(STDLIB_SOURCES
    ${CMAKE_SOURCE_DIR}/src/stdlib/src/atomic.c
    ${CMAKE_SOURCE_DIR}/src/stdlib/src/nstring.c
)

# Append other .c files
file(GLOB ADDITIONAL_STDLIB_SOURCES
    ${CMAKE_SOURCE_DIR}/src/stdlib/src/*.c
)

list(APPEND STDLIB_SOURCES ${ADDITIONAL_STDLIB_SOURCES})

file(GLOB ENGINE_SOURCES
    ${CMAKE_SOURCE_DIR}/src/engine/src/*.c
)

file(GLOB CLIENT_SOURCES
    ${CMAKE_SOURCE_DIR}/client_example/src/*.c
)

# Libraries
# Add platform-specific libraries later
# For now, just threading and networking libs
if(UNIX AND NOT APPLE)
    find_package(Threads REQUIRED)
    find_package(PkgConfig REQUIRED libcrypto)
elseif(WIN32)
    # Windows libraries
    list(APPEND PLATFORM_LIBS ws2_32 ws2_32)
elseif(APPLE)
    # macOS libraries
    find_package(Threads REQUIRED)
endif()

# Build nserver static library
if(STDLIB_SOURCES OR ENGINE_SOURCES)
    add_library(nserver_static STATIC
        ${STDLIB_SOURCES}
        ${ENGINE_SOURCES}
    )
    target_include_directories(nserver_static PUBLIC
        ${CMAKE_SOURCE_DIR}/src/stdlib/include
        ${CMAKE_SOURCE_DIR}/src/engine/include
        ${CMAKE_SOURCE_DIR}/src/core/include
        ${CMAKE_SOURCE_DIR}/src/business/include
    )
endif()

# Build nserver shared library
if(STDLIB_SOURCES OR ENGINE_SOURCES)
    add_library(nserver_shared SHARED
        ${STDLIB_SOURCES}
        ${ENGINE_SOURCES}
    )
    target_include_directories(nserver_shared PUBLIC
        ${CMAKE_SOURCE_DIR}/src/stdlib/include
        ${CMAKE_SOURCE_DIR}/src/engine/include
        ${CMAKE_SOURCE_DIR}/src/core/include
        ${CMAKE_SOURCE_DIR}/src/business/include
    )
endif()

# Build nserver executable
add_executable(nserver
    ${CMAKE_SOURCE_DIR}/src/main.c
)
target_include_directories(nserver PRIVATE
    ${CMAKE_SOURCE_DIR}/src/stdlib/include
    ${CMAKE_SOURCE_DIR}/src/engine/include
    ${CMAKE_SOURCE_DIR}/src/core/include
    ${CMAKE_SOURCE_DIR}/src/business/include
)

# Build client example
if(CLIENT_SOURCES)
    add_executable(client_example
        ${CLIENT_SOURCES}
    )
endif()

# Link libraries
target_link_libraries(nserver
    PRIVATE
    Threads::Threads
)

if(TARGET nserver_static)
    target_link_libraries(nserver_static
        PRIVATE
        Threads::Threads
    )
endif()

if(TARGET nserver_shared)
    target_link_libraries(nserver_shared
        PRIVATE
        Threads::Threads
    )
endif()

if(TARGET client_example)
    target_link_libraries(client_example
        PRIVATE
        Threads::Threads
    )
endif()

# Platform-specific linking
if(WIN32)
    target_link_libraries(nserver PRIVATE ${PLATFORM_LIBS})
    if(TARGET nserver_static)
        target_link_libraries(nserver_static PRIVATE ${PLATFORM_LIBS})
    endif()
    if(TARGET nserver_shared)
        target_link_libraries(nserver_shared PRIVATE ${PLATFORM_LIBS})
    endif()
    if(TARGET client_example)
        target_link_libraries(client_example PRIVATE ${PLATFORM_LIBS})
    endif()
elseif(UNIX AND NOT APPLE)
    target_link_libraries(nserver PRIVATE PkgConfig::libcrypto)
    if(TARGET nserver_static)
        target_link_libraries(nserver_static PRIVATE PkgConfig::libcrypto)
    endif()
    if(TARGET nserver_shared)
        target_link_libraries(nserver_shared PRIVATE PkgConfig::libcrypto)
    endif()
    if(TARGET client_example)
        target_link_libraries(client_example PRIVATE PkgConfig::libcrypto)
    endif()
endif()

# Test executable
enable_testing()

# Tests
# TODO: Add test files when created
# add_subdirectory(tests)

# Installation
set(INSTALL_TARGETS nserver)
if(TARGET nserver_static)
    list(APPEND INSTALL_TARGETS nserver_static)
endif()
if(TARGET nserver_shared)
    list(APPEND INSTALL_TARGETS nserver_shared)
endif()
if(TARGET client_example)
    list(APPEND INSTALL_TARGETS client_example)
endif()
install(TARGETS ${INSTALL_TARGETS}
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# Documentation
find_package(Doxygen)
if(DOXYGEN_FOUND)
    set(DOXYGEN_IN ${CMAKE_SOURCE_DIR}/docs/api/Doxyfile)
    doxygen_add_docs(nserver nserver_static nserver_shared ALL)
endif()

# Print configuration summary
message(STATUS "=== Build Configuration Summary ===")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Compiler: ${CMAKE_C_COMPILER_ID}")
message(STATUS "  Platform: ${PLATFORM_NAME}")
message(STATUS "  C Standard: ${CMAKE_C_STANDARD}")
message(STATUS "  Install Prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "==================================")
