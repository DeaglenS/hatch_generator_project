cmake_minimum_required(VERSION 3.16)
project(hatch_generator CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_TELEMETRY "Enable metrics/health and OTLP tracing" ON)

if (MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -O2)
endif()

add_executable(hatch_generator
  presentation/cli/main.cpp
)

target_include_directories(hatch_generator PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

if (WIN32)
  target_link_libraries(hatch_generator PRIVATE ws2_32)
endif()

install(TARGETS hatch_generator RUNTIME DESTINATION bin)

include(CTest)
option(BUILD_TESTING "Build tests" ON)
if (BUILD_TESTING)
  enable_testing()
  add_subdirectory(tests)
endif()
