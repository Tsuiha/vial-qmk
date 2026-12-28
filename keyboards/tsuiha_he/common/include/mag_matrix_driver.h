#ifndef MAG_MATRIX_DRIVER_H
#define MAG_MATRIX_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

/* Provided by common/matrix.c */
void mag_matrix_process_sample(
    uint8_t row,
    uint8_t col,
    uint16_t adc_value,
    uint16_t offset_value,
    bool *changed
);

/* Implemented by each MCU/circuit driver (drivers/<driver>/matrix_driver.c) */
void mag_matrix_driver_init(void);
void mag_matrix_driver_reset(void);
void mag_matrix_driver_scan(
    const uint8_t *idx_valid,
    uint16_t offset_value,
    bool *changed
);

#endif
