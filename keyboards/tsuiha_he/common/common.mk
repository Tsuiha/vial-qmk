# Shared HE core + MCU/circuit driver loader for tsuiha_he keyboards
TSUIHA_HE_ROOT := keyboards/tsuiha_he

ifeq ($(strip $(TSUIHA_HE_DRIVER)),)
    $(error TSUIHA_HE_DRIVER must be set (rp2040_mux | stm32g0b1_pfet | stm32f303_pfet))
endif

VPATH += $(TSUIHA_HE_ROOT)/common
VPATH += $(TSUIHA_HE_ROOT)/drivers/$(TSUIHA_HE_DRIVER)

EXTRAINCDIRS += $(TSUIHA_HE_ROOT)/common/include
EXTRAINCDIRS += $(TSUIHA_HE_ROOT)/drivers/$(TSUIHA_HE_DRIVER)/include

# Shared MCU-agnostic HE core
SRC += matrix.c
SRC += mag_cal.c
SRC += mag_config.c
SRC += mag_proc.c
SRC += mag_rawhid.c
SRC += mag_utils.c
SRC += mag_keycodes.c

# MCU / circuit-specific scan & analog driver
SRC += matrix_driver.c
SRC += mag_analog.c

LTO_ENABLE = yes
ANALOG_DRIVER_REQUIRED = yes
CONSOLE_ENABLE = no
RAW_ENABLE = yes
