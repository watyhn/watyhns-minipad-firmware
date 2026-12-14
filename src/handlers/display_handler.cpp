#include "handlers/display_handler.hpp"
#include "config/configuration_controller.hpp"
#include <Wire.h>
#include <U8g2lib.h>

static U8G2 u8g2;
static bool oled_connected = false;

// Custom U8g2 byte callback locked strictly to Wire1 (GP22 SDA / GP23 SCL)
static uint8_t u8x8_byte_wire1(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr) {
    switch (msg) {
        case U8X8_MSG_BYTE_SEND: {
            uint8_t *data = (uint8_t *)arg_ptr;
            while (arg_int > 0) {
                Wire1.write(*data++);
                arg_int--;
            }
            break;
        }
        case U8X8_MSG_BYTE_INIT:
            // Wire1 is already initialized in Display::init()
            break;
        case U8X8_MSG_BYTE_SET_DC:
            break;
        case U8X8_MSG_BYTE_START_TRANSFER:
            Wire1.beginTransmission(u8x8_GetI2CAddress(u8x8) >> 1);
            break;
        case U8X8_MSG_BYTE_END_TRANSFER:
            Wire1.endTransmission();
            break;
        default:
            return 0;
    }
    return 1;
}

namespace Display {
    void init() {
        // Lock Wire1 to GP22 (SDA) and GP23 (SCL) with internal pull-ups at 100 kHz
        Wire1.setSDA(OLED_SDA_PIN);
        Wire1.setSCL(OLED_SCL_PIN);
        Wire1.begin();
        Wire1.setClock(100000);
        Wire1.setTimeout(50);

        // Verify OLED responds at 0x3C before initializing U8g2
        Wire1.beginTransmission(0x3C);
        if (Wire1.endTransmission() != 0) {
            return;
        }

        oled_connected = true;

        // If pixels look shifted/garbled, swap ssd1306 for sh1106 in the function name below:
        // u8g2_Setup_sh1106_i2c_128x64_noname_f(u8g2.getU8g2(), U8G2_R0, u8x8_byte_wire1, u8x8_gpio_and_delay_arduino);
        u8g2_Setup_ssd1306_i2c_128x64_noname_f(u8g2.getU8g2(), U8G2_R0, u8x8_byte_wire1, u8x8_gpio_and_delay_arduino);
        u8g2.setI2CAddress(0x3C << 1);
        u8g2.begin();
        u8g2.setContrast(255);

        update(KnobMode::VOLUME);
    }

    void update(KnobMode mode) {
        if (!oled_connected) return;

        u8g2.clearBuffer();

        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.setCursor(0, 14);
        if (mode == KnobMode::VOLUME) {
            u8g2.print("MODE: VOLUME");
        } else if (mode == KnobMode::RT_SENSITIVITY) {
            u8g2.print("MODE: RT SENS");
        } else if (mode == KnobMode::ACTUATION) {
            u8g2.print("MODE: ACTUATION");
        }

        u8g2.drawHLine(0, 18, 128);

        auto& cfg = ConfigController.config.heKeys[0];
        float rt_mm = cfg.rapidTriggerUpSensitivity / 100.0f;
        float act_mm = cfg.lowerHysteresis / 100.0f;

        char buf[32];
        u8g2.setFont(u8g2_font_7x14_tr);

        snprintf(buf, sizeof(buf), "RT:  %.2f mm", rt_mm);
        u8g2.drawStr(0, 38, buf);

        snprintf(buf, sizeof(buf), "Act: %.2f mm", act_mm);
        u8g2.drawStr(0, 56, buf);

        u8g2.sendBuffer();
    }
}
