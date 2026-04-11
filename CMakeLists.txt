cmake_minimum_required(VERSION 3.16)

project(ProjectLMS LANGUAGES CXX)

# Use C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Executable target
add_executable(ProjectLMS
    main.cpp
    entities.cpp
    utils.cpp
)

# Include current directory for headers (library.h, json.hpp)
target_include_directories(ProjectLMS PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
