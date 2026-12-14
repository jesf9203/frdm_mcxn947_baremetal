#include "systick.h"
#include "periodic.h"
#include "fsl_device_registers.h"

static volatile uint32_t s_ms;

void SysTick_Handler(void)
{
	s_ms++;
}

void systick_init(void)
{
	(void)SysTick_Config(SystemCoreClock / 1000U);
}

uint32_t millis(void)
{
	return s_ms;
}

void delay_ms(uint32_t ms)
{
	uint32_t start = s_ms;

	while (periodic_elapsed(s_ms, start) < ms) {
		__WFI();
	}
}

int every_ms(uint32_t *last, uint32_t period_ms)
{
	return periodic_due(s_ms, last, period_ms) ? 1 : 0;
}
