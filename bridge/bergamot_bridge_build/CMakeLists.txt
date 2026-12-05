cmake_minimum_required(VERSION 3.22.1)
project(bergamot_bridge_build LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/bergamot/inference"
    "${CMAKE_CURRENT_BINARY_DIR}/bergamot_inf"
)

add_library(
    bergamot_bridge
    SHARED
    "${CMAKE_CURRENT_SOURCE_DIR}/../bergamot_bridge.cpp"
)

target_include_directories(
    bergamot_bridge
    PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/.."
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/bergamot/inference"
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/bergamot/inference/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/bergamot/inference/marian-fork/src"
)

target_link_options(
    bergamot_bridge
    PRIVATE
    "-Wl,-z,max-page-size=16384"
    "-Wl,--gc-sections"
)

target_link_libraries(
    bergamot_bridge
    PRIVATE
    bergamot-translator-source
    log
    z
)
