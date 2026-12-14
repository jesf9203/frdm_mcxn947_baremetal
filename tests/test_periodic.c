#include "unity.h"
#include "periodic.h"

void setUp(void)
{
}

void tearDown(void)
{
}

static void test_elapsed_simple(void)
{
	TEST_ASSERT_EQUAL_UINT32(250, periodic_elapsed(1250, 1000));
}

static void test_elapsed_across_overflow(void)
{
	/* millis() se desborda a los ~49 días: 0xFFFFFFF0 -> 0x10 son 32 ms. */
	TEST_ASSERT_EQUAL_UINT32(32, periodic_elapsed(0x00000010U, 0xFFFFFFF0U));
}

static void test_not_due_before_period(void)
{
	uint32_t last = 1000;

	TEST_ASSERT_FALSE(periodic_due(1019, &last, 20));
	TEST_ASSERT_EQUAL_UINT32(1000, last);
}

static void test_due_exactly_at_period(void)
{
	uint32_t last = 1000;

	TEST_ASSERT_TRUE(periodic_due(1020, &last, 20));
	TEST_ASSERT_EQUAL_UINT32(1020, last);
}

static void test_due_after_period_updates_last_to_now(void)
{
	uint32_t last = 1000;

	TEST_ASSERT_TRUE(periodic_due(1055, &last, 20));
	TEST_ASSERT_EQUAL_UINT32(1055, last);
	TEST_ASSERT_FALSE(periodic_due(1060, &last, 20));
}

static void test_due_across_overflow(void)
{
	uint32_t last = 0xFFFFFFF0U;

	TEST_ASSERT_FALSE(periodic_due(0x00000002U, &last, 20)); /* 18 ms */
	TEST_ASSERT_TRUE(periodic_due(0x00000004U, &last, 20));  /* 20 ms */
	TEST_ASSERT_EQUAL_UINT32(0x00000004U, last);
}

static void test_zero_period_always_due(void)
{
	uint32_t last = 500;

	TEST_ASSERT_TRUE(periodic_due(500, &last, 0));
	TEST_ASSERT_TRUE(periodic_due(500, &last, 0));
}

static void test_periodic_sequence_count(void)
{
	/* Simula 1 s de lazo principal con periodo de 20 ms: 50 disparos. */
	uint32_t last = 0;
	int fired = 0;

	for (uint32_t now = 1; now <= 1000; now++) {
		if (periodic_due(now, &last, 20)) {
			fired++;
		}
	}
	TEST_ASSERT_EQUAL_INT(50, fired);
}

int main(void)
{
	UNITY_BEGIN();
	RUN_TEST(test_elapsed_simple);
	RUN_TEST(test_elapsed_across_overflow);
	RUN_TEST(test_not_due_before_period);
	RUN_TEST(test_due_exactly_at_period);
	RUN_TEST(test_due_after_period_updates_last_to_now);
	RUN_TEST(test_due_across_overflow);
	RUN_TEST(test_zero_period_always_due);
	RUN_TEST(test_periodic_sequence_count);
	return UNITY_END();
}
