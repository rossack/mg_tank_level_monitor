#include "utils.h"

#define CH0 0
#define ADC_READ_CH(ch) (adc_select_input(ch), adc_read())

float read_onboard_temperature() {

    /* 12-bit conversion, assume max value == ADC_VREF == 3.3 V */
    const float conversionFactor = 3.3f / (1 << 12);
    float adc = (float)ADC_READ_CH(4) * conversionFactor;
    float tempC = 27.0f - (adc - 0.706f) / 0.001721f;
    return tempC;
}

uint16_t get_adc_raw() {
    adc_select_input(CH0);
    return ADC_READ_CH(CH0);
}

float get_adc_voltage() {
    adc_select_input(CH0); // Select ADC input 0 (GPIO26)
    uint16_t raw = ADC_READ_CH(0); // Read the raw ADC value

    const float conversion_factor = 3.3f / (1 << 12);
    float voltage = raw * conversion_factor;
    return voltage;
}