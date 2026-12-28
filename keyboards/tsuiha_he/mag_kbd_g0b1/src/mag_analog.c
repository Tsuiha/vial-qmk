#include <stdint.h>
#include <stdbool.h>
#include "hal.h"
#include "ch.h"
#include "quantum.h"
#include "config.h"
#include "src/include/mag_analog.h"

/*----mode check----*/
#ifndef FET_DIRECT_ADC_MODE
#error "firmware_src_g0b1 is configured for STM32G0B1 FET_DIRECT_ADC_MODE only."
#endif

/**ADC pin**/
	//ADC pins
static const pin_t adc_pins[] = ADC_PINS;

static pin_t adc_pin;

	//set adc pin
void set_adc_pin(uint8_t index) {
	adc_pin = adc_pins[index];
}

static uint8_t adc_pin_to_channel(pin_t pin) {
	switch (pin) {
		case A0:  return 0;
		case A1:  return 1;
		case A2:  return 2;
		case A3:  return 3;
		case A4:  return 4;
		case A5:  return 5;
		case A6:  return 6;
		case A7:  return 7;
		case B0:  return 8;
		case B1:  return 9;
		case B2:  return 10;
		case B10: return 11;
		case B11: return 15;
		case B12: return 16;
		case C4:  return 17;
		case C5:  return 18;
		default:  return 0;
	}
}



/**----fet direct adc mode only----**/
#ifndef ROW_POWER_PINS
#error "FET_DIRECT_ADC_MODE requires ROW_POWER_PINS."
#endif

#ifndef ROW_POWER_SETTLE_US
#define ROW_POWER_SETTLE_US 100
#endif

	// Row power pins correspond to row. P-FET high-side switch is active low.
static const pin_t row_power_pins[MATRIX_ROWS] = ROW_POWER_PINS;

void enable_row_power(uint8_t row) {
	palClearLine(row_power_pins[row]);
}

void disable_row_power(uint8_t row) {
	palSetLine(row_power_pins[row]);
}

void init_row_power(void) {
	for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
		palSetLineMode(row_power_pins[row], PAL_MODE_OUTPUT_PUSHPULL);
		disable_row_power(row);
	}
}

/**----call----**/

void enable_row(uint8_t row) {
	enable_row_power(row);
#if ROW_POWER_SETTLE_US > 0
	chThdSleepMicroseconds(ROW_POWER_SETTLE_US);
#endif
}

void enable_row_without_wait(uint8_t row) {
	enable_row_power(row);
}

void disable_row(uint8_t row) {
	disable_row_power(row);
}

void enable_col(uint8_t col) {
	set_adc_pin(col);
}

void init_mux(void) {
	init_row_power();
}



/***--------adc--------***/

/* Software ADC averaging: 0 means one DMA sample, no software averaging */
	//average adc sample size
#ifndef SAMPLING_COUNT_EXP
#define SAMPLING_COUNT_EXP 0
#endif
#define SAMPLING_COUNT (1U << SAMPLING_COUNT_EXP)

#ifndef ADC_SAMPLING_RATE
#define ADC_SAMPLING_RATE ADC_SMPR_SMP1_19P5
#endif

/* Use polling wait instead of ChibiOS event wait for ADC completion */
#ifndef MAG_ADC_POLLING_WAIT
#define MAG_ADC_POLLING_WAIT
#endif


	//adc_evt mask
#ifndef MAG_ADC_POLLING_WAIT
#define ADC_EVT_DONE  (1U << 0)
#define ADC_EVT_ERROR (1U << 1)
#define ADC_EVT_MASK  EVENT_MASK(0)
#endif

typedef enum {
	ADC_CONV_IDLE = 0,
	ADC_CONV_BUSY,
	ADC_CONV_DONE,
	ADC_CONV_ERROR,
} adc_conv_state_t;

#ifndef MAG_ADC_POLLING_WAIT_LOOP_LIMIT
#define MAG_ADC_POLLING_WAIT_LOOP_LIMIT 10000
#endif

	//buffer
static adcsample_t adc_buffer[2][SAMPLING_COUNT];

	//buffer[buf_sel]
static bool buf_sel = 0;

	//prev adc conv state
static volatile bool adc_conv_ok = 0;
static volatile adc_conv_state_t adc_conv_state = ADC_CONV_IDLE;

#ifndef MAG_ADC_POLLING_WAIT
	//adc conv wait event
static event_source_t adc_evt;
static event_listener_t adc_listener;
#endif

	//adc end callback
static void adc_end_callback(ADCDriver *adcp) {
	(void)adcp;
#ifdef MAG_ADC_POLLING_WAIT
	adc_conv_state = ADC_CONV_DONE;
#else
    chSysLockFromISR();
    chEvtBroadcastFlagsI(&adc_evt, ADC_EVT_DONE);
    chSysUnlockFromISR();
#endif
}

	//adc error callback
static void adc_error_callback(ADCDriver *adcp, adcerror_t err) {
	(void)adcp;
    (void)err;
#ifdef MAG_ADC_POLLING_WAIT
	adc_conv_state = ADC_CONV_ERROR;
#else
    chSysLockFromISR();
    chEvtBroadcastFlagsI(&adc_evt, ADC_EVT_ERROR);
    chSysUnlockFromISR();
#endif
}

	//ADC read settings
static ADCConversionGroup adc_group_g0b1 = {
    false,
    1,
    &adc_end_callback,
    &adc_error_callback,
    0,
    ADC_TR_DISABLED,
    ADC_TR_DISABLED,
    ADC_TR_DISABLED,
    0,
    0,
    ADC_SAMPLING_RATE,
    0
};

	//init ADC pins
void init_adc_pins(void) {
	for (uint8_t i = 0; i < ARRAY_SIZE(adc_pins); i++) {
		palSetLineMode(adc_pins[i], PAL_MODE_INPUT_ANALOG);
	}
}

	//init ADC
void init_adc(void) {
		//ADC initial settings
	static const ADCConfig adc_config = {};
		//init ADC pins
	init_adc_pins();
		//ADC Launch
	adcStart(&ADCD1, &adc_config);
#ifndef MAG_ADC_POLLING_WAIT
		//init event_source
	chEvtObjectInit(&adc_evt);
    chEvtRegisterMask(&adc_evt, &adc_listener, ADC_EVT_MASK);
#endif
}

	//start adc conversion
void start_adc_conv(void) {
#ifdef MAG_ADC_POLLING_WAIT
	adc_conv_state = ADC_CONV_BUSY;
#else
    chEvtGetAndClearFlags(&adc_listener);
#endif
	
		//start adc conv
	adc_group_g0b1.chselr = 1U << adc_pin_to_channel(adc_pin);
	adcStartConversion(&ADCD1, &adc_group_g0b1, adc_buffer[buf_sel], SAMPLING_COUNT);
	
	buf_sel = !buf_sel; //switch
}

	//wait adc conversion complete, check status
void wait_adc_conv(void) {
#ifdef MAG_ADC_POLLING_WAIT
	uint32_t loop_count = 0;
	while (adc_conv_state == ADC_CONV_BUSY && loop_count < MAG_ADC_POLLING_WAIT_LOOP_LIMIT) {
		__asm volatile("nop");
		loop_count++;
	}
	adc_conv_ok = (adc_conv_state == ADC_CONV_DONE);
#else
	chEvtWaitAny(ADC_EVT_MASK);

	eventflags_t flags = chEvtGetAndClearFlags(&adc_listener);
	adc_conv_ok = ((flags & ADC_EVT_DONE) != 0U) && ((flags & ADC_EVT_ERROR) == 0U);
#endif
}

	//get prev adc conv OK/NG
bool adc_conv_is_ok(void){
	return adc_conv_ok;
}

	//some times been since last scan, set adc_conv_ok false
void set_adc_conv_ng(void){
	adc_conv_ok = false;
	adc_conv_state = ADC_CONV_IDLE;
}

	//get averaging value
uint16_t get_adc_value(void) {
#if SAMPLING_COUNT_EXP == 0
	return adc_buffer[buf_sel][0];
#else
	uint32_t sum = 0;
	for(int i = 0; i < SAMPLING_COUNT; i++){
		sum += adc_buffer[buf_sel][i];
	}
	return sum >> SAMPLING_COUNT_EXP;
#endif
}

uint16_t get_adc_value_pcb_cal(void) {
#if SAMPLING_COUNT_EXP == 0
	return adc_buffer[!buf_sel][0];
#else
	uint32_t sum = 0;
	for(int i = 0; i < SAMPLING_COUNT; i++){
		sum += adc_buffer[!buf_sel][i];
	}
	return sum >> SAMPLING_COUNT_EXP;
#endif
}
