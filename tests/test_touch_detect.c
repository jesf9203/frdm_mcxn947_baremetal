#include "unity.h"
#include "touch_detect.h"

/* Valores medidos en la FRDM-MCXN947: ~3360 en reposo, ~+400 con el dedo. */
#define BASE        3360U
#define PRESS_TH    150
#define RELEASE_TH  75
#define SHIFT       4U

static touch_detect_t td;

void setUp(void)
{
	touch_detect_init(&td, BASE, PRESS_TH, RELEASE_TH, SHIFT);
}

void tearDown(void)
{
}

/* ---------- touch_detect_average ---------- */

static void test_average_of_samples(void)
{
	const uint16_t s[] = { 3358, 3362, 3360, 3364 };

	TEST_ASSERT_EQUAL_UINT16(3361, touch_detect_average(s, 4));
}

static void test_average_truncates(void)
{
	const uint16_t s[] = { 10, 11 };

	TEST_ASSERT_EQUAL_UINT16(10, touch_detect_average(s, 2));
}

static void test_average_zero_samples_returns_zero(void)
{
	TEST_ASSERT_EQUAL_UINT16(0, touch_detect_average(NULL, 0));
}

static void test_average_no_overflow_with_max_values(void)
{
	const uint16_t s[] = { 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF };

	TEST_ASSERT_EQUAL_UINT16(0xFFFF, touch_detect_average(s, 4));
}

/* ---------- init ---------- */

static void test_init_state(void)
{
	TEST_ASSERT_EQUAL_UINT16(BASE, touch_detect_baseline(&td));
	TEST_ASSERT_FALSE(td.pressed);
	TEST_ASSERT_EQUAL_INT32(0, td.delta);
}

/* ---------- detección ---------- */

static void test_noise_does_not_trigger(void)
{
	const int16_t noise[] = { -5, 3, 0, 4, -2, 5, -4, 1 };

	for (unsigned i = 0; i < sizeof(noise) / sizeof(noise[0]); i++) {
		TEST_ASSERT_EQUAL(TOUCH_EVENT_NONE,
				  touch_detect_update(&td, (uint16_t)(BASE + noise[i])));
	}
	TEST_ASSERT_FALSE(td.pressed);
}

static void test_delta_is_counter_minus_baseline(void)
{
	touch_detect_update(&td, BASE + 40);
	TEST_ASSERT_EQUAL_INT32(40, td.delta);

	touch_detect_init(&td, BASE, PRESS_TH, RELEASE_TH, SHIFT);
	touch_detect_update(&td, BASE - 40);
	TEST_ASSERT_EQUAL_INT32(-40, td.delta);
}

static void test_touch_generates_pressed_once(void)
{
	TEST_ASSERT_EQUAL(TOUCH_EVENT_PRESSED, touch_detect_update(&td, BASE + 400));
	TEST_ASSERT_TRUE(td.pressed);
	/* Mantener el dedo no repite el evento. */
	TEST_ASSERT_EQUAL(TOUCH_EVENT_NONE, touch_detect_update(&td, BASE + 410));
	TEST_ASSERT_EQUAL(TOUCH_EVENT_NONE, touch_detect_update(&td, BASE + 395));
	TEST_ASSERT_TRUE(td.pressed);
}

static void test_exact_press_threshold_does_not_trigger(void)
{
	/* La condición es estricta: delta > umbral. */
	TEST_ASSERT_EQUAL(TOUCH_EVENT_NONE, touch_detect_update(&td, BASE + PRESS_TH));
	TEST_ASSERT_FALSE(td.pressed);
}

static void test_release_generates_released(void)
{
	touch_detect_update(&td, BASE + 400);
	TEST_ASSERT_EQUAL(TOUCH_EVENT_RELEASED, touch_detect_update(&td, BASE + 2));
	TEST_ASSERT_FALSE(td.pressed);
}

static void test_hysteresis_keeps_pressed_between_thresholds(void)
{
	touch_detect_update(&td, BASE + 400);
	/* Entre release (75) y press (150): sigue tocado. */
	TEST_ASSERT_EQUAL(TOUCH_EVENT_NONE, touch_detect_update(&td, BASE + 100));
	TEST_ASSERT_TRUE(td.pressed);
	/* Justo en el umbral de soltar: todavía tocado (delta < umbral estricto). */
	TEST_ASSERT_EQUAL(TOUCH_EVENT_NONE, touch_detect_update(&td, BASE + RELEASE_TH));
	TEST_ASSERT_TRUE(td.pressed);
	TEST_ASSERT_EQUAL(TOUCH_EVENT_RELEASED, touch_detect_update(&td, BASE + RELEASE_TH - 1));
}

static void test_hysteresis_no_press_between_thresholds(void)
{
	/* Sin toque previo, un delta de 100 no alcanza para "tocado". */
	TEST_ASSERT_EQUAL(TOUCH_EVENT_NONE, touch_detect_update(&td, BASE + 100));
	TEST_ASSERT_FALSE(td.pressed);
}

static void test_repeated_touch_cycles(void)
{
	for (int i = 0; i < 5; i++) {
		TEST_ASSERT_EQUAL(TOUCH_EVENT_PRESSED, touch_detect_update(&td, BASE + 450));
		TEST_ASSERT_EQUAL(TOUCH_EVENT_RELEASED, touch_detect_update(&td, BASE));
	}
}

/* ---------- seguimiento de la línea base ---------- */

static void test_baseline_drifts_towards_reading_when_idle(void)
{
	/* Deriva lenta (+40, por debajo del umbral): la línea base la sigue. */
	for (int i = 0; i < 200; i++) {
		touch_detect_update(&td, BASE + 40);
	}
	TEST_ASSERT_UINT16_WITHIN(1, BASE + 40, touch_detect_baseline(&td));
	TEST_ASSERT_FALSE(td.pressed);
}

static void test_baseline_drift_is_gradual(void)
{
	/* Con shift = 4 avanza 1/16 de la diferencia por muestra. */
	touch_detect_update(&td, BASE + 64);
	TEST_ASSERT_EQUAL_UINT16(BASE + 4, touch_detect_baseline(&td));
}

static void test_baseline_follows_downward_drift(void)
{
	for (int i = 0; i < 200; i++) {
		touch_detect_update(&td, BASE - 100);
	}
	TEST_ASSERT_UINT16_WITHIN(1, BASE - 100, touch_detect_baseline(&td));
}

static void test_baseline_frozen_while_pressed(void)
{
	touch_detect_update(&td, BASE + 400);
	for (int i = 0; i < 500; i++) {
		touch_detect_update(&td, BASE + 400);
	}
	/* El dedo no se "aprende": sigue detectado y la base no se movió. */
	TEST_ASSERT_EQUAL_UINT16(BASE, touch_detect_baseline(&td));
	TEST_ASSERT_TRUE(td.pressed);
}

static void test_slow_drift_does_not_cause_false_touch(void)
{
	/* Subida lenta de 1 cuenta por muestra hasta +600: nunca es un toque. */
	for (uint16_t c = BASE; c < BASE + 600; c++) {
		TEST_ASSERT_EQUAL(TOUCH_EVENT_NONE, touch_detect_update(&td, c));
	}
	TEST_ASSERT_FALSE(td.pressed);
}

static void test_touch_detected_after_drift(void)
{
	for (int i = 0; i < 300; i++) {
		touch_detect_update(&td, BASE + 50);
	}
	TEST_ASSERT_EQUAL(TOUCH_EVENT_PRESSED, touch_detect_update(&td, BASE + 50 + 400));
}

int main(void)
{
	UNITY_BEGIN();
	RUN_TEST(test_average_of_samples);
	RUN_TEST(test_average_truncates);
	RUN_TEST(test_average_zero_samples_returns_zero);
	RUN_TEST(test_average_no_overflow_with_max_values);
	RUN_TEST(test_init_state);
	RUN_TEST(test_noise_does_not_trigger);
	RUN_TEST(test_delta_is_counter_minus_baseline);
	RUN_TEST(test_touch_generates_pressed_once);
	RUN_TEST(test_exact_press_threshold_does_not_trigger);
	RUN_TEST(test_release_generates_released);
	RUN_TEST(test_hysteresis_keeps_pressed_between_thresholds);
	RUN_TEST(test_hysteresis_no_press_between_thresholds);
	RUN_TEST(test_repeated_touch_cycles);
	RUN_TEST(test_baseline_drifts_towards_reading_when_idle);
	RUN_TEST(test_baseline_drift_is_gradual);
	RUN_TEST(test_baseline_follows_downward_drift);
	RUN_TEST(test_baseline_frozen_while_pressed);
	RUN_TEST(test_slow_drift_does_not_cause_false_touch);
	RUN_TEST(test_touch_detected_after_drift);
	return UNITY_END();
}
