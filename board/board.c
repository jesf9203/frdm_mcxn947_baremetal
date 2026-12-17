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

/* PCR de una señal digital de periférico (FLEXCOMM): ALT2 + buffer de entrada. */
#define PCR_ALT2        (PORT_PCR_MUX(2U) | PORT_PCR_IBE(1U))
/* I2C: además open-drain y pull-up interno. */
#define PCR_I2C         (PCR_ALT2 | PORT_PCR_ODE(1U) | PORT_PCR_PE(1U) | PORT_PCR_PS(1U))
/* Botón: GPIO con pull-up interno. */
#define PCR_BUTTON      (PCR_GPIO | PORT_PCR_PE(1U) | PORT_PCR_PS(1U))
/* Entrada analógica: sin buffer digital. */
#define PCR_ANALOG      (PORT_PCR_MUX(0U) | PORT_PCR_IBE(0U))

void BOARD_InitConsole(void)
{
	CLOCK_SetClkDiv(kCLOCK_DivFlexcom4Clk, 1U);
	CLOCK_AttachClk(kFRO12M_to_FLEXCOMM4);

	PORT1->PCR[8] = PCR_ALT2;   /* FC4_P0: RXD */
	PORT1->PCR[9] = PCR_ALT2;   /* FC4_P1: TXD */
}

void BOARD_InitI2c(void)
{
	CLOCK_SetClkDiv(kCLOCK_DivFlexcom2Clk, 1U);
	CLOCK_AttachClk(kFRO12M_to_FLEXCOMM2);

	CLOCK_EnableClock(kCLOCK_Port4);
	RESET_ReleasePeripheralReset(kPORT4_RST_SHIFT_RSTn);
	PORT4->PCR[0] = PCR_I2C;    /* FC2_P0: SDA */
	PORT4->PCR[1] = PCR_I2C;    /* FC2_P1: SCL */
}

void BOARD_InitAdc(void)
{
	CLOCK_AttachClk(kFRO_HF_to_ADC0);
	CLOCK_SetClkDiv(kCLOCK_DivAdc0Clk, 1U);

	CLOCK_EnableClock(kCLOCK_Port4);
	RESET_ReleasePeripheralReset(kPORT4_RST_SHIFT_RSTn);
	PORT4->PCR[23] = PCR_ANALOG; /* ADC0_A2 */
}

void BOARD_InitButtons(void)
{
	BOARD_SW2_PORT->PCR[BOARD_SW2_PIN] = PCR_BUTTON;
	BOARD_SW3_PORT->PCR[BOARD_SW3_PIN] = PCR_BUTTON;
}
