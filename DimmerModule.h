
#ifndef DIMMER_MODULE_H
#define DIMMER_MODULE_H

#include <Arduino.h>

#if defined(ESP32)
#include "esp_timer.h"
#endif


class DimmerModule {
public:
    DimmerModule(int dimmerPin, int zeroCrossPin);
    void begin();
    void setPower(int userPercentage);
    int getPower();
    int _dimmerPin;
    int _zeroCrossPin;

private:
    int _power;

#if defined(ESP8266)
    static void ICACHE_RAM_ATTR ISR_ZeroCross(void* arg);
#elif defined(__AVR__)
    static void ISR_ZeroCross();
#elif defined(ESP32)
    static void IRAM_ATTR ISR_ZeroCross();
    static void IRAM_ATTR onTimerISR(void* arg);
    esp_timer_handle_t timer;
#endif
};

#endif