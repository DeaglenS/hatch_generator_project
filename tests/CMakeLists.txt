add_executable(hatch_tests
  test_hatch.cpp
)

target_include_directories(hatch_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/..
)

if (WIN32)
  target_link_libraries(hatch_tests PRIVATE ws2_32)
endif()

add_test(NAME hatch_basic COMMAND hatch_tests)

