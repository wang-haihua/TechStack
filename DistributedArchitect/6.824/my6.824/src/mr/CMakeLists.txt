cmake_minimum_required(VERSION 3.16)

project(mr LANGUAGES CXX)

list(PREPEND CMAKE_PREFIX_PATH
    "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/rpclib"
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_BUILD_TYPE:STRING Debug)

set(MR_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../include")

find_package(rpclib CONFIG REQUIRED)

add_executable(mrsequential mrsequential.cpp)
add_executable(master master.cpp)
add_executable(worker worker.cpp)

add_library(wc SHARED
    ../mrapps/wc.cpp
)

foreach(target IN ITEMS mrsequential wc master worker)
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

target_link_libraries(mrsequential PRIVATE rpclib::rpc)
target_link_libraries(wc PRIVATE rpclib::rpc)
target_link_libraries(master PRIVATE rpclib::rpc)
target_link_libraries(worker PRIVATE rpclib::rpc)

set_target_properties(wc PROPERTIES
    PREFIX ""
)
