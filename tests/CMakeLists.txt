add_executable(boardcheck-tests
  main.cpp
  test_board.cpp
  test_checks.cpp
  test_model.cpp
  test_process.cpp
  test_report.cpp
  test_speed.cpp
  test_statistics.cpp
  test_text.cpp
  test_verification.cpp)
target_link_libraries(boardcheck-tests PRIVATE boardcheck_core doctest::doctest boardcheck_warnings)
target_compile_definitions(boardcheck-tests PRIVATE
  BOARDS_FOLDER="${CMAKE_SOURCE_DIR}/boards"
  MODELS_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/models"
  HELPERS_FOLDER="${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
if(BOARDCHECK_MICRO)
  add_dependencies(boardcheck-tests boardcheck-micro)
endif()
add_test(NAME boardcheck-tests COMMAND boardcheck-tests)
