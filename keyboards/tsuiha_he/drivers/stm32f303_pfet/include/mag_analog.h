#ifndef MAG_ANALOG_H
#define MAG_ANALOG_H

#include <stdint.h>
#include <stdbool.h>
#include "quantum.h"
#include "config.h"


/**mux**/

void init_mux(void);

/*row*/

void enable_row(uint8_t row);

void enable_row_without_wait(uint8_t row);

void disable_row(uint8_t row);

/*col*/

void enable_col(uint8_t col);

uint8_t adc_read_group_count(void);

uint8_t adc_read_group_slot_count(uint8_t group);

bool adc_read_group_slot_is_valid(uint8_t group, uint8_t slot);

uint8_t adc_read_group_col(uint8_t group, uint8_t slot);


/**adc**/

void init_adc(void);

void start_adc_conv(void);

void start_adc_group_conv(uint8_t group);

void wait_adc_conv(void);

bool adc_conv_is_ok(void);

void set_adc_conv_ng(void);

uint16_t get_adc_value(void);

uint16_t get_adc_group_value(uint8_t slot);

uint16_t get_adc_completed_group_value(uint8_t slot);

uint16_t get_adc_value_pcb_cal(void);

#endif
