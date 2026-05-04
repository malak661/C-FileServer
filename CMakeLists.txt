cmake_minimum_required(VERSION 3.16)
project(fileserver VERSION 1.0.0 LANGUAGES CXX)

# ── C++ standard ──────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Build type defaults ───────────────────────────────────────────────────────
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ── Compiler warnings ─────────────────────────────────────────────────────────
add_compile_options(
    -Wall -Wextra -Wpedantic
    -Wno-unused-parameter
)

# ── Thread support (required by httplib) ──────────────────────────────────────
find_package(Threads REQUIRED)

# ── Source files ──────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/Config.cpp
    src/utils/Helpers.cpp
    src/storage/DiskFileStore.cpp
    src/storage/JsonMetadataStore.cpp
    src/business/FileService.cpp
    src/api/Router.cpp
)

# ── Executable ────────────────────────────────────────────────────────────────
add_executable(fileserver ${SOURCES})

target_include_directories(fileserver PRIVATE
    include
    third_party
)

target_link_libraries(fileserver PRIVATE
    Threads::Threads
    cpp-httplib
)

# ── Installation ──────────────────────────────────────────────────────────────
install(TARGETS fileserver DESTINATION bin)
install(DIRECTORY data/ DESTINATION data)

# ── Status summary ────────────────────────────────────────────────────────────
message(STATUS "Build type : ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ standard: C++${CMAKE_CXX_STANDARD}")
