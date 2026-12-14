#include "touch.h"
#include "touch_detect.h"
#include "board.h"
#include "systick.h"
#include "fsl_tsi_v6.h"
#include "fsl_reset.h"

#define CALIBRATION_SAMPLES   16U
#define SCAN_TIMEOUT_MS       10U   /* un escaneo tarda bastante menos de 1 ms */
/* Seguimiento lento de la línea base cuando no hay toque: 1/2^N por muestra. */
#define BASELINE_DRIFT_SHIFT  4U

static volatile uint16_t s_counter;        /* última lectura (la escribe el ISR) */
static volatile bool     s_sample_ready;   /* hay lectura nueva sin procesar */
static volatile bool     s_scan_busy;      /* escaneo en curso */

static touch_detect_t s_detect;
static bool     s_ready;        /* touch_init() terminó bien */
static uint32_t s_last_scan_ms;

/* Escaneo bloqueante (solo para calibrar, con interrupción deshabilitada). */
static bool scan_blocking(uint16_t *value)
{
	uint32_t start = millis();

	TSI_ClearStatusFlags(BOARD_TOUCH_TSI, kTSI_EndOfScanFlag | kTSI_OutOfRangeFlag);
	TSI_StartSoftwareTrigger(BOARD_TOUCH_TSI);

	while ((TSI_GetStatusFlags(BOARD_TOUCH_TSI) & kTSI_EndOfScanFlag) == 0U) {
		if ((millis() - start) > SCAN_TIMEOUT_MS) {
			return false;
		}
	}
	*value = TSI_GetCounter(BOARD_TOUCH_TSI);
	TSI_ClearStatusFlags(BOARD_TOUCH_TSI, kTSI_EndOfScanFlag);
	return true;
}

bool touch_init(void)
{
	tsi_selfCap_config_t cfg;
	uint16_t samples[CALIBRATION_SAMPLES];
	uint16_t discard;

	CLOCK_EnableClock(kCLOCK_Tsi);
	RESET_ReleasePeripheralReset(kTSI_RST_SHIFT_RSTn);

	/* Configuración del ejemplo tsi_v6/self_cap del SDK: valores por defecto +
	 * cancelación de ruido (S_NOISE). Medido en la FRDM-MCXN947: ~3360 cuentas
	 * en reposo con ruido de ±5, y ~+390 cuentas con el dedo encima.
	 * (La configuración del demo touch_sensing satura el contador en 16000 si
	 * no se usa la librería NXP Touch, que procesa la señal de otra forma.) */
	TSI_GetSelfCapModeDefaultConfig(&cfg);
	TSI_InitSelfCapMode(BOARD_TOUCH_TSI, &cfg);
	TSI_EnableNoiseCancellation(BOARD_TOUCH_TSI, true);
	TSI_SetSelfCapMeasuredChannel(BOARD_TOUCH_TSI, BOARD_TOUCH_CHANNEL);
	TSI_EnableHardwareTriggerScan(BOARD_TOUCH_TSI, false);  /* disparo por software */
	TSI_EnableModule(BOARD_TOUCH_TSI, true);

	/* Línea base = promedio de varias lecturas sin tocar. La primera se descarta. */
	if (!scan_blocking(&discard)) {
		return false;
	}
	for (uint32_t i = 0U; i < CALIBRATION_SAMPLES; i++) {
		if (!scan_blocking(&samples[i])) {
			return false;
		}
	}
	touch_detect_init(&s_detect, touch_detect_average(samples, CALIBRATION_SAMPLES),
			  TOUCH_THRESHOLD, TOUCH_RELEASE_THRESHOLD, BASELINE_DRIFT_SHIFT);
	s_counter = touch_detect_baseline(&s_detect);

	/* A partir de aquí, escaneos por interrupción. */
	TSI_ClearStatusFlags(BOARD_TOUCH_TSI, kTSI_EndOfScanFlag | kTSI_OutOfRangeFlag);
	TSI_EnableInterrupts(BOARD_TOUCH_TSI, kTSI_EndOfScanInterruptEnable);
	NVIC_ClearPendingIRQ(TSI_END_OF_SCAN_IRQn);
	NVIC_EnableIRQ(TSI_END_OF_SCAN_IRQn);

	s_last_scan_ms = millis();
	s_ready = true;
	return true;
}

void TSI_END_OF_SCAN_IRQHandler(void)
{
	uint32_t flags = TSI_GetStatusFlags(BOARD_TOUCH_TSI);

	if ((flags & kTSI_EndOfScanFlag) != 0U) {
		s_counter = TSI_GetCounter(BOARD_TOUCH_TSI);
		s_sample_ready = true;
		s_scan_busy = false;
	}
	TSI_ClearStatusFlags(BOARD_TOUCH_TSI, flags & (kTSI_EndOfScanFlag | kTSI_OutOfRangeFlag));
	__DSB();
}

touch_event_t touch_poll(void)
{
	if (!s_ready) {
		return TOUCH_EVENT_NONE;
	}

	/* Disparar el siguiente escaneo cuando toque. */
	if (!s_scan_busy && every_ms(&s_last_scan_ms, TOUCH_SCAN_PERIOD_MS)) {
		s_scan_busy = true;
		TSI_StartSoftwareTrigger(BOARD_TOUCH_TSI);
	}

	if (!s_sample_ready) {
		return TOUCH_EVENT_NONE;
	}
	s_sample_ready = false;

	return touch_detect_update(&s_detect, s_counter);
}

bool touch_is_pressed(void)
{
	return s_detect.pressed;
}

uint16_t touch_get_counter(void)
{
	return s_counter;
}

uint16_t touch_get_baseline(void)
{
	return touch_detect_baseline(&s_detect);
}

int32_t touch_get_delta(void)
{
	return s_detect.delta;
}
