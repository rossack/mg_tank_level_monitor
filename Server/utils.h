#pragma once
#include <stdint.h>
#include <stddef.h>
#include "hardware/gpio.h"
#include "hardware/adc.h"

#ifdef __cplusplus
extern "C" {
#endif

extern float read_onboard_temperature();
extern uint16_t get_adc_raw();
extern float get_adc_voltage();


#ifdef __cplusplus
}
#endif
