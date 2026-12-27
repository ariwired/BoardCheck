add_library(boardcheck_core STATIC
  board.cpp
  checks.cpp
  emulation.cpp
  helper_programs.cpp
  model.cpp
  process.cpp
  report.cpp
  speed.cpp
  statistics.cpp
  temporary.cpp
  text.cpp
  verification.cpp)
target_include_directories(boardcheck_core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(boardcheck_core
  PUBLIC nlohmann_json::nlohmann_json
  PRIVATE yaml-cpp::yaml-cpp boardcheck_warnings)
