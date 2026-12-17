/*
 * FRDM-MCXN947: definiciones de la placa (pines, relojes) para bare-metal.
 */
#ifndef BOARD_H
#define BOARD_H

#include "fsl_device_registers.h"

/* ---------- Relojes ---------- */

#define BOARD_XTAL0_CLK_HZ   24000000U  /* cristal externo de 24 MHz (clk_in) */
#define BOARD_CORE_CLK_HZ    48000000U  /* núcleo a 48 MHz desde FRO_HF */

/* ---------- LED RGB (activo en bajo: 0 = encendido) ---------- */

#define BOARD_LED_RED_PORT    PORT0
#define BOARD_LED_RED_GPIO    GPIO0
#define BOARD_LED_RED_PIN     10U    /* P0_10 */

#define BOARD_LED_GREEN_PORT  PORT0
#define BOARD_LED_GREEN_GPIO  GPIO0
#define BOARD_LED_GREEN_PIN   27U    /* P0_27 */

#define BOARD_LED_BLUE_PORT   PORT1
#define BOARD_LED_BLUE_GPIO   GPIO1
#define BOARD_LED_BLUE_PIN    2U     /* P1_2 (también D6 del header Arduino) */

/* ---------- Touch pad (TSI0, self-capacitance) ---------- */

#define BOARD_TOUCH_TSI       TSI0
#define BOARD_TOUCH_PORT      PORT1
#define BOARD_TOUCH_PIN       3U     /* P1_3 */
#define BOARD_TOUCH_CHANNEL   3U     /* TSI0_CH3 */

/* ---------- Botones (activos en bajo) ---------- */

#define BOARD_SW2_PORT        PORT0
#define BOARD_SW2_GPIO        GPIO0
#define BOARD_SW2_PIN         23U    /* P0_23 (WAKEUP) */

#define BOARD_SW3_PORT        PORT0
#define BOARD_SW3_GPIO        GPIO0
#define BOARD_SW3_PIN         6U     /* P0_6 (ISP) */

#define BOARD_SW_IRQn         GPIO00_IRQn   /* ambos en GPIO0, línea 0 */

/* ---------- Consola: LPUART4 = VCOM del MCU-Link ---------- */

#define BOARD_CONSOLE_UART       LPUART4
#define BOARD_CONSOLE_INSTANCE   4U
#define BOARD_CONSOLE_CLK_HZ     12000000U   /* FRO_12M */
#define BOARD_CONSOLE_BAUD       115200U
/* P1_8 = FC4_P0 (RXD), P1_9 = FC4_P1 (TXD), ALT2 */

/* ---------- I2C: LPI2C2 en el header Arduino ---------- */

#define BOARD_I2C                LPI2C2
#define BOARD_I2C_INSTANCE       2U
#define BOARD_I2C_CLK_HZ         12000000U   /* FRO_12M */
/* P4_0 = FC2_P0 (SDA), P4_1 = FC2_P1 (SCL), ALT2 */

/* ---------- ADC0 ---------- */

#define BOARD_ADC                ADC0
#define BOARD_ADC_CHANNEL        2U          /* ADC0_A2 = P4_23 (J8 pin 28) */
#define BOARD_ADC_VREF_MV        3300U

/*
 * Inicializa relojes y pines de la placa. Llamar una vez al inicio de main().
 */
void BOARD_InitHardware(void);

/*
 * Relojes y pines de los periféricos de comunicación y análogos. Son
 * opcionales: los llama cada módulo (console, i2c_bus, adc, button) en su init.
 */
void BOARD_InitConsole(void);
void BOARD_InitI2c(void);
void BOARD_InitAdc(void);
void BOARD_InitButtons(void);

#endif /* BOARD_H */
