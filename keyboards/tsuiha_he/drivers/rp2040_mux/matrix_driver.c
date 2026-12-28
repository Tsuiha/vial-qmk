#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "mag_analog.h"
#include "mag_utils.h"
#include "mag_matrix_driver.h"

static uint8_t last_idx;

void mag_matrix_driver_init(void) {
    last_idx = get_last_valid_index();
}

void mag_matrix_driver_reset(void) {
    last_idx = get_last_valid_index();
}

void mag_matrix_driver_scan(const uint8_t *idx_valid, uint16_t offset_value, bool *changed) {
    uint8_t prev_idx = last_idx;
    uint8_t prev_row = prev_idx / MATRIX_COLS;
    uint8_t prev_col = prev_idx % MATRIX_COLS;

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        enable_row(row);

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
}
