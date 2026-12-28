cmake_minimum_required(VERSION 3.16)
project(university_system LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(university_app
    main.cpp
    university_base.cpp
    university_exceptions.cpp
    university_ui.cpp
)

target_compile_options(university_app PRIVATE -Wall -Wextra -Wpedantic)