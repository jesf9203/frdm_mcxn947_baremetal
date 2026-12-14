/*
 * FRDM-MCXN947: relojes y pines.
 *
 * Relojes:
 *   - MAIN_CLK = FRO_HF a 48 MHz (no requiere subir el voltaje del núcleo
 *     ni cambiar los wait-states de la flash).
 *   - clk_in = cristal de 24 MHz: es la fuente del reloj funcional del TSI.
 *     Sin seleccionar fuente en SYSCON->TSICLKSEL el TSI nunca termina un
 *     escaneo (configuración tomada del ejemplo tsi_v6 del SDK de NXP).
 */

#include "board.h"
#include "fsl_clock.h"
#include "fsl_reset.h"

static void board_init_clocks(void)
{
	CLOCK_EnableClock(kCLOCK_Scg);

	/* Pasar a FRO 12M de forma segura antes de reconfigurar FRO_HF. */
	CLOCK_AttachClk(kFRO12M_to_MAIN_CLK);
	(void)CLOCK_SetupFROHFClocking(48000000U);
	CLOCK_SetClkDiv(kCLOCK_DivAhbClk, 1U);
	CLOCK_AttachClk(kFRO_HF_to_MAIN_CLK);

	/* Cristal externo de 24 MHz -> clk_in. */
	(void)CLOCK_SetupExtClocking(BOARD_XTAL0_CLK_HZ);

	/* Reloj funcional del TSI: clk_in / 1. */
	CLOCK_AttachClk(kCLK_IN_to_TSI);
	CLOCK_SetClkDiv(kCLOCK_DivTsiClk, 1U);

	SystemCoreClock = BOARD_CORE_CLK_HZ;
}

/* PCR para un pin GPIO digital (ALT0, buffer de entrada habilitado). */
#define PCR_GPIO   (PORT_PCR_MUX(0U) | PORT_PCR_IBE(1U))
/* PCR para el pin del TSI: función analógica, sin pull ni buffer digital. */
#define PCR_TSI    (PORT_PCR_MUX(0U) | PORT_PCR_IBE(0U))

static void board_init_pins(void)
{
	/* En MCXN los PORT salen del reset deshabilitados: reloj + liberar reset
	 * antes de tocar sus registros. (GPIO_PinInit hace lo mismo con los GPIO.) */
	CLOCK_EnableClock(kCLOCK_Port0);
	CLOCK_EnableClock(kCLOCK_Port1);
	RESET_ReleasePeripheralReset(kPORT0_RST_SHIFT_RSTn);
	RESET_ReleasePeripheralReset(kPORT1_RST_SHIFT_RSTn);

	BOARD_LED_RED_PORT->PCR[BOARD_LED_RED_PIN]     = PCR_GPIO;
	BOARD_LED_GREEN_PORT->PCR[BOARD_LED_GREEN_PIN] = PCR_GPIO;
	BOARD_LED_BLUE_PORT->PCR[BOARD_LED_BLUE_PIN]   = PCR_GPIO;

	BOARD_TOUCH_PORT->PCR[BOARD_TOUCH_PIN] = PCR_TSI;
}

void BOARD_InitHardware(void)
{
	board_init_clocks();
	board_init_pins();
}
