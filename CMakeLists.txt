cmake_minimum_required(VERSION 3.24)
project(BoardCheck VERSION 1.0.0 LANGUAGES C CXX)

option(BOARDCHECK_GUI "Build the window" ON)
option(BOARDCHECK_ONNX "Build the probe and the calibrator, which use ONNX Runtime" ON)
option(BOARDCHECK_MICRO "Build the microcontroller probe" ON)
option(BOARDCHECK_TESTS "Build the tests" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

function(link_compiler_runtime_statically)
  if(MINGW)
    add_link_options(-static)
  else()
    add_link_options(-static-libstdc++ -static-libgcc)
  endif()
endfunction()

function(keep_build_folders_out_of_binaries)
  add_compile_options(
    -ffile-prefix-map=${CMAKE_SOURCE_DIR}=boardcheck
    -ffile-prefix-map=${CMAKE_BINARY_DIR}/_deps=deps)
endfunction()

link_compiler_runtime_statically()
keep_build_folders_out_of_binaries()

include(cmake/Dependencies.cmake)

add_library(boardcheck_warnings INTERFACE)
target_compile_options(boardcheck_warnings INTERFACE -Wall -Wextra -Wpedantic)

if(BOARDCHECK_GUI OR BOARDCHECK_ONNX OR BOARDCHECK_TESTS)
  add_subdirectory(src/core)
endif()
if(BOARDCHECK_ONNX)
  add_subdirectory(src/onnx)
  add_subdirectory(src/probe)
  add_subdirectory(src/calibrate)
endif()
if(BOARDCHECK_MICRO)
  add_subdirectory(src/micro)
endif()
if(BOARDCHECK_GUI)
  add_subdirectory(src/gui)
  add_custom_target(copy_boards ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/boards ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/boards)
endif()
if(BOARDCHECK_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
