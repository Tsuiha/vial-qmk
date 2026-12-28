#include <stdint.h>
#include <stdbool.h>
#include "ch.h"
#include "config.h"
#include "mag_analog.h"
#include "mag_utils.h"
#include "mag_matrix_driver.h"

#ifndef ROW_POWER_SETTLE_US
#define ROW_POWER_SETTLE_US 100
#endif

static uint8_t last_idx;
static bool first_row_prepared;
#if ROW_POWER_SETTLE_US > 0
static systime_t first_row_prepared_at;
#endif

#if ROW_POWER_SETTLE_US > 0
static inline void wait_first_row_settle_if_needed(void) {
    sysinterval_t required = TIME_US2I(ROW_POWER_SETTLE_US);
    sysinterval_t elapsed = chTimeDiffX(first_row_prepared_at, chVTGetSystemTimeX());
    if (elapsed < required) {
        chThdSleepMicroseconds(TIME_I2US(required - elapsed));
    }
}
#endif

void mag_matrix_driver_init(void) {
    last_idx = get_last_valid_index();
    first_row_prepared = false;
}

void mag_matrix_driver_reset(void) {
    last_idx = get_last_valid_index();
}

void mag_matrix_driver_scan(const uint8_t *idx_valid, uint16_t offset_value, bool *changed) {
    uint8_t prev_idx = last_idx;
    uint8_t prev_row = prev_idx / MATRIX_COLS;
    uint8_t prev_col = prev_idx % MATRIX_COLS;

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        if (row == 0 && first_row_prepared) {
            first_row_prepared = false;
#if ROW_POWER_SETTLE_US > 0
            wait_first_row_settle_if_needed();
#endif
        } else {
            enable_row(row);
        }

        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            uint8_t idx = row * MATRIX_COLS + col;
            if (!idx_valid[idx]) continue;

            enable_col(col);
            start_adc_conv();

            if (adc_conv_is_ok()) {
                uint16_t adc_value = get_adc_value();
                mag_matrix_process_sample(prev_row, prev_col, adc_value, offset_value, changed);
            }

            prev_idx = idx;
            prev_row = prev_idx / MATRIX_COLS;
            prev_col = prev_idx % MATRIX_COLS;

            wait_adc_conv();
        }

        disable_row(row);
    }

    enable_row_without_wait(0);
#if ROW_POWER_SETTLE_US > 0
    first_row_prepared_at = chVTGetSystemTimeX();
#endif
    first_row_prepared = true;
}
