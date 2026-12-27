function(define_microsoft_calling_convention_for_gcc library)
  target_compile_definitions(${library} INTERFACE _stdcall=__stdcall)
endfunction()

add_library(onnxruntime_library INTERFACE)
target_include_directories(onnxruntime_library SYSTEM INTERFACE ${onnxruntime_SOURCE_DIR}/include)
if(MINGW)
  define_microsoft_calling_convention_for_gcc(onnxruntime_library)
endif()
if(WIN32)
  target_link_libraries(onnxruntime_library INTERFACE ${onnxruntime_SOURCE_DIR}/lib/onnxruntime.lib)
  set(ONNXRUNTIME_FILE ${onnxruntime_SOURCE_DIR}/lib/onnxruntime.dll)
else()
  target_link_libraries(onnxruntime_library INTERFACE ${onnxruntime_SOURCE_DIR}/lib/libonnxruntime.so)
  set(ONNXRUNTIME_FILE ${onnxruntime_SOURCE_DIR}/lib/libonnxruntime.so.1)
endif()

add_custom_target(copy_onnxruntime ALL
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${ONNXRUNTIME_FILE} ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

add_library(boardcheck_onnx STATIC onnx_session.cpp)
target_link_libraries(boardcheck_onnx
  PUBLIC boardcheck_core onnxruntime_library
  PRIVATE boardcheck_warnings)
