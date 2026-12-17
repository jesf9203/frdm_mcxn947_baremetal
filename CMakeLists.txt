cmake_minimum_required(VERSION 3.20)

if(NOT CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/arm-none-eabi.cmake")
endif()

# ---------------------------------------------------------------------------
# Versión (archivo VERSION: semver, p. ej. 1.2.3 o 1.3.0-dev.2)
# ---------------------------------------------------------------------------
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" FW_VERSION LIMIT_COUNT 1)
string(STRIP "${FW_VERSION}" FW_VERSION)
if(NOT FW_VERSION MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)(-[0-9A-Za-z.-]+)?$")
  message(FATAL_ERROR "VERSION no es semver válido: '${FW_VERSION}'")
endif()
set(FW_VERSION_MAJOR ${CMAKE_MATCH_1})
set(FW_VERSION_MINOR ${CMAKE_MATCH_2})
set(FW_VERSION_PATCH ${CMAKE_MATCH_3})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS VERSION)

project(frdm_mcxn947_baremetal
  VERSION ${FW_VERSION_MAJOR}.${FW_VERSION_MINOR}.${FW_VERSION_PATCH}
  LANGUAGES C ASM)
message(STATUS "Firmware ${PROJECT_NAME} v${FW_VERSION}")

configure_file(cmake/version.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/version_generated.h @ONLY)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

set(SDK ${CMAKE_CURRENT_SOURCE_DIR}/sdk)
set(LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker/MCXN947_cm33_core0_flash.ld)

# ---------------------------------------------------------------------------
# Opciones comunes del MCU (Cortex-M33 con FPU de precisión simple)
# ---------------------------------------------------------------------------
add_library(mcu_options INTERFACE)

set(CPU_FLAGS -mcpu=cortex-m33 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard)

target_compile_definitions(mcu_options INTERFACE
  CPU_MCXN947VDF_cm33_core0
  $<$<CONFIG:Release,MinSizeRel>:NDEBUG>
)
target_include_directories(mcu_options INTERFACE
  ${SDK}/CMSIS/Include
  ${SDK}/device
  ${SDK}/device/periph
  ${SDK}/drivers
)
target_compile_options(mcu_options INTERFACE
  ${CPU_FLAGS}
  -ffunction-sections
  -fdata-sections
  -fno-common
  -ffreestanding
  -fno-builtin
  $<$<CONFIG:Debug>:-O0 -g3>
  $<$<CONFIG:Release>:-O2 -g>
  $<$<CONFIG:MinSizeRel>:-Os -g>
)

# ---------------------------------------------------------------------------
# SDK de NXP (código de terceros: sin -Wextra)
# ---------------------------------------------------------------------------
add_library(mcux_sdk STATIC
  ${SDK}/device/system_MCXN947_cm33_core0.c
  ${SDK}/device/fsl_clock.c
  ${SDK}/device/fsl_reset.c
  ${SDK}/drivers/fsl_common.c
  ${SDK}/drivers/fsl_common_arm.c
  ${SDK}/drivers/fsl_gpio.c
  ${SDK}/drivers/fsl_tsi_v6.c
  ${SDK}/drivers/fsl_lpflexcomm.c
  ${SDK}/drivers/fsl_lpuart.c
  ${SDK}/drivers/fsl_lpi2c.c
  ${SDK}/drivers/fsl_lpadc.c
  ${SDK}/drivers/fsl_spc.c
  ${SDK}/drivers/fsl_vref.c
)
target_link_libraries(mcux_sdk PUBLIC mcu_options)

# ---------------------------------------------------------------------------
# Aplicación
# ---------------------------------------------------------------------------
add_executable(${PROJECT_NAME}
  src/main.c
  src/systick.c
  src/led.c
  src/touch.c
  src/touch_detect.c
  src/version.c
  src/syscalls.c
  board/board.c
  startup/startup_mcxn947.c
)

# Opciones de enlace comunes a todos los ejecutables del MCU.
function(mcu_executable target)
  target_include_directories(${target} PRIVATE src board startup ${CMAKE_CURRENT_BINARY_DIR}/generated)
  target_link_libraries(${target} PRIVATE mcux_sdk)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter)

  target_link_options(${target} PRIVATE
    ${CPU_FLAGS}
    -T${LINKER_SCRIPT}
    --specs=nano.specs
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -Wl,-Map=${target}.map
    -Wl,--no-warn-rwx-segments
    -Wl,--undefined=g_fw_version   # conservar la cadena de versión pese a --gc-sections
  )

  set_target_properties(${target} PROPERTIES
    SUFFIX ".elf"
    LINK_DEPENDS ${LINKER_SCRIPT}
  )

  # .hex y .bin para programar, y tamaño al final del build.
  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:${target}> ${target}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${target}> ${target}.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${target}>
    COMMENT "Generando ${target}.hex / .bin"
  )
endfunction()

mcu_executable(${PROJECT_NAME})

# ---------------------------------------------------------------------------
# periph_demo: firmware de prueba de GPIO / UART / I2C / ADC por consola.
# Lo usan los tests de Renode (renode/tests/periph_demo.robot) y sirve para
# probar los mismos periféricos en la placa. No forma parte de la aplicación.
# ---------------------------------------------------------------------------
add_executable(periph_demo
  examples/periph_demo/main.c
  src/systick.c
  src/led.c
  src/button.c
  src/console.c
  src/i2c_bus.c
  src/adc.c
  src/shell.c
  src/version.c
  src/syscalls.c
  board/board.c
  startup/startup_mcxn947.c
)
mcu_executable(periph_demo)
