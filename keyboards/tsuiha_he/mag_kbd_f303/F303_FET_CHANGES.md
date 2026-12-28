# STM32F303 FET Parallel ADC Changes

This keyboard folder is the STM32F303 / P-FET row-power version derived from
`firmware_src_g0b1`.

## Added or Changed Files

- `keyboard.json`
  - Sets `keyboard_name` to `mag_kbd_f303`.
  - Sets `processor` to `STM32F303`.
  - Sets `board` to `GENERIC_STM32_F303XC`.
  - Uses a 2x15 layout that matches the current KiCad matrix size.
  - Matrix positions use firmware logical columns, not raw KiCad `c0`..`c14` net numbers.
- `config.h`
  - Enables `FET_DIRECT_ADC_MODE`.
  - Documents all STM32F303C LQFP48 ADC-capable pins used by this firmware.
  - Defines `ADC1_SLOT_PINS` through `ADC4_SLOT_PINS` so each ADC core's scan order can be changed from config.
  - Uses `ADC1_PINS(...)` through `ADC4_PINS(...)` wrappers for readable per-core pin lists.
  - Removes the flat `ADC_PINS` style because F303 pin/core/channel mapping needs to stay visible.
  - Defines active-low P-FET row pins `A8, A10`.
  - Sets `MATRIX_ROWS 2` and `MATRIX_COLS 15`.
  - Documents the KiCad `cnet` to firmware logical `col` conversion table.
  - Uses F303 ADC sampling macros such as `ADC_SMPR_SMP_19P5`.
  - Removes STM32G0 hardware oversampling assumptions.
- `mcuconf.h`
  - Enables `STM32_ADC_USE_ADC1` through `STM32_ADC_USE_ADC4`.
  - Leaves STM32F303 ADC oversampling disabled because this target does not use G0-style ADC CFGR2 oversampling.
- `src/mag_analog.c`
  - Replaces the single-ADC G0B1 path with STM32F303 ADC1/2/3/4 parallel conversion groups.
  - Builds ADC scan groups from the per-core pin lists instead of hardcoding the group table in C.
  - Maps logical matrix columns by ADC core order: all valid ADC1 pins, then ADC2, then ADC3, then ADC4.
  - Exposes completed-group averaged ADC values so matrix scanning can store compact row results instead of retaining DMA sample buffers.
  - Validates ADC pin count and pin/core compatibility during ADC init.
  - Keeps P-FET row power control active-low through ChibiOS `pal*Line` calls.
  - Provides compatibility single-column ADC calls for PCB calibration.
- `src/matrix.c`
  - Scans by ADC read group instead of simple column order.
  - Stores averaged ADC values for a whole row, then processes the previous row during the next row's P-FET settle time.
  - Keeps row 0 pre-enable/settle carry-over from the G0B1 version.
- `src/matrix.c`, `src/mag_utils.c`
  - Allows `PCB_CAL_PIN` and `SW_CAL_PIN` to be omitted for software-only calibration control.

## KiCad Pin Assumptions

- ADC columns:
  - `c0=A4` / ADC2_IN1
  - `c1=A5` / ADC2_IN2
  - `c2=A1` / ADC1_IN2
  - `c3=A2` / ADC1_IN3
  - `c4=A3` / ADC1_IN4
  - `c5=B15` / ADC4_IN5
  - `c6=B14` / ADC4_IN4
  - `c7=B13` / ADC3_IN5
  - `c8=B12` / ADC4_IN3
  - `c9=B2` / ADC2_IN12
  - `c10=B1` / ADC3_IN1
  - `c11=B0` / ADC3_IN12
  - `c12=A7` / ADC2_IN4
  - `c13=A6` / ADC2_IN3
  - `c14=A0` / ADC1_IN1
- Row P-FET gates:
  - `r0=A8`
  - `r1=A10`
- Control pins:
  - PCB calibration: `A9`
  - Switch calibration: `A14`
  - Sensitivity offset: `A15, B3, B4, B5, B6`
  - SOCD currently keeps two firmware pins: `B7, B8`

## Notes

- The KiCad data currently exposes 15 ADC column nets, not 16.
- The ADC group order is optimized to avoid using the same ADC core twice in one parallel conversion batch.
- Logical column order is independent from time order. This keeps KLE/QMK/Vial matrix assignment compact while preserving parallel ADC scans.
- KiCad `cnet` numbers are not the same as firmware logical columns because logical columns are ordered by ADC core.
- `keymap.c`, `vial.json`, and final physical layout still need to be aligned to the final key arrangement.
