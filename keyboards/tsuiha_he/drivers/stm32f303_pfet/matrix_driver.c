#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "ch.h"
#include "config.h"
#include "mag_analog.h"
#include "mag_matrix_driver.h"

#ifndef ROW_POWER_SETTLE_US
#define ROW_POWER_SETTLE_US 100
#endif

static bool first_row_prepared;
static bool saved_row_valid;
static uint8_t saved_row;
#if ROW_POWER_SETTLE_US > 0
static rtcnt_t first_row_prepared_at;
#endif
static uint16_t saved_adc_values[MATRIX_COLS];
static bool saved_adc_value_valid[MATRIX_COLS];

static inline void process_saved_row(uint16_t offset_value, bool *changed) {
    if (!saved_row_valid) return;

    for (uint8_t col = 0; col < MATRIX_COLS; col++) {
        if (!saved_adc_value_valid[col]) continue;
        mag_matrix_process_sample(saved_row, col, saved_adc_values[col], offset_value, changed);
    }

    saved_row_valid = false;
}

static inline void scan_row_to_saved_values(uint8_t row) {
    memset(saved_adc_value_valid, 0, sizeof(saved_adc_value_valid));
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

void mag_matrix_driver_init(void) {
    first_row_prepared = false;
    saved_row_valid = false;
}

void mag_matrix_driver_reset(void) {
    saved_row_valid = false;
}

void mag_matrix_driver_scan(const uint8_t *idx_valid, uint16_t offset_value, bool *changed) {
    (void)idx_valid;

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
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

        process_saved_row(offset_value, changed);

#if ROW_POWER_SETTLE_US > 0
        wait_row_settle_remaining(row_prepared_at);
#endif

        scan_row_to_saved_values(row);
        disable_row(row);
    }

    enable_row_without_wait(0);
#if ROW_POWER_SETTLE_US > 0
    first_row_prepared_at = chSysGetRealtimeCounterX();
#endif

    process_saved_row(offset_value, changed);
    first_row_prepared = true;
}
