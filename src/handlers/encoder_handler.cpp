#include "handlers/encoder_handler.hpp"

namespace Knob {
    static volatile int8_t raw_delta = 0;
    static uint8_t prev_state = 0;

    static bool last_btn_state = HIGH;
    static uint32_t last_debounce_ms = 0;

    static const int8_t transition_table[16] = {
        0, -1,  1,  0,
        1,  0,  0, -1,
       -1,  0,  0,  1,
        0,  1, -1,  0
    };

    static void isr() {
        uint8_t current_state = (digitalRead(ENCODER_PIN_A) << 1) | digitalRead(ENCODER_PIN_B);
        uint8_t index = (prev_state << 2) | current_state;
        raw_delta += transition_table[index];
        prev_state = current_state;
    }

    void init() {
        pinMode(ENCODER_PIN_A, INPUT_PULLUP);
        pinMode(ENCODER_PIN_B, INPUT_PULLUP);
        pinMode(ENCODER_PIN_SW, INPUT_PULLUP);

        prev_state = (digitalRead(ENCODER_PIN_A) << 1) | digitalRead(ENCODER_PIN_B);

        attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_A), isr, CHANGE);
        attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_B), isr, CHANGE);
    }

    int8_t readDetents() {
        noInterrupts();
        int8_t clicks = raw_delta / ENCODER_STEPS_PER_DETENT;
        if (clicks != 0) {
            raw_delta %= ENCODER_STEPS_PER_DETENT;
        }
        interrupts();
        return clicks;
    }

    bool wasButtonPressed() {
        bool reading = digitalRead(ENCODER_PIN_SW);
        bool triggered = false;

        if (reading != last_btn_state && (millis() - last_debounce_ms) > 50) {
            last_debounce_ms = millis();
            if (reading == LOW) {
                triggered = true;
            }
            last_btn_state = reading;
        }
        return triggered;
    }
}
