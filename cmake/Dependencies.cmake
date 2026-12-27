include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

function(collect_license library file)
  configure_file(${file} ${CMAKE_BINARY_DIR}/licenses/${library}.txt COPYONLY)
endfunction()

FetchContent_Declare(nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(nlohmann_json)
collect_license(nlohmann-json ${nlohmann_json_SOURCE_DIR}/LICENSE.MIT)

set(YAML_CPP_BUILD_TOOLS OFF)
set(YAML_CPP_INSTALL OFF)
FetchContent_Declare(yaml-cpp
  GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
  GIT_TAG yaml-cpp-0.9.0 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(yaml-cpp)
collect_license(yaml-cpp ${yaml-cpp_SOURCE_DIR}/LICENSE)
