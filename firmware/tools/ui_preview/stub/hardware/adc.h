#pragma once
#include <stdint.h>
// pico SDK ADC of the simulated board (arduino_stub.cpp): adc_gpio_init() switches the pin to the
// ADC and its digital input buffer off (RP2350 erratum E9, sim::inputBufferEnabled).
void adc_init();
void adc_gpio_init(uint8_t pin);
void adc_select_input(uint8_t input);  // 0..3 = GP26..GP29
uint16_t adc_read();                     // 12 bit
