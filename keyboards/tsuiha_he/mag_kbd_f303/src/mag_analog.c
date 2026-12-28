#include <stdint.h>
#include <stdbool.h>
#include "hal.h"
#include "ch.h"
#include "quantum.h"
#include "config.h"
#include "src/include/mag_analog.h"

#ifndef FET_DIRECT_ADC_MODE
#error "firmware_src_f303 is configured for STM32F303 FET_DIRECT_ADC_MODE only."
#endif

#ifndef ROW_POWER_PINS
#error "FET_DIRECT_ADC_MODE requires ROW_POWER_PINS."
#endif

#ifndef ROW_POWER_SETTLE_US
#define ROW_POWER_SETTLE_US 100
#endif

#ifndef SAMPLING_COUNT_EXP
#define SAMPLING_COUNT_EXP 4
#endif
#define SAMPLING_COUNT (1U << SAMPLING_COUNT_EXP)

#ifndef ADC_SAMPLING_RATE
#define ADC_SAMPLING_RATE ADC_SMPR_SMP_19P5
#endif


#ifndef MAG_ADC_POLLING_WAIT_LOOP_LIMIT
#define MAG_ADC_POLLING_WAIT_LOOP_LIMIT 10000
#endif

#define ADC_READ_SLOT_COUNT 4

#define ADC1_PIN_A0 A0
#define ADC1_PIN_A1 A1
#define ADC1_PIN_A2 A2
#define ADC1_PIN_A3 A3
#define ADC1_PIN_NO_PIN NO_PIN

#define ADC2_PIN_A4 A4
#define ADC2_PIN_A5 A5
#define ADC2_PIN_A6 A6
#define ADC2_PIN_A7 A7
#define ADC2_PIN_B2 B2
#define ADC2_PIN_NO_PIN NO_PIN

#define ADC3_PIN_B0 B0
#define ADC3_PIN_B1 B1
#define ADC3_PIN_B13 B13
#define ADC3_PIN_NO_PIN NO_PIN

#define ADC4_PIN_B12 B12
#define ADC4_PIN_B14 B14
#define ADC4_PIN_B15 B15
#define ADC4_PIN_NO_PIN NO_PIN

#define ADC1_PINS(...) {__VA_ARGS__}
#define ADC2_PINS(...) {__VA_ARGS__}
#define ADC3_PINS(...) {__VA_ARGS__}
#define ADC4_PINS(...) {__VA_ARGS__}

#ifndef ADC1_SLOT_PINS
#define ADC1_SLOT_PINS ADC1_PINS(NO_PIN)
#endif
#ifndef ADC2_SLOT_PINS
#define ADC2_SLOT_PINS ADC2_PINS(NO_PIN)
#endif
#ifndef ADC3_SLOT_PINS
#define ADC3_SLOT_PINS ADC3_PINS(NO_PIN)
#endif
#ifndef ADC4_SLOT_PINS
#define ADC4_SLOT_PINS ADC4_PINS(NO_PIN)
#endif

typedef enum {
    ADC_CONV_IDLE = 0,
    ADC_CONV_BUSY,
    ADC_CONV_DONE,
    ADC_CONV_ERROR,
} adc_conv_state_t;

static const pin_t row_power_pins[MATRIX_ROWS] = ROW_POWER_PINS;
static const pin_t adc1_slot_pins[] = ADC1_SLOT_PINS;
static const pin_t adc2_slot_pins[] = ADC2_SLOT_PINS;
static const pin_t adc3_slot_pins[] = ADC3_SLOT_PINS;
static const pin_t adc4_slot_pins[] = ADC4_SLOT_PINS;

static uint8_t selected_col;
static uint8_t prev_single_slot;
static volatile uint8_t active_mask;
static volatile uint8_t done_mask;
static volatile uint8_t error_mask;

static adcsample_t adc_buffer[2][ADC_READ_SLOT_COUNT][SAMPLING_COUNT];
static bool buf_sel = false;
static bool completed_buf_sel = false;
static volatile adc_conv_state_t adc_conv_state = ADC_CONV_IDLE;
static volatile bool adc_conv_ok = false;

static ADCConversionGroup adc_groups[ADC_READ_SLOT_COUNT] = {
    {
        .circular     = false,
        .num_channels = 1,
        .tr1          = ADC_TR_DISABLED,
        .tr2          = ADC_TR_DISABLED,
        .tr3          = ADC_TR_DISABLED,
        .sqr          = {ADC_SQR1_NUM_CH(1), 0, 0, 0},
    },
    {
        .circular     = false,
        .num_channels = 1,
        .tr1          = ADC_TR_DISABLED,
        .tr2          = ADC_TR_DISABLED,
        .tr3          = ADC_TR_DISABLED,
        .sqr          = {ADC_SQR1_NUM_CH(1), 0, 0, 0},
    },
    {
        .circular     = false,
        .num_channels = 1,
        .tr1          = ADC_TR_DISABLED,
        .tr2          = ADC_TR_DISABLED,
        .tr3          = ADC_TR_DISABLED,
        .sqr          = {ADC_SQR1_NUM_CH(1), 0, 0, 0},
    },
    {
        .circular     = false,
        .num_channels = 1,
        .tr1          = ADC_TR_DISABLED,
        .tr2          = ADC_TR_DISABLED,
        .tr3          = ADC_TR_DISABLED,
        .sqr          = {ADC_SQR1_NUM_CH(1), 0, 0, 0},
    },
};

static uint8_t adc_driver_slot(ADCDriver *adcp) {
    if (adcp == &ADCD1) return 0;
    if (adcp == &ADCD2) return 1;
    if (adcp == &ADCD3) return 2;
    if (adcp == &ADCD4) return 3;
    return 0xFF;
}

static uint8_t adc_core_slot_count(uint8_t slot) {
    switch (slot) {
        case 0: return ARRAY_SIZE(adc1_slot_pins);
        case 1: return ARRAY_SIZE(adc2_slot_pins);
        case 2: return ARRAY_SIZE(adc3_slot_pins);
        case 3: return ARRAY_SIZE(adc4_slot_pins);
        default: return 0;
    }
}

static pin_t adc_core_pin(uint8_t slot, uint8_t group) {
    switch (slot) {
        case 0: return group < ARRAY_SIZE(adc1_slot_pins) ? adc1_slot_pins[group] : NO_PIN;
        case 1: return group < ARRAY_SIZE(adc2_slot_pins) ? adc2_slot_pins[group] : NO_PIN;
        case 2: return group < ARRAY_SIZE(adc3_slot_pins) ? adc3_slot_pins[group] : NO_PIN;
        case 3: return group < ARRAY_SIZE(adc4_slot_pins) ? adc4_slot_pins[group] : NO_PIN;
        default: return NO_PIN;
    }
}

static ADCDriver *adc_core_driver(uint8_t slot) {
    switch (slot) {
        case 0: return &ADCD1;
        case 1: return &ADCD2;
        case 2: return &ADCD3;
        case 3: return &ADCD4;
        default: return NULL;
    }
}

static uint8_t adc_scan_group_count(void) {
    uint8_t count = 0;
    for (uint8_t slot = 0; slot < ADC_READ_SLOT_COUNT; slot++) {
        uint8_t slot_count = adc_core_slot_count(slot);
        if (count < slot_count) {
            count = slot_count;
        }
    }
    return count;
}

static uint8_t adc_core_channel(uint8_t slot, pin_t pin) {
    switch (slot) {
        case 0:
            switch (pin) {
                case A0: return 1;
                case A1: return 2;
                case A2: return 3;
                case A3: return 4;
                default: return 0xFF;
            }
        case 1:
            switch (pin) {
                case A4: return 1;
                case A5: return 2;
                case A6: return 3;
                case A7: return 4;
                case B2: return 12;
                default: return 0xFF;
            }
        case 2:
            switch (pin) {
                case B1:  return 1;
                case B13: return 5;
                case B0:  return 12;
                default: return 0xFF;
            }
        case 3:
            switch (pin) {
                case B12: return 3;
                case B14: return 4;
                case B15: return 5;
                default: return 0xFF;
            }
        default:
            return 0xFF;
    }
}

static bool adc_scan_slot_is_valid(uint8_t group, uint8_t slot) {
    pin_t pin = adc_core_pin(slot, group);
    return pin != NO_PIN;
}

static uint8_t adc_core_valid_pin_count(uint8_t slot) {
    uint8_t count = 0;

    for (uint8_t group = 0; group < adc_core_slot_count(slot); group++) {
        if (adc_core_pin(slot, group) != NO_PIN) {
            count++;
        }
    }

    return count;
}

static uint8_t adc_scan_col(uint8_t group, uint8_t slot) {
    uint8_t col = 0;

    for (uint8_t scan_slot = 0; scan_slot < slot; scan_slot++) {
        col += adc_core_valid_pin_count(scan_slot);
    }

    for (uint8_t scan_group = 0; scan_group < group; scan_group++) {
        if (adc_core_pin(slot, scan_group) != NO_PIN) {
            col++;
        }
    }

    return col;
}

static uint8_t adc_scan_pin_count(void) {
    uint8_t count = 0;
    for (uint8_t slot = 0; slot < ADC_READ_SLOT_COUNT; slot++) {
        count += adc_core_valid_pin_count(slot);
    }
    return count;
}

static void validate_adc_config(void) {
    if (adc_scan_pin_count() != MATRIX_COLS) {
        osalSysHalt("ADC pin count != MATRIX_COLS");
    }

    for (uint8_t group = 0; group < adc_scan_group_count(); group++) {
        for (uint8_t slot = 0; slot < ADC_READ_SLOT_COUNT; slot++) {
            pin_t pin = adc_core_pin(slot, group);
            if (pin != NO_PIN && adc_core_channel(slot, pin) == 0xFF) {
                osalSysHalt("invalid ADC core/pin");
            }
        }
    }
}

static void adc_end_callback(ADCDriver *adcp) {
    uint8_t slot = adc_driver_slot(adcp);
    if (slot < ADC_READ_SLOT_COUNT) {
        done_mask |= (1U << slot);
        if ((done_mask & active_mask) == active_mask) {
            adc_conv_state = ADC_CONV_DONE;
        }
    }
}

static void adc_error_callback(ADCDriver *adcp, adcerror_t err) {
    (void)err;
    uint8_t slot = adc_driver_slot(adcp);
    if (slot < ADC_READ_SLOT_COUNT) {
        error_mask |= (1U << slot);
    }
    adc_conv_state = ADC_CONV_ERROR;
}

static void configure_adc_group(ADCConversionGroup *group, uint8_t channel) {
    group->end_cb = &adc_end_callback;
    group->error_cb = &adc_error_callback;
#if SAMPLING_COUNT_EXP == 0
    group->cfgr = 0;
#else
    group->cfgr = ADC_CFGR_CONT;
#endif
    group->smpr[0] = 0;
    group->smpr[1] = 0;
    if (channel < 10) {
        group->smpr[0] = ADC_SAMPLING_RATE << (channel * 3);
    } else {
        group->smpr[1] = ADC_SAMPLING_RATE << ((channel - 10) * 3);
    }
    group->sqr[0] = ADC_SQR1_NUM_CH(1) | ADC_SQR1_SQ1_N(channel);
    group->sqr[1] = 0;
    group->sqr[2] = 0;
    group->sqr[3] = 0;
}

uint8_t adc_read_group_count(void) {
    return adc_scan_group_count();
}

uint8_t adc_read_group_slot_count(uint8_t group) {
    (void)group;
    return ADC_READ_SLOT_COUNT;
}

bool adc_read_group_slot_is_valid(uint8_t group, uint8_t slot) {
    return group < adc_scan_group_count() &&
           slot < ADC_READ_SLOT_COUNT &&
           adc_scan_slot_is_valid(group, slot);
}

uint8_t adc_read_group_col(uint8_t group, uint8_t slot) {
    return adc_scan_col(group, slot);
}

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
    selected_col = col;
}

void init_mux(void) {
    init_row_power();
}

void init_adc_pins(void) {
    for (uint8_t group = 0; group < adc_scan_group_count(); group++) {
        for (uint8_t slot = 0; slot < ADC_READ_SLOT_COUNT; slot++) {
            if (adc_read_group_slot_is_valid(group, slot)) {
                palSetLineMode(adc_core_pin(slot, group), PAL_MODE_INPUT_ANALOG);
            }
        }
    }
}

void init_adc(void) {
    static const ADCConfig adc_config = {0};
    validate_adc_config();
    init_adc_pins();
    adcStart(&ADCD1, &adc_config);
    adcStart(&ADCD2, &adc_config);
    adcStart(&ADCD3, &adc_config);
    adcStart(&ADCD4, &adc_config);
}

static void prepare_conversion(void) {
    done_mask = 0;
    error_mask = 0;
    adc_conv_state = ADC_CONV_BUSY;
}

void start_adc_group_conv(uint8_t group) {
    active_mask = 0;
    bool conv_buf_sel = buf_sel;
    prepare_conversion();

    for (uint8_t slot = 0; slot < ADC_READ_SLOT_COUNT; slot++) {
        if (!adc_read_group_slot_is_valid(group, slot)) continue;

        pin_t pin = adc_core_pin(slot, group);
        uint8_t channel = adc_core_channel(slot, pin);
        ADCDriver *driver = adc_core_driver(slot);
        configure_adc_group(&adc_groups[slot], channel);
        active_mask |= (1U << slot);
        adcStartConversion(driver, &adc_groups[slot], adc_buffer[conv_buf_sel][slot], SAMPLING_COUNT);
    }

    if (active_mask == 0) {
        adc_conv_state = ADC_CONV_DONE;
    }

    completed_buf_sel = conv_buf_sel;
    buf_sel = !buf_sel;
}

void start_adc_conv(void) {
    for (uint8_t group = 0; group < adc_scan_group_count(); group++) {
        for (uint8_t slot = 0; slot < ADC_READ_SLOT_COUNT; slot++) {
            if (adc_read_group_slot_is_valid(group, slot) && adc_scan_col(group, slot) == selected_col) {
                active_mask = (1U << slot);
                bool conv_buf_sel = buf_sel;
                prepare_conversion();
                pin_t pin = adc_core_pin(slot, group);
                uint8_t channel = adc_core_channel(slot, pin);
                ADCDriver *driver = adc_core_driver(slot);
                configure_adc_group(&adc_groups[slot], channel);
                adcStartConversion(driver, &adc_groups[slot], adc_buffer[conv_buf_sel][slot], SAMPLING_COUNT);
                prev_single_slot = slot;
                completed_buf_sel = conv_buf_sel;
                buf_sel = !buf_sel;
                return;
            }
        }
    }

    adc_conv_state = ADC_CONV_ERROR;
}

void wait_adc_conv(void) {
    uint32_t loop_count = 0;
    while (adc_conv_state == ADC_CONV_BUSY && loop_count < MAG_ADC_POLLING_WAIT_LOOP_LIMIT) {
        __asm volatile("nop");
        loop_count++;
    }
    adc_conv_ok = (adc_conv_state == ADC_CONV_DONE) && ((error_mask & active_mask) == 0);
}

bool adc_conv_is_ok(void) {
    return adc_conv_ok;
}

void set_adc_conv_ng(void) {
    adc_conv_ok = false;
    adc_conv_state = ADC_CONV_IDLE;
    done_mask = 0;
    error_mask = 0;
}

static uint16_t average_slot_value_from_buffer(bool read_buf_sel, uint8_t slot) {
#if SAMPLING_COUNT_EXP == 0
    return adc_buffer[read_buf_sel][slot][0];
#else
    uint32_t sum = 0;
    for (uint8_t i = 0; i < SAMPLING_COUNT; i++) {
        sum += adc_buffer[read_buf_sel][slot][i];
    }
    return sum >> SAMPLING_COUNT_EXP;
#endif
}

uint16_t get_adc_group_value(uint8_t slot) {
    return get_adc_completed_group_value(slot);
}

uint16_t get_adc_completed_group_value(uint8_t slot) {
    if (slot >= ADC_READ_SLOT_COUNT) return 0;
    return average_slot_value_from_buffer(completed_buf_sel, slot);
}

uint16_t get_adc_value(void) {
    return get_adc_completed_group_value(prev_single_slot);
}

uint16_t get_adc_value_pcb_cal(void) {
    return get_adc_completed_group_value(prev_single_slot);
}
