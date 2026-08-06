
#include "DimmerModule.h"
#include <Arduino.h>

#if defined(ESP32)
#include "esp_timer.h"
#endif
#if defined(__AVR__)
#include <avr/interrupt.h>
#endif

volatile bool zeroCrossDetected = false;
volatile unsigned long dimmerDelay = 0;
DimmerModule* instance = nullptr;

#if defined(ESP8266) 
void ICACHE_RAM_ATTR onTimerISR() {
    if (instance != nullptr && zeroCrossDetected) {
        digitalWrite(instance->_dimmerPin, HIGH);
        delayMicroseconds(10);
        digitalWrite(instance->_dimmerPin, LOW);
        zeroCrossDetected = false;
    }
}

void ICACHE_RAM_ATTR DimmerModule::ISR_ZeroCross(void* arg) {
    zeroCrossDetected = true;
    timer1_write(dimmerDelay);
}

void DimmerModule::begin() {
    pinMode(_dimmerPin, OUTPUT);
    pinMode(_zeroCrossPin, INPUT);
    attachInterruptArg(digitalPinToInterrupt(_zeroCrossPin), ISR_ZeroCross, this, RISING);
    timer1_attachInterrupt(onTimerISR);
    timer1_enable(TIM_DIV16, TIM_EDGE, TIM_SINGLE);
    timer1_write(8000);
}

#elif defined(ESP32) 
void IRAM_ATTR DimmerModule::onTimerISR(void* arg) {
    if (instance != nullptr && zeroCrossDetected) {
        digitalWrite(instance->_dimmerPin, HIGH);
        delayMicroseconds(10);
        digitalWrite(instance->_dimmerPin, LOW);
        zeroCrossDetected = false;
    }
}

void IRAM_ATTR DimmerModule::ISR_ZeroCross() {
    zeroCrossDetected = true;
    if (instance != nullptr) {
        esp_timer_start_once(instance->timer, dimmerDelay);
    }
}

void DimmerModule::begin() {
    pinMode(_dimmerPin, OUTPUT);
    pinMode(_zeroCrossPin, INPUT);
    attachInterrupt(digitalPinToInterrupt(_zeroCrossPin), ISR_ZeroCross, RISING);
    
    const esp_timer_create_args_t timerArgs = {
        .callback = &DimmerModule::onTimerISR,
        .arg = nullptr,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "dimmer_timer"
    };
    esp_timer_create(&timerArgs, &timer);
}

#elif defined(__AVR__) 

ISR(TIMER1_COMPA_vect) {
    if (instance != nullptr && zeroCrossDetected) {
        digitalWrite(instance->_dimmerPin, HIGH);
        delayMicroseconds(10);
        digitalWrite(instance->_dimmerPin, LOW);
        zeroCrossDetected = false;
    }
}

void DimmerModule::ISR_ZeroCross() {
    zeroCrossDetected = true;
    OCR1A = dimmerDelay;
    TCNT1 = 0;
}

void DimmerModule::begin() {
    pinMode(_dimmerPin, OUTPUT);
    pinMode(_zeroCrossPin, INPUT);
    cli();  
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    OCR1A = 100;
    TCCR1B |= (1 << WGM12);
    
    #if defined(__AVR_ATmega2560__) 
        TCCR1B |= (1 << CS11);
    #elif defined(__AVR_ATmega32U4__)  
        TCCR1B |= (1 << CS11);
    #else  
        TCCR1B |= (1 << CS11);
    #endif
    
    TIMSK1 |= (1 << OCIE1A);
    sei();
    attachInterrupt(digitalPinToInterrupt(_zeroCrossPin), ISR_ZeroCross, RISING);
}
#endif

DimmerModule::DimmerModule(int dimmerPin, int zeroCrossPin) {
    _dimmerPin = dimmerPin;
    _zeroCrossPin = zeroCrossPin;
    _power = 0;
    instance = this;
}

void DimmerModule::setPower(int userPercentage) {
    userPercentage = constrain(userPercentage, 0, 100);
    int dimmerPower;

#if defined(ESP8266)
    dimmerPower = map(userPercentage, 0, 100, 30, 60);
    dimmerPower = constrain(dimmerPower, 30, 60);
    
    if (dimmerPower <= 32) {
        _power = 0;
        dimmerDelay = 70000;
    } else {
        _power = dimmerPower;
        dimmerDelay = map(dimmerPower, 0, 100, 41000, 400);
    }
#elif defined(ESP32)
    dimmerPower = map(userPercentage, 0, 100, 30, 75);
    dimmerPower = constrain(dimmerPower, 30, 75);
    
    if (dimmerPower <= 22) {
        _power = 0;
        dimmerDelay = 70000;
    } else {
        _power = dimmerPower;
        dimmerDelay = map(dimmerPower, 0, 100, 10000, 1000);
    }
#elif defined(__AVR__)
    dimmerPower = map(userPercentage, 0, 100, 40, 68);
    dimmerPower = constrain(dimmerPower, 40, 68);
    
    if (dimmerPower == 40) {
        _power = 0;
        dimmerDelay = 30000;  
    } else {
        _power = dimmerPower;
        dimmerDelay = map(dimmerPower, 0, 100, 20000, 500);
    }
#endif
}

int DimmerModule::getPower() {
    return _power;
}