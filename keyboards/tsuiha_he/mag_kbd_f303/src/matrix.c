#include <stdint.h>
#include <stdbool.h>
#include "matrix.h"
#include "quantum.h"
#include "hal.h"
#include "ch.h"
#include "config.h"
#include "src/include/key_type.h"
#include "src/include/mag_analog.h"
#include "src/include/mag_config.h"
#include "src/include/mag_proc.h"
#include "src/include/mag_utils.h"
#include "src/include/mag_cal.h"
#include "src/include/mag_realtime.h"

#ifndef ROW_POWER_SETTLE_US
#define ROW_POWER_SETTLE_US 100
#endif

static matrix_row_t matrix[MATRIX_ROWS] = {0};
static uint8_t idx_valid_generation;
static bool first_row_prepared;
static bool saved_row_valid;
static uint8_t saved_row;
#if ROW_POWER_SETTLE_US > 0
static rtcnt_t first_row_prepared_at;
#endif
static key_states_t key_states[MATRIX_SIZE] = {0};
static uint16_t saved_adc_values[MATRIX_COLS];
static bool saved_adc_value_valid[MATRIX_COLS];


//param
static dyn_key_param_t  *dyn_param;
static dyn_key_param2_t *dyn_param2;
static ccl_key_param_t  *ccl_param;
static cal_key_param_t  *cal_param;
static uint8_t          *idx_valid;


//key event
static inline void press_key_event(uint8_t row, uint8_t col){
	matrix[row] |= (1UL << col);
	action_exec(MAKE_KEYEVENT(row, col, true));
	send_keyboard_report();
}

static inline void release_key_event(uint8_t row, uint8_t col){
	matrix[row] &= ~(1UL << col);
	action_exec(MAKE_KEYEVENT(row, col, false));
	send_keyboard_report();
}

static inline void reset_all_keys(void){
			//release all keys
	bool released = release_all_keys(key_states);
	if (released) send_keyboard_report();
		//init
	memset(matrix, 0, sizeof(matrix));
	memset(key_states, 0, sizeof(key_states));
	set_adc_conv_ng();
	saved_row_valid = false;
}

static inline void process_adc_value(uint8_t row, uint8_t col, uint16_t adc_value, uint16_t offset_value, bool *changed) {
	uint8_t idx = row * MATRIX_COLS + col;

	if (!idx_valid[idx]) return;

	key_states_t *st = &key_states[idx];
	st->adc_cur = adc_value;

	switch (mode_get()) {
		case MODE_INPUT: {
			st->pos_cur = calc_position(adc_value, &cal_param[idx]);
			key_event_t key_event = dyn_key_input(
				st,
				&dyn_param[idx],
				&dyn_param2[idx],
				offset_value
				);

			switch(key_event) {
				case KEY_EVENT_NONE:
					break;

				case KEY_EVENT_PRESS:
					any_key_ccl(key_states, &ccl_param[idx]);
					press_key_event(row, col);
					*changed = true;
					break;

				case KEY_EVENT_RELEASE:
					release_key_event(row, col);
					*changed = true;
					break;
			}
			break;
		}

		case MODE_CAL:
			calibrate_adc_range(adc_value, st);
			break;
	}
}

static inline void process_saved_row(uint16_t offset_value, bool *changed) {
	if (!saved_row_valid) return;

	for (uint8_t col = 0; col < MATRIX_COLS; col++) {
		if (!saved_adc_value_valid[col]) continue;

		process_adc_value(saved_row, col, saved_adc_values[col], offset_value, changed);
	}

	saved_row_valid = false;
}

static inline void clear_saved_adc_values(void) {
	memset(saved_adc_value_valid, 0, sizeof(saved_adc_value_valid));
}

static inline void scan_row_to_saved_values(uint8_t row) {
	clear_saved_adc_values();
	bool any_saved = false;

	for (uint8_t group = 0; group < adc_read_group_count(); group++) {
		start_adc_group_conv(group);
		wait_adc_conv();

		if (!adc_conv_is_ok()) continue;

		for (uint8_t slot = 0; slot < adc_read_group_slot_count(group); slot++) {
			if (!adc_read_group_slot_is_valid(group, slot)) continue;

			uint8_t col = adc_read_group_col(group, slot);
			if (col >= MATRIX_COLS) continue;

			saved_adc_values[col] = get_adc_completed_group_value(slot);
			saved_adc_value_valid[col] = true;
			any_saved = true;
		}
	}

	saved_row = row;
	saved_row_valid = any_saved;
}

#if ROW_POWER_SETTLE_US > 0
static inline void wait_row_settle_remaining(rtcnt_t prepared_at) {
	rtcnt_t required = US2RTC(REALTIME_COUNTER_CLOCK, ROW_POWER_SETTLE_US);
	rtcnt_t elapsed = chSysGetRealtimeCounterX() - prepared_at;
	if (elapsed < required) {
		chThdSleepMicroseconds(RTC2US(REALTIME_COUNTER_CLOCK, required - elapsed));
	}
}
#endif


//init
void matrix_init(void) {
	//mux standby
	init_mux();
	
	//adc standby
	init_adc();
	
	//direct pins standby
#ifdef PCB_CAL_PIN
	palSetLineMode(PCB_CAL_PIN, PAL_MODE_INPUT_PULLUP);
#endif
#ifdef SW_CAL_PIN
	palSetLineMode(SW_CAL_PIN, PAL_MODE_INPUT_PULLUP);
#endif
	init_offset_pins();
	init_socd_pins();
	
	//eeprom load, if eeprom NG -> init
	init_mag_config();
	
	//get param
	const mag_config_view_t *cfg = mag_config_get_view();
	dyn_param  = cfg->dyn;
	dyn_param2 = cfg->dyn2;
	ccl_param  = cfg->ccl;
	cal_param  = cfg->cal;
	idx_valid  = cfg->idx_valid;

	//get const
	idx_valid_generation = mag_config_get_idx_valid_generation();
	saved_row_valid = false;
		
	//wait directpins standby (min 2ms)
	chThdSleepMilliseconds(5);
	
#ifdef PCB_CAL_PIN
	if (!palReadLine(PCB_CAL_PIN)) {
		run_pcb_calibration();
	}
#endif
}

//main
uint8_t matrix_scan(void) {
	
	bool changed = false;
	bool calibrated = false;

	uint8_t current_idx_valid_generation = mag_config_get_idx_valid_generation();
	if (idx_valid_generation != current_idx_valid_generation) {
		reset_all_keys();
		idx_valid_generation = current_idx_valid_generation;
	}

/**----mode switch event----**/
	switch (mode_update()) {
		case MODE_EVENT_NONE://keep current mode
			break;
		
		case MODE_EVENT_ENTER_CAL: /*----enter calibration mode----*/
			reset_all_keys();
			break; /*----enter calibration mode----*/
			
		case MODE_EVENT_EXIT_CAL: /*----exit calibration mode----*/
				//calc cal param
				calibrated = finalize_calibration(key_states,dyn_param,cal_param);
				//set cal param
			if (calibrated) {
				save_cal_param();
				save_header();
			}
				//init
			memset(key_states, 0, sizeof(key_states));
			saved_row_valid = false;
			set_adc_conv_ng();
			break; /*----exit calibration mode----*/
			
	}/**----mode switch event----**/
	
/**----sensi offset btn----**/
	uint16_t offset_value = offset_update();
	
	
/**----socd btn----**/
		static uint8_t socd_mode_prev = 0xFF;
		uint8_t socd_mode_cur = get_socd_mode();
		
		if(socd_mode_prev != socd_mode_cur || ccl_is_enabled() != (socd_mode_cur != 0)){
			socd_mode_prev = socd_mode_cur;
			update_socd(socd_mode_prev);
		}
	
	
	
	
		//matrix loop
	for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
/**----row----**/
#if ROW_POWER_SETTLE_US > 0
		rtcnt_t row_prepared_at;
#endif

		if (row == 0 && first_row_prepared) {
			first_row_prepared = false;
#if ROW_POWER_SETTLE_US > 0
			row_prepared_at = first_row_prepared_at;
#endif
		} else {
			enable_row_without_wait(row);
#if ROW_POWER_SETTLE_US > 0
			row_prepared_at = chSysGetRealtimeCounterX();
#endif
		}

		process_saved_row(offset_value, &changed);

#if ROW_POWER_SETTLE_US > 0
		wait_row_settle_remaining(row_prepared_at);
#endif

		scan_row_to_saved_values(row);
			
		disable_row(row);
		
		
	}/**----row----**/

	enable_row_without_wait(0);
#if ROW_POWER_SETTLE_US > 0
	first_row_prepared_at = chSysGetRealtimeCounterX();
#endif

	process_saved_row(offset_value, &changed);

	first_row_prepared = true;
	
    return changed; //any key state changed?
}

matrix_row_t matrix_get_row(uint8_t row) {
	return matrix[row];
}

int16_t mag_realtime_get_d_cur(uint8_t idx) {
	if (idx >= MATRIX_SIZE) return 0;
	int32_t value = key_states[idx].pos_cur;
	if (value > INT16_MAX) return INT16_MAX;
	if (value < INT16_MIN) return INT16_MIN;
	return (int16_t)value;
}

uint16_t mag_realtime_get_adc_cur(uint8_t idx) {
	if (idx >= MATRIX_SIZE) return 0;
	return key_states[idx].adc_cur;
}

void matrix_get_calibration_live(uint8_t start_idx, uint8_t count, uint8_t *data) {
	for (uint8_t i = 0; i < count; i++) {
		uint8_t idx = start_idx + i;
		const key_states_t *st = &key_states[idx];
		uint16_t y_cur = st->adc_cur;
		uint16_t y_min = st->pos_ref < 0 ? 0 : (uint16_t)st->pos_ref;
		uint16_t y_max = st->pos_cur < 0 ? 0 : (uint16_t)st->pos_cur;
		uint8_t *dst = &data[i * 6];
		dst[0] = (y_cur >> 8) & 0xFF;
		dst[1] = y_cur & 0xFF;
		dst[2] = (y_min >> 8) & 0xFF;
		dst[3] = y_min & 0xFF;
		dst[4] = (y_max >> 8) & 0xFF;
		dst[5] = y_max & 0xFF;
	}
}

void matrix_print(void) {
	
}
