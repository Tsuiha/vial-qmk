# STM32G0B1 FET Direct ADC Changes

This keyboard folder is the STM32G0B1 / P-FET row-power version derived from the RP2040 magnetic keyboard firmware.

## Added or Changed Files

- `keyboard.json`
  - Sets `processor` to `STM32G0B1`.
  - Sets `board` to `GENERIC_STM32_G0B1XB`.
  - Sets `bootloader` to `stm32-dfu`.
  - Fixes JSON syntax so QMK can parse it.
- `config.h`
  - Enables `FET_DIRECT_ADC_MODE`.
  - Defines 16 direct ADC columns for STM32G0B1.
  - Defines active-low P-FET row gate pins with `ROW_POWER_PINS`.
  - Defines `ROW_POWER_SETTLE_US 100` for P-FET row power settling.
  - Sets `SAMPLING_COUNT_EXP 0` to disable software ADC averaging.
  - Updates matrix size to `MATRIX_ROWS 5` and `MATRIX_COLS 16`.
  - Documents the hardware ADC oversampling setting location.
- `mcuconf.h`
  - Overrides `STM32_ADC_USE_ADC1` to `TRUE`.
  - Adds `MAG_ADC_HW_OVERSAMPLING_EXP`, default `4`, for STM32G0B1 ADC hardware 16-sample averaging.
  - Applies oversampling through `STM32_ADC_ADC1_CFGR2`.
- `src/mag_analog.c`
  - Removes RP2040/mux compatibility from this keyboard target.
  - Selects rows by pulling P-FET gates low.
  - Selects columns by changing the STM32G0B1 ADC channel.
  - Uses `adcStartConversion()` with ChibiOS ADC conversion buffers instead of `analogReadPin()`.
  - Aligns `ADCConversionGroup` initialization with ChibiOS STM32 ADCv5 fields.
  - Uses ChibiOS `pal*Line` GPIO calls for row P-FET control instead of QMK GPIO wrappers.
  - Adds `enable_row_without_wait()` for pre-enabling row 0 across QMK task time.
- `src/matrix.c`
  - Pre-enables row 0 after each full scan, then uses QMK task time between scans as row 0 settle time.
  - Verifies row 0 has settled for `ROW_POWER_SETTLE_US` with `chSysGetRealtimeCounterX()` and waits only the remaining time if needed.
- `src/matrix.c`, `src/mag_utils.c`
  - Uses ChibiOS `palReadLine()` and `palSetLineMode()` for direct switch GPIOs instead of QMK GPIO wrappers.
  - Allows `PCB_CAL_PIN` and `SW_CAL_PIN` to be omitted for software-only calibration control.

## Low Latency Notes

- This version keeps the existing conversion pipeline style: select key, start ADC conversion, process the previous conversion.
- A 100us default settle wait is inserted immediately after enabling a P-FET row using `chThdSleepMicroseconds()`, allowing RTOS idle/USB interrupt handling instead of a polled busy wait.
- Row 0 is pre-enabled at the end of each matrix scan, so QMK task time between scans also acts as row 0 settle time; the next scan still enforces the full settle duration before ADC conversion starts.
- `analogReadPin()` is intentionally not used because it is synchronous and too slow for this firmware.
- ADC input selection is done by updating `ADCConversionGroup.chselr` before `adcStartConversion()`.
- Hardware ADC oversampling can reduce noise, but each conversion takes `2^N` ADC samples when enabled.

## Current Pin Assumptions

- ADC columns: `A0, A1, A2, A3, A4, A5, A6, A7, B0, B1, B2, B10, B11, B12, C4, C5`
- Row P-FET gates: `A8, A10, B13, B14, B15`
- These should be checked against the final STM32G0B1 schematic before hardware bring-up.
