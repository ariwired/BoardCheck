if(NOT WIN32)
  add_executable(boardcheck-calibrate main.cpp measurement.cpp synthetic_network.cpp)
  target_link_libraries(boardcheck-calibrate PRIVATE boardcheck_onnx boardcheck_warnings)
  set_target_properties(boardcheck-calibrate PROPERTIES
    INSTALL_RPATH $ORIGIN BUILD_WITH_INSTALL_RPATH TRUE)
endif()
