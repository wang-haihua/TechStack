cmake_minimum_required(VERSION 3.16)

project(mr LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MR_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../include")

add_executable(mrsequential
    mrsequential.cpp
)

add_library(wc SHARED
    ../mrapps/wc.cpp
)

foreach(target IN ITEMS mrsequential wc)
    target_include_directories(${target}
        PRIVATE
        "${MR_INCLUDE_DIR}"
    )

    target_compile_options(${target}
        PRIVATE
        -Wall
        -Wextra
    )
endforeach()

set_target_properties(wc PROPERTIES
    PREFIX ""
)
