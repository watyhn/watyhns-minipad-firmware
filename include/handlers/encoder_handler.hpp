#pragma once
#include <cstdint>
#include <Arduino.h>

#define ENCODER_PIN_A 2
#define ENCODER_PIN_B 3
#define ENCODER_PIN_SW 4
#define ENCODER_STEPS_PER_DETENT 4

enum class KnobMode : uint8_t {
    VOLUME = 0,
    RT_SENSITIVITY,
    ACTUATION,
    MODE_COUNT
};

namespace Knob {
    void init();
    int8_t readDetents();
    bool wasButtonPressed();
}
