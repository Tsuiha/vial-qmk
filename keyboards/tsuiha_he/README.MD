# keyboards/tsuiha_he (he-v2 共通アーキテクチャ)

RP2040 / STM32G0B1 / STM32F303 の複数 MCU・回路方式を 1 つの共通 HE コアで扱う構成です（現行動作版はタグ `he-rev0` として保全）。

## ディレクトリ構成
- `common/` — MCU 非依存の共通 HE コア（`matrix.c`＋17 ファイル＋`mag_matrix_driver.h`＋`common.mk`）
  - 磁気位置算出・ラピッドトリガー・キャリブレーション・RawHID・LUT（`a2p_sqrt_lut.h`, `cal_sqrt_lut.h`）・マトリクス共通骨格
- `drivers/` — MCU・回路方式ごとのスキャンループ／ADC 層（`matrix_driver.c`, `mag_analog.c`, `include/mag_analog.h`）
  - `rp2040_mux/` — RP2040 + アナログ MUX 方式
  - `stm32g0b1_pfet/` — STM32G0B1 + P-FET 行電源制御 + HW オーバーサンプリング方式
  - `stm32f303_pfet/` — STM32F303 + P-FET 行電源制御 + ADC1–4 並列スキャン方式
- `<製品名>/` — 各製品固有の設定のみ（`config.h`, `rules.mk`, `keyboard.json`, `key_layout.c`, `keymaps/`）

## 新機種を追加するときの `rules.mk`
```makefile
TSUIHA_HE_DRIVER = rp2040_mux   # rp2040_mux | stm32g0b1_pfet | stm32f303_pfet
SRC += key_layout.c
include keyboards/tsuiha_he/common/common.mk
```

## ビルド例（QMK MSYS / MINGW64）
```bash
qmk compile -kb tsuiha_he/mag_kbd_rp2040 -km vial -j 8
qmk compile -kb tsuiha_he/mag_sw_tester -km vial -j 8
qmk compile -kb tsuiha_he/mag_kbd_g0b1 -km vial -j 8
qmk compile -kb tsuiha_he/mag_kbd_g0b1_1key -km vial -j 8
qmk compile -kb tsuiha_he/mag_kbd_f303 -km vial -j 8
```
