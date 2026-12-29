cmake_minimum_required(VERSION 3.20)
project(SUPY VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_executable(supyc src/main.cpp)
if(MSVC)
  target_compile_options(supyc PRIVATE /W4 /permissive-)
else()
  target_compile_options(supyc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
enable_testing()
add_test(NAME supy_smoke COMMAND ${CMAKE_COMMAND}
  -DSUPYC=$<TARGET_FILE:supyc>
  -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/hello.supy
  -DWORK=${CMAKE_CURRENT_BINARY_DIR}
  -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke.cmake)
