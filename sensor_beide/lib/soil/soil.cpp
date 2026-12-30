#include "soil.hpp"

#include <Arduino.h>
#include <driver/gpio.h>

bool Soil::detect() {
    const gpio_num_t gpio = static_cast<gpio_num_t>(pin_);
    readMv(); // Switches the pin to analog mode, which also clears the pull resistors

    gpio_pulldown_en(gpio);
    delay(100);
    const int down = readMv();
    gpio_pulldown_dis(gpio);

    gpio_pullup_en(gpio);
    delay(100);
    const int up = readMv();
    gpio_pullup_dis(gpio);

    // Measured: sensor 1936 / 2172 mV, open pin 1 / 3255 mV
    return up - down < 600 && up < 2600;
}

int Soil::readMv() {
    uint32_t sum = 0;
    for (int i = 0; i < 32; ++i) {
        sum += analogReadMilliVolts(pin_);
        delay(5);
    }
    return static_cast<int>(sum / 32);
}
