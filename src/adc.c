#include "adc.h"
#include "board.h"
#include "systick.h"
#include "fsl_lpadc.h"
#include "fsl_spc.h"
#include "fsl_vref.h"

#define ADC_CMD_ID        1U
#define ADC_TRIGGER       0U
#define ADC_TIMEOUT_MS    5U
/* En modo estándar el resultado de 12 bits viene en D[15:3]. */
#define ADC_RESULT_SHIFT  3U

void adc_init(void)
{
	vref_config_t vref;
	lpadc_config_t cfg;

	BOARD_InitAdc();

	/* El VREF solo da la corriente de polarización del LPADC. */
	(void)SPC_EnableActiveModeAnalogModules(SPC0, kSPC_controlVref);
	VREF_GetDefaultConfig(&vref);
	vref.bufferMode = kVREF_ModeBandgapOnly;
	VREF_Init(VREF0, &vref);

	LPADC_GetDefaultConfig(&cfg);
	cfg.powerLevelMode = kLPADC_PowerLevelAlt4;
	cfg.enableAnalogPreliminary = true;
	cfg.referenceVoltageSource = kLPADC_ReferenceVoltageAlt3;
	LPADC_Init(BOARD_ADC, &cfg);

	LPADC_DoOffsetCalibration(BOARD_ADC);
	SDK_DelayAtLeastUs(1U, SystemCoreClock);
	LPADC_DoAutoCalibration(BOARD_ADC);
}

bool adc_read(uint8_t channel, uint16_t *raw12)
{
	lpadc_conv_command_config_t cmd;
	lpadc_conv_trigger_config_t trig;
	lpadc_conv_result_t result;
	uint32_t start;

	LPADC_GetDefaultConvCommandConfig(&cmd);
	cmd.channelNumber = channel;
	LPADC_SetConvCommandConfig(BOARD_ADC, ADC_CMD_ID, &cmd);

	LPADC_GetDefaultConvTriggerConfig(&trig);
	trig.targetCommandId = ADC_CMD_ID;
	trig.enableHardwareTrigger = false;
	LPADC_SetConvTriggerConfig(BOARD_ADC, ADC_TRIGGER, &trig);

	LPADC_DoSoftwareTrigger(BOARD_ADC, 1UL << ADC_TRIGGER);

	start = millis();
	while (!LPADC_GetConvResult(BOARD_ADC, &result, 0U)) {
		if ((millis() - start) > ADC_TIMEOUT_MS) {
			return false;
		}
	}
	*raw12 = (uint16_t)(result.convValue >> ADC_RESULT_SHIFT);
	return true;
}

uint32_t adc_raw_to_mv(uint16_t raw12)
{
	return ((uint32_t)raw12 * BOARD_ADC_VREF_MV + 2047U) / 4095U;
}
