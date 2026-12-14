#include "touch_detect.h"

uint16_t touch_detect_average(const uint16_t *samples, uint32_t n)
{
	uint32_t sum = 0U;

	if (n == 0U) {
		return 0U;
	}
	for (uint32_t i = 0U; i < n; i++) {
		sum += samples[i];
	}
	return (uint16_t)(sum / n);
}

void touch_detect_init(touch_detect_t *td, uint16_t baseline,
		       int32_t press_threshold, int32_t release_threshold,
		       uint8_t drift_shift)
{
	td->drift_shift       = drift_shift;
	td->baseline_q        = (int32_t)baseline << drift_shift;
	td->delta             = 0;
	td->press_threshold   = press_threshold;
	td->release_threshold = release_threshold;
	td->pressed           = false;
}

uint16_t touch_detect_baseline(const touch_detect_t *td)
{
	return (uint16_t)(td->baseline_q >> td->drift_shift);
}

touch_event_t touch_detect_update(touch_detect_t *td, uint16_t counter)
{
	touch_event_t evt = TOUCH_EVENT_NONE;
	int32_t base = (int32_t)touch_detect_baseline(td);

	td->delta = (int32_t)counter - base;

	if (!td->pressed && td->delta > td->press_threshold) {
		td->pressed = true;
		evt = TOUCH_EVENT_PRESSED;
	} else if (td->pressed && td->delta < td->release_threshold) {
		td->pressed = false;
		evt = TOUCH_EVENT_RELEASED;
	}

	if (!td->pressed) {
		td->baseline_q += td->delta;
	}

	return evt;
}
