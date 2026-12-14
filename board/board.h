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

/*
 * Inicializa relojes y pines de la placa. Llamar una vez al inicio de main().
 */
void BOARD_InitHardware(void);

#endif /* BOARD_H */
