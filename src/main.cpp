#include <Arduino.h>
#include <EEPROM.h>
#include <Keyboard.h>
#include "config/configuration_controller.hpp"
#include "handlers/keys/he_key.hpp"
#include "handlers/serial_handler.hpp"
#include "handlers/key_handler.hpp"
#include "definitions.hpp"
#include "handlers/encoder_handler.hpp"
#include "handlers/display_handler.hpp"

void applyKnobAction(KnobMode mode, int8_t steps);
KnobMode current_mode = KnobMode::VOLUME;

char active_knob_key = 0;
uint32_t knob_key_release_ms = 0;

void updateKnobKeyRelease() {
    if (active_knob_key != 0 && millis() >= knob_key_release_ms) {
        Keyboard.release(active_knob_key);
        Keyboard.sendReport();
        active_knob_key = 0;
    }
}


void setup()
{
    EEPROM.begin(1024);
    ConfigController.loadConfig();

    Serial.begin(115200);
    Keyboard.begin();
    Keyboard.setAutoReport(false);

    analogReadResolution(ANALOG_RESOLUTION);

    for(int i = 0; i < DIGITAL_KEYS; i++)
        pinMode(DIGITAL_PIN(i), INPUT_PULLUP);

    rp2040.enableDoubleResetBootloader();
}

void loop()
{
    KeyHandler.handle();
    updateKnobKeyRelease();
}

void setup1() {
    Knob::init();
    Display::init();
}

void loop1() {
    if (Knob::wasButtonPressed()) {
        uint8_t next = (static_cast<uint8_t>(current_mode) + 1) % static_cast<uint8_t>(KnobMode::MODE_COUNT);
        current_mode = static_cast<KnobMode>(next);
        Display::update(current_mode);
    }

    int8_t steps = Knob::readDetents();
    if (steps != 0) {
        applyKnobAction(current_mode, steps);
        if (current_mode != KnobMode::VOLUME) {
            Display::update(current_mode);
        }
    }
}



void serialEvent()
{
    while(Serial.available() > 0)
    {
        char input[SERIAL_INPUT_BUFFER_SIZE];
        const size_t length = Serial.readBytesUntil('\n', input, SERIAL_INPUT_BUFFER_SIZE);
        input[length] = '\0';

        SerialHandler.handleSerialInput(input);
    }
}

void applyKnobAction(KnobMode mode, int8_t steps) {
    Serial.printf("Knob steps: %d | Mode: %d\n", steps, (int)mode);

    if (mode == KnobMode::VOLUME) {
        // Release any previous knob key if still held
        if (active_knob_key != 0) {
            Keyboard.release(active_knob_key);
        }

        active_knob_key = (steps > 0) ?  KEY_F14 : KEY_F15;
        Keyboard.press(active_knob_key);
        Keyboard.sendReport();
        knob_key_release_ms = millis() + 1; // Non-blocking 5 ms hold
    }
    else if (mode == KnobMode::RT_SENSITIVITY) {
        for (uint8_t i = 0; i < HE_KEYS; i++) {
            auto& cfg = ConfigController.config.heKeys[i];
            int32_t next_rt = constrain((int32_t)cfg.rapidTriggerUpSensitivity + (steps * 5), 5, 200);
            cfg.rapidTriggerUpSensitivity = next_rt;
            cfg.rapidTriggerDownSensitivity = next_rt;
        }
    }
    else if (mode == KnobMode::ACTUATION) {
        for (uint8_t i = 0; i < HE_KEYS; i++) {
            auto& cfg = ConfigController.config.heKeys[i];
            int32_t next_lh = constrain((int32_t)cfg.lowerHysteresis + (steps * 10), 20, 380);
            cfg.lowerHysteresis = next_lh;
            cfg.upperHysteresis = next_lh + 20;
        }
    }
}
