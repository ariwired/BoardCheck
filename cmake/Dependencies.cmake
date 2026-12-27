include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

set(ONNXRUNTIME_VERSION 1.23.2)

function(collect_license library file)
  configure_file(${file} ${CMAKE_BINARY_DIR}/licenses/${library}.txt COPYONLY)
endfunction()

FetchContent_Declare(nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(nlohmann_json)
collect_license(nlohmann-json ${nlohmann_json_SOURCE_DIR}/LICENSE.MIT)

if(BOARDCHECK_GUI OR BOARDCHECK_ONNX OR BOARDCHECK_TESTS)
  set(YAML_CPP_BUILD_TOOLS OFF)
  set(YAML_CPP_INSTALL OFF)
  FetchContent_Declare(yaml-cpp
    GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
    GIT_TAG yaml-cpp-0.9.0 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(yaml-cpp)
  collect_license(yaml-cpp ${yaml-cpp_SOURCE_DIR}/LICENSE)
endif()

if(BOARDCHECK_GUI)
  set(FLTK_BUILD_TEST OFF)
  set(FLTK_BUILD_FLUID OFF)
  set(FLTK_BUILD_FLTK_OPTIONS OFF)
  set(FLTK_BUILD_GL OFF)
  set(FLTK_BACKEND_WAYLAND OFF)
  FetchContent_Declare(fltk
    GIT_REPOSITORY https://github.com/fltk/fltk.git
    GIT_TAG release-1.4.5 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(fltk)
  collect_license(fltk ${fltk_SOURCE_DIR}/COPYING)
endif()

if(BOARDCHECK_ONNX)
  if(WIN32)
    set(ONNXRUNTIME_PACKAGE onnxruntime-win-x64-${ONNXRUNTIME_VERSION}.zip)
  elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL aarch64)
    set(ONNXRUNTIME_PACKAGE onnxruntime-linux-aarch64-${ONNXRUNTIME_VERSION}.tgz)
  else()
    set(ONNXRUNTIME_PACKAGE onnxruntime-linux-x64-${ONNXRUNTIME_VERSION}.tgz)
  endif()
  FetchContent_Declare(onnxruntime
    URL https://github.com/microsoft/onnxruntime/releases/download/v${ONNXRUNTIME_VERSION}/${ONNXRUNTIME_PACKAGE})
  FetchContent_MakeAvailable(onnxruntime)
  collect_license(onnxruntime ${onnxruntime_SOURCE_DIR}/LICENSE)
  collect_license(onnxruntime-third-party ${onnxruntime_SOURCE_DIR}/ThirdPartyNotices.txt)
endif()

if(BOARDCHECK_MICRO)
  FetchContent_Declare(tflite_micro
    GIT_REPOSITORY https://github.com/espressif/esp-tflite-micro.git
    GIT_TAG 131773e66a9860ae88a32bde952676af4615f338
    SOURCE_SUBDIR unused-esp-idf-build)
  FetchContent_MakeAvailable(tflite_micro)
  collect_license(tensorflow-lite-micro ${tflite_micro_SOURCE_DIR}/LICENSE)
  collect_license(flatbuffers ${tflite_micro_SOURCE_DIR}/third_party/flatbuffers/LICENSE)
  collect_license(kissfft ${tflite_micro_SOURCE_DIR}/third_party/kissfft/COPYING)
endif()

if(BOARDCHECK_TESTS)
  set(DOCTEST_WITH_TESTS OFF)
  FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.4.12 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(doctest)
endif()
