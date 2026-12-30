#pragma once

// Grove Capacitive Moisture Sensor (analog). Connect only through the cable with the 3.3 V regulator.
class Soil {
public:
    explicit Soil(int pin) : pin_(pin) {}

    bool detect();  // true if a sensor drives the pin (an open pin follows the pull resistors)
    int readMv();   // average of 32 samples; higher = drier

private:
    int pin_;
};
