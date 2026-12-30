cmake_minimum_required(VERSION 3.20)
project(SUPY VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(supy_foundation STATIC
    src/core/diagnostic.cpp
    src/source/source_text.cpp
    src/lexer/token.cpp
    src/lexer/lexer.cpp
    src/syntax/parser.cpp
    src/semantic/analyzer.cpp
)
target_include_directories(supy_foundation PUBLIC include)

add_library(supy_runtime STATIC
    src/bytecode/bytecode.cpp
    src/vm/vm.cpp
)
target_include_directories(supy_runtime PUBLIC include)

add_library(supy_compiler STATIC
    src/compiler/bytecode_generator.cpp
)
target_include_directories(supy_compiler PUBLIC include)
target_link_libraries(supy_compiler PUBLIC supy_foundation supy_runtime)

add_executable(supyc src/main.cpp)
target_link_libraries(supyc PRIVATE supy_foundation supy_runtime supy_compiler)
if(MSVC)
    target_compile_options(supyc PRIVATE /W4 /permissive-)
    target_compile_options(supy_foundation PRIVATE /W4 /permissive-)
    target_compile_options(supy_runtime PRIVATE /W4 /permissive-)
    target_compile_options(supy_compiler PRIVATE /W4 /permissive-)
else()
    target_compile_options(supyc PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    target_compile_options(supy_foundation PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    target_compile_options(supy_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    target_compile_options(supy_compiler PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

enable_testing()
add_executable(supy_foundation_tests tests/foundation.cpp)
target_link_libraries(supy_foundation_tests PRIVATE supy_foundation)
add_test(NAME supy_foundation_tests COMMAND supy_foundation_tests)
add_test(NAME supy_smoke COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/hello.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke.cmake)
add_test(NAME supy_inventory_example COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/examples/inventory-check/main.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/inventory-example-test
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/example.cmake)

add_test(NAME supy_grade_summary_example COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/examples/grade-summary/main.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/grade-summary-test
    "-DEXPECTED=Student: SUPY learner
Score:
76
Result: PASS
Keep learning
"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/example-suite.cmake)
add_test(NAME supy_text_report_example COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/examples/text-report/main.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/text-report-test
    "-DEXPECTED=SUPY Language Report / Core Features
Title byte length:
20
Section byte length:
13
"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/example-suite.cmake)
add_test(NAME supy_countdown_example COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/examples/countdown/main.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/countdown-test
    "-DEXPECTED=Countdown begins
5
4
3
2
1
Countdown complete
"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/example-suite.cmake)

add_test(NAME supy_comparison_operators COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/comparison-operators.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/comparison-operators-test
    "-DEXPECTED=less-equal\ngreater-equal\nnot-equal\nstring-not-equal\n-7\nlogical-not\n"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/example-suite.cmake)

add_test(NAME supy_arithmetic_operators COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/arithmetic-operators.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/arithmetic-operators-test
    "-DEXPECTED=14\n20\n17\n2\n3\n26\n"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/example-suite.cmake)

add_test(NAME supy_calculator_example COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/examples/calculator/main.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/calculator-example-test
    "-DEXPECTED=29\n19\n120\n4\n4\n58\n"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/example-suite.cmake)

add_test(NAME supy_function_parameters_example COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/examples/function-parameters/main.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/function-parameters-test
    "-DEXPECTED=42\n15\n27\n10\n120\nHello, SUPY\n5\n10\n"
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/example-suite.cmake)

add_test(NAME supy_division_by_zero_rejected COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/division-by-zero.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/division-by-zero-test
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/expect-runtime-error.cmake)
add_test(NAME supy_integer_overflow_rejected COMMAND ${CMAKE_COMMAND}
    -DSUPYC=$<TARGET_FILE:supyc>
    -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/integer-overflow.supy
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/integer-overflow-test
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/expect-runtime-error.cmake)

add_executable(supy_bytecode_tests tests/bytecode.cpp)
target_link_libraries(supy_bytecode_tests PRIVATE supy_runtime)
add_test(NAME supy_bytecode_tests COMMAND supy_bytecode_tests)

add_executable(supy_bytecode_property_tests tests/bytecode_property.cpp)
target_link_libraries(supy_bytecode_property_tests PRIVATE supy_runtime)
add_test(NAME supy_bytecode_property_tests COMMAND supy_bytecode_property_tests)

add_executable(supy_stdlib_tests tests/stdlib.cpp)
target_link_libraries(supy_stdlib_tests PRIVATE supy_foundation)
add_test(NAME supy_stdlib_tests COMMAND supy_stdlib_tests)
