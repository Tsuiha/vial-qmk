#ifndef CONFIG_H
#define CONFIG_H

/* Enable low-latency HE core path on he branch */
#define MAG_HE_LOW_LATENCY

/* Magnetic keyboard with STM32G0B1 by vial-qmk */

/* ADC connection mode */
#define FET_DIRECT_ADC_MODE

/*
 * STM32G0B1RC usable ADC pins in QMK pin names:
 * A0, A1, A2, A3, A4, A5, A6, A7,
 * B0, B1, B2, B10, B11, B12,
 * C4, C5
 *
 * ADC_PINS is column order in FET_DIRECT_ADC_MODE.
 */
#define ADC_PINS {A0, A1, A2, A3, A4, A5, A6, A7, B0, B1, B2, B10, B11, B12, C4, C5}

/* Row power pins for P-FET gates: active low */
#define ROW_POWER_PINS {A8, A10, B13, B14, B15}

/* Wait after enabling a P-FET row before starting ADC conversion */
#define ROW_POWER_SETTLE_US 100

/* Matrix size */
#define MATRIX_ROWS 5
#define MATRIX_COLS 16
#define MATRIX_SIZE (MATRIX_ROWS * MATRIX_COLS)

/*  optional( software-only control) */
/* Calibration trigger pins: comment out either pin for software-only control */
#define PCB_CAL_PIN A9
#define SW_CAL_PIN A14

/* Sensitivity offset stage pins */
#define SENSI_OFFSET_PINS {A15, B3, B4, B5, B6}

/* Cancel enable slide switch: pin0 = disabled, pin1 = enabled */
#define SOCD_PINS {B7, B8}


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
