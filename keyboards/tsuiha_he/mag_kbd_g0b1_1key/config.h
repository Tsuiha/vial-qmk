#ifndef CONFIG_H
#define CONFIG_H

/* Enable low-latency HE core path on he branch */
#define MAG_HE_LOW_LATENCY

/* Magnetic keyboard with STM32G0B1 by vial-qmk */

/* ADC connection mode */
#define FET_DIRECT_ADC_MODE

/* Single-key bring-up board */
#define ADC_PINS {A0}
#define ROW_POWER_PINS {A8}

/* Wait after enabling a P-FET row before starting ADC conversion */
#define ROW_POWER_SETTLE_US 100

/* Matrix size */
#define MATRIX_ROWS 1
#define MATRIX_COLS 1
#define MATRIX_SIZE (MATRIX_ROWS * MATRIX_COLS)


/*
 * ADC sampling time.
 * Shorter is faster, longer is more stable for high source impedance signals.
 */
#define ADC_SAMPLING_RATE ADC_SMPR_SMP1_19P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP1_3P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP1_7P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP1_12P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP1_1P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP1_39P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP1_79P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP1_160P5

/*
 * Hardware ADC oversampling is configured in mcuconf.h:
 *   MAG_ADC_HW_OVERSAMPLING_EXP 0..8
 *   0 = disabled, N = ADC hardware average of 2^N samples.
 *
 * Current default is 4: ADC hardware average of 16 samples.
 */

/* EECONFIG size */
#define EECONFIG_KB_DATA_SIZE 2048

/* Scan-rate check */
#define DEBUG_MATRIX_SCAN_RATE

#endif
