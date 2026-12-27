add_executable(boardcheck WIN32
  main.cpp
  main_window.cpp
  about_page.cpp
  board_list.cpp
  board_page.cpp
  icons.cpp
  layers_page.cpp
  memory_page.cpp
  new_board_dialog.cpp
  speed_page.cpp
  test_page.cpp
  theme.cpp)
target_compile_definitions(boardcheck PRIVATE BOARDCHECK_VERSION="${PROJECT_VERSION}")
target_link_libraries(boardcheck PRIVATE boardcheck_core fltk::images fltk::fltk boardcheck_warnings)
if(WIN32)
  target_sources(boardcheck PRIVATE ${CMAKE_SOURCE_DIR}/resources/boardcheck.rc)
endif()
