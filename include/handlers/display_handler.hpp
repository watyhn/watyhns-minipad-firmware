#pragma once
#include <Arduino.h>
#include "handlers/encoder_handler.hpp"

#define OLED_SDA_PIN 22
#define OLED_SCL_PIN 23

namespace Display {
    void init();
    void update(KnobMode mode);
}
