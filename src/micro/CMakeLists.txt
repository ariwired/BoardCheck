set(TFLM ${tflite_micro_SOURCE_DIR}/tensorflow/lite)
file(GLOB TFLM_SOURCES
  ${TFLM}/micro/*.cc
  ${TFLM}/micro/arena_allocator/*.cc
  ${TFLM}/micro/kernels/*.cc
  ${TFLM}/micro/kernels/internal/*.cc
  ${TFLM}/micro/memory_planner/greedy_memory_planner.cc
  ${TFLM}/micro/memory_planner/linear_memory_planner.cc)
list(FILTER TFLM_SOURCES EXCLUDE REGEX "test_helper|mock_|fake_|_test\\.cc|kernel_runner")

add_library(tflite_micro_reference STATIC ${TFLM_SOURCES})
target_include_directories(tflite_micro_reference SYSTEM PUBLIC
  ${tflite_micro_SOURCE_DIR}
  ${tflite_micro_SOURCE_DIR}/third_party/flatbuffers/include
  ${tflite_micro_SOURCE_DIR}/third_party/kissfft)
target_compile_definitions(tflite_micro_reference PUBLIC
  TF_LITE_STATIC_MEMORY TF_LITE_DISABLE_X86_NEON)
target_compile_options(tflite_micro_reference PRIVATE -w)

add_executable(boardcheck-micro main.cpp)
target_include_directories(boardcheck-micro PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(boardcheck-micro PRIVATE
  tflite_micro_reference nlohmann_json::nlohmann_json boardcheck_warnings)
if(WIN32)
  target_link_options(boardcheck-micro PRIVATE -municode)
endif()
