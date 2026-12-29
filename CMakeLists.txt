cmake_minimum_required(VERSION 3.20)
project(SUPY VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_library(supy_foundation STATIC\n  src/core/diagnostic.cpp\n  src/source/source_text.cpp\n  src/lexer/token.cpp\n)\ntarget_include_directories(supy_foundation PUBLIC include)\n\nadd_executable(supyc src/main.cpp)
if(MSVC)
  target_compile_options(supyc PRIVATE /W4 /permissive-)
else()
  target_compile_options(supyc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
add_executable(supy_foundation_tests tests/foundation.cpp)\ntarget_link_libraries(supy_foundation_tests PRIVATE supy_foundation)\nadd_test(NAME supy_foundation_tests COMMAND supy_foundation_tests)\n\nenable_testing()
add_test(NAME supy_smoke COMMAND ${CMAKE_COMMAND}
  -DSUPYC=$<TARGET_FILE:supyc>
  -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/hello.supy
  -DWORK=${CMAKE_CURRENT_BINARY_DIR}
  -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke.cmake)
