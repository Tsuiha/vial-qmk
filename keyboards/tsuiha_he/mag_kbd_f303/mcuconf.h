#pragma once

#include_next <mcuconf.h>

/*
 * STM32F303 ADC setup.
 *
 * This target uses ADC1/2/3/4 independently so one channel per ADC core can
 * be converted in parallel. STM32F303 does not use the STM32G0 CFGR2 hardware
 * oversampling setup from firmware_src_g0b1.
 */
#undef STM32_ADC_USE_ADC1
#define STM32_ADC_USE_ADC1 TRUE

#undef STM32_ADC_USE_ADC2
#define STM32_ADC_USE_ADC2 TRUE

#undef STM32_ADC_USE_ADC3
#define STM32_ADC_USE_ADC3 TRUE

#undef STM32_ADC_USE_ADC4
#define STM32_ADC_USE_ADC4 TRUE
