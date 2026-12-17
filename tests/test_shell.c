#include "unity.h"
#include "shell.h"

#include <string.h>

/* ---------- dobles de prueba (fakes) de las operaciones de hardware ---------- */

static int      s_led_calls;
static int      s_led_last;
static bool     s_led_on;
static bool     s_buttons[2];
static uint16_t s_adc_value;
static bool     s_adc_ok;
static uint8_t  s_i2c_mem[256];
static uint8_t  s_i2c_addr_present;
static uint8_t  s_i2c_last_addr;

static void fake_led_set(int led, bool on)
{
	s_led_calls++;
	s_led_last = led;
	s_led_on = on;
}

static bool fake_button(int b)
{
	return s_buttons[b];
}

static bool fake_adc_read(uint8_t ch, uint16_t *raw)
{
	(void)ch;
	*raw = s_adc_value;
	return s_adc_ok;
}

static uint32_t fake_adc_to_mv(uint16_t raw)
{
	return ((uint32_t)raw * 3300U + 2047U) / 4095U;
}

static bool fake_i2c_read(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
	s_i2c_last_addr = addr;
	if (addr != s_i2c_addr_present) {
		return false;
	}
	for (size_t i = 0; i < len; i++) {
		data[i] = s_i2c_mem[(uint8_t)(reg + i)];
	}
	return true;
}

static bool fake_i2c_write(uint8_t addr, uint8_t reg, const uint8_t *data, size_t len)
{
	s_i2c_last_addr = addr;
	if (addr != s_i2c_addr_present) {
		return false;
	}
	for (size_t i = 0; i < len; i++) {
		s_i2c_mem[(uint8_t)(reg + i)] = data[i];
	}
	return true;
}

static const shell_ops_t s_ops = {
	.version = "fw v1.2.3",
	.led_set = fake_led_set,
	.button_pressed = fake_button,
	.adc_read = fake_adc_read,
	.adc_to_mv = fake_adc_to_mv,
	.i2c_read = fake_i2c_read,
	.i2c_write = fake_i2c_write,
};

static char out[128];

static bool run(const char *line)
{
	return shell_execute(&s_ops, line, out, sizeof(out));
}

void setUp(void)
{
	s_led_calls = 0;
	s_led_last = -1;
	s_led_on = false;
	s_buttons[0] = s_buttons[1] = false;
	s_adc_value = 0;
	s_adc_ok = true;
	memset(s_i2c_mem, 0, sizeof(s_i2c_mem));
	s_i2c_addr_present = 0x48;
	s_i2c_last_addr = 0;
	memset(out, 0, sizeof(out));
}

void tearDown(void)
{
}

/* ---------- casos ---------- */

static void test_ping(void)
{
	TEST_ASSERT_TRUE(run("ping"));
	TEST_ASSERT_EQUAL_STRING("pong", out);
}

static void test_ver(void)
{
	TEST_ASSERT_TRUE(run("ver"));
	TEST_ASSERT_EQUAL_STRING("fw v1.2.3", out);
}

static void test_ignores_extra_spaces(void)
{
	TEST_ASSERT_TRUE(run("   led   g   1  "));
	TEST_ASSERT_EQUAL_INT(1, s_led_last);
	TEST_ASSERT_TRUE(s_led_on);
}

static void test_empty_line_does_nothing(void)
{
	TEST_ASSERT_FALSE(run("   "));
	TEST_ASSERT_EQUAL_STRING("", out);
}

static void test_unknown_command(void)
{
	TEST_ASSERT_FALSE(run("reboot"));
	TEST_ASSERT_EQUAL_STRING("err comando desconocido: reboot", out);
}

static void test_led_on_off(void)
{
	TEST_ASSERT_TRUE(run("led b 1"));
	TEST_ASSERT_EQUAL_STRING("ok", out);
	TEST_ASSERT_EQUAL_INT(2, s_led_last);
	TEST_ASSERT_TRUE(s_led_on);

	TEST_ASSERT_TRUE(run("led r 0"));
	TEST_ASSERT_EQUAL_INT(0, s_led_last);
	TEST_ASSERT_FALSE(s_led_on);
}

static void test_led_rejects_bad_args(void)
{
	TEST_ASSERT_FALSE(run("led x 1"));
	TEST_ASSERT_FALSE(run("led r 2"));
	TEST_ASSERT_FALSE(run("led r"));
	TEST_ASSERT_FALSE(run("led rg 1"));
	TEST_ASSERT_EQUAL_INT(0, s_led_calls);
}

static void test_buttons(void)
{
	s_buttons[1] = true;
	TEST_ASSERT_TRUE(run("btn"));
	TEST_ASSERT_EQUAL_STRING("sw2=0 sw3=1", out);
}

static void test_adc_reports_raw_and_mv(void)
{
	s_adc_value = 2048;
	TEST_ASSERT_TRUE(run("adc 2"));
	TEST_ASSERT_EQUAL_STRING("adc ch=2 raw=2048 mv=1650", out);
}

static void test_adc_accepts_hex_channel(void)
{
	s_adc_value = 4095;
	TEST_ASSERT_TRUE(run("adc 0x1f"));
	TEST_ASSERT_EQUAL_STRING("adc ch=31 raw=4095 mv=3300", out);
}

static void test_adc_rejects_channel_out_of_range(void)
{
	TEST_ASSERT_FALSE(run("adc 32"));
	TEST_ASSERT_FALSE(run("adc -1"));
	TEST_ASSERT_FALSE(run("adc dos"));
}

static void test_adc_timeout(void)
{
	s_adc_ok = false;
	TEST_ASSERT_FALSE(run("adc 2"));
	TEST_ASSERT_EQUAL_STRING("err adc sin respuesta", out);
}

static void test_i2c_read(void)
{
	s_i2c_mem[0x10] = 0x19;
	s_i2c_mem[0x11] = 0x40;
	TEST_ASSERT_TRUE(run("i2c r 0x48 0x10 2"));
	TEST_ASSERT_EQUAL_STRING("i2c 19 40", out);
}

static void test_i2c_read_max_length(void)
{
	TEST_ASSERT_TRUE(run("i2c r 0x48 0 16"));
	TEST_ASSERT_EQUAL_STRING("i2c 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00", out);
	TEST_ASSERT_FALSE(run("i2c r 0x48 0 17"));
	TEST_ASSERT_FALSE(run("i2c r 0x48 0 0"));
}

static void test_i2c_write(void)
{
	TEST_ASSERT_TRUE(run("i2c w 0x48 0x20 0xaa 85"));
	TEST_ASSERT_EQUAL_STRING("ok", out);
	TEST_ASSERT_EQUAL_HEX8(0xAA, s_i2c_mem[0x20]);
	TEST_ASSERT_EQUAL_HEX8(0x55, s_i2c_mem[0x21]);
}

static void test_i2c_nack(void)
{
	TEST_ASSERT_FALSE(run("i2c r 0x50 0 1"));
	TEST_ASSERT_EQUAL_STRING("err i2c nack", out);
	TEST_ASSERT_EQUAL_HEX8(0x50, s_i2c_last_addr);
}

static void test_i2c_rejects_bad_address_and_bytes(void)
{
	TEST_ASSERT_FALSE(run("i2c r 0x80 0 1"));    /* dirección de 7 bits */
	TEST_ASSERT_FALSE(run("i2c w 0x48 0 0x100")); /* byte fuera de rango */
	TEST_ASSERT_FALSE(run("i2c w 0x48 0"));       /* sin datos */
	TEST_ASSERT_FALSE(run("i2c x 0x48 0 1"));
	TEST_ASSERT_EQUAL_HEX8(0, s_i2c_last_addr);
}

static void test_output_is_truncated_safely(void)
{
	char small[6];

	TEST_ASSERT_TRUE(shell_execute(&s_ops, "ver", small, sizeof(small)));
	TEST_ASSERT_EQUAL_STRING("fw v1", small);
}

int main(void)
{
	UNITY_BEGIN();
	RUN_TEST(test_ping);
	RUN_TEST(test_ver);
	RUN_TEST(test_ignores_extra_spaces);
	RUN_TEST(test_empty_line_does_nothing);
	RUN_TEST(test_unknown_command);
	RUN_TEST(test_led_on_off);
	RUN_TEST(test_led_rejects_bad_args);
	RUN_TEST(test_buttons);
	RUN_TEST(test_adc_reports_raw_and_mv);
	RUN_TEST(test_adc_accepts_hex_channel);
	RUN_TEST(test_adc_rejects_channel_out_of_range);
	RUN_TEST(test_adc_timeout);
	RUN_TEST(test_i2c_read);
	RUN_TEST(test_i2c_read_max_length);
	RUN_TEST(test_i2c_write);
	RUN_TEST(test_i2c_nack);
	RUN_TEST(test_i2c_rejects_bad_address_and_bytes);
	RUN_TEST(test_output_is_truncated_safely);
	return UNITY_END();
}
