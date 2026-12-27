add_executable(boardcheck-probe main.cpp)
target_link_libraries(boardcheck-probe PRIVATE boardcheck_onnx boardcheck_warnings)
if(WIN32)
  target_link_options(boardcheck-probe PRIVATE -municode)
  target_link_libraries(boardcheck-probe PRIVATE psapi)
else()
  set_target_properties(boardcheck-probe PROPERTIES
    INSTALL_RPATH $ORIGIN BUILD_WITH_INSTALL_RPATH TRUE)
endif()
