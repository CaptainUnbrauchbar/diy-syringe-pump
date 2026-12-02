#pragma once
#include <stdint.h>
#include <Arduino.h>
enum { GPIO_FUNC_SPI = 1, GPIO_FUNC_UART = 2, GPIO_FUNC_I2C = 3, GPIO_FUNC_PWM = 4,
       GPIO_FUNC_SIO = 5, GPIO_FUNC_PIO0 = 6, GPIO_FUNC_PIO1 = 7, GPIO_FUNC_NULL = 31 };
inline uint8_t gpio_get_function(uint8_t) { return GPIO_FUNC_SIO; }
inline bool gpio_get(uint8_t pin) { return digitalRead(pin) != 0; }
inline bool gpio_get_out_level(uint8_t pin) { return digitalRead(pin) != 0; }
inline bool gpio_is_dir_out(uint8_t) { return true; }
inline void gpio_put(uint8_t pin, bool v) { digitalWrite(pin, v ? 1 : 0); }
void gpio_set_input_enabled(uint8_t pin, bool enabled);  // arduino_stub.cpp, see sim::inputBufferEnabled
void gpio_disable_pulls(uint8_t pin);
