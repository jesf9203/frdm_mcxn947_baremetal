# Unit tests en el PC (gcc del host, sin la placa) con Unity + CTest.
#
#   cmake -S tests -B build/tests -G Ninja
#   cmake --build build/tests
#   ctest --test-dir build/tests --output-on-failure
#
# Solo se prueban módulos sin dependencias de hardware (src/touch_detect.c,
# src/periodic.h, src/shell.c). El código que toca registros se valida en
# Renode (renode/tests) y en la placa.
cmake_minimum_required(VERSION 3.20)
project(frdm_mcxn947_baremetal_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(unity
  GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
  GIT_TAG        v2.6.0
  GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(unity)

set(APP_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)

enable_testing()

function(add_unit_test name)
  add_executable(${name} ${ARGN})
  target_include_directories(${name} PRIVATE ${APP_SRC})
  target_link_libraries(${name} PRIVATE unity)
  target_compile_options(${name} PRIVATE -Wall -Wextra -Werror)
  add_test(NAME ${name} COMMAND ${name})
endfunction()

add_unit_test(test_touch_detect test_touch_detect.c ${APP_SRC}/touch_detect.c)
add_unit_test(test_periodic     test_periodic.c)
add_unit_test(test_shell        test_shell.c ${APP_SRC}/shell.c)
