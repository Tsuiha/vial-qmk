#ifndef CONFIG_H
#define CONFIG_H

/* Enable low-latency HE core path on he branch */
#define MAG_HE_LOW_LATENCY

/* Magnetic keyboard with STM32F303 by vial-qmk */

/* ADC connection mode */
#define FET_DIRECT_ADC_MODE

/*
 * STM32F303C LQFP48 ADC-capable pins in QMK pin names.
 *
 * ADC1 candidates:
 *   A0=ADC1_IN1, A1=ADC1_IN2, A2=ADC1_IN3, A3=ADC1_IN4
 * ADC2 candidates:
 *   A4=ADC2_IN1, A5=ADC2_IN2, A6=ADC2_IN3, A7=ADC2_IN4, B2=ADC2_IN12
 * ADC3 candidates:
 *   B1=ADC3_IN1, B13=ADC3_IN5, B0=ADC3_IN12
 * ADC4 candidates:
 *   B12=ADC4_IN3, B14=ADC4_IN4, B15=ADC4_IN5
 *
 * Matrix index definition:
 *   row = P-FET row index
 *   col = logical ADC column index
 *   idx = row * MATRIX_COLS + col
 *
 * ADC scan definition:
 *   scan group = one time step inside a row scan
 *   slot       = ADC core slot in the scan group, ordered ADC1, ADC2, ADC3, ADC4
 *   col        = compact logical column index counted by ADC core order
 *
 * The ADC scan group/slot layout is only a read schedule. It does not change
 * the external matrix shape, which remains row x col.
 *
 * Parallel ADC scan slots for KiCad stm32f303_eco.
 *
 * Each ADCn_SLOT_PINS list is ordered by scan group.
 * In scan group 0, the firmware reads the first element of ADC1/2/3/4 lists.
 * In scan group 1, it reads the second element, and so on.
 *
 * Logical col is assigned by concatenating valid pins in ADC core order:
 *   ADC1_SLOT_PINS -> first columns, then ADC2, then ADC3, then ADC4.
 * With the definitions below:
 *   A0,A1,A2,A3        -> col0..3
 *   A4,A5,A6,A7,B2     -> col4..8
 *   B0,B1,B13          -> col9..11
 *   B12,B14,B15        -> col12..14
 *
 * KiCad c-net to firmware col mapping:
 *   c0->col4,  c1->col5,  c2->col1,  c3->col2,  c4->col3
 *   c5->col14, c6->col13, c7->col11, c8->col12, c9->col8
 *   c10->col10, c11->col9, c12->col7, c13->col6, c14->col0
 *
 * This keeps MATRIX_COLS equal to the number of used ADC pins, while the
 * actual scan still runs in parallel by group: group0 reads ADC1[0], ADC2[0],
 * ADC3[0], ADC4[0] at the same time.
 *
 * Use ADCn_PINS(...). Invalid pin/core combinations are checked during ADC
 * init and halt with "invalid ADC core/pin".
 * If an ADC core is unused, omit its ADCn_SLOT_PINS definition or define it
 * as ADCn_PINS(NO_PIN). Do not use ADCn_PINS() with empty parentheses.
 * Use NO_PIN inside a list to skip that core for that scan group.
 */
#define ADC1_SLOT_PINS ADC1_PINS(A0, A1, A2, A3)
#define ADC2_SLOT_PINS ADC2_PINS(A4, A5, A6, A7, B2)
#define ADC3_SLOT_PINS ADC3_PINS(B0, B1, B13)
#define ADC4_SLOT_PINS ADC4_PINS(B12, B14, B15)

/* Row power pins for P-FET gates: active low */
#define ROW_POWER_PINS {A8, A10}

/* Wait after enabling a P-FET row before starting ADC conversion */
#define ROW_POWER_SETTLE_US 100

/* Matrix size */
#define MATRIX_ROWS 2
#define MATRIX_COLS 15
#define MATRIX_SIZE (MATRIX_ROWS * MATRIX_COLS)

/*  optional( software-only control) */
/* Calibration trigger pins*/
#define PCB_CAL_PIN A9
#define SW_CAL_PIN A14

/* Sensitivity offset stage pins */
#define SENSI_OFFSET_PINS {A15, B3, B4, B5, B6}

/* Cancel enable slide switch: pin0 = disabled, pin1 = enabled */
#define SOCD_PINS {B7, B8}


/* Software ADC averaging: 4 means 16 DMA samples averaged in firmware */
#define SAMPLING_COUNT_EXP 4

/*
 * ADC sampling time.
 * Shorter is faster, longer is more stable for high source impedance signals.
 */
#define ADC_SAMPLING_RATE ADC_SMPR_SMP_19P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP_1P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP_2P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP_4P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP_7P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP_61P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP_181P5
// #define ADC_SAMPLING_RATE ADC_SMPR_SMP_601P5

/*
 * STM32F303 ADC does not provide the STM32G0-style hardware oversampling
 * used by firmware_src_g0b1, so this target uses SAMPLING_COUNT_EXP for
 * software averaging.
 */

/* EECONFIG size */
#define EECONFIG_KB_DATA_SIZE 2048

/* Scan-rate check */
#define DEBUG_MATRIX_SCAN_RATE


#endif
