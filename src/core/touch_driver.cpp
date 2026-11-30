#include "core/touch_driver.h"
#include "core/display_driver.h"
#include "core/power_manager.h"
#include <Wire.h>

#define GT911_CONFIG_X_MAX_REG 0x8048

static struct {
    uint16_t x;
    uint16_t y;
    bool pressed;
    bool was_pressed;
    bool waking_from_dim;
} touchPoint = {0, 0, false, false, false};

static DisplayDriver* display_instance = nullptr;
static uint8_t gt911_i2c_addr = GT911_ADDR;
static bool gt911_ready = false;
static uint16_t gt911_max_x = PANEL_WIDTH;
static uint16_t gt911_max_y = PANEL_HEIGHT;

static bool gt911ReadRegs(uint16_t reg, uint8_t* buf, size_t len) {
    Wire.beginTransmission(gt911_i2c_addr);
    Wire.write((uint8_t)(reg >> 8));
    Wire.write((uint8_t)(reg & 0xFF));
    if (Wire.endTransmission(false) != 0) {
        return false;
    }
    size_t got = Wire.requestFrom(gt911_i2c_addr, (uint8_t)len);
    if (got != len) {
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        buf[i] = Wire.read();
    }
    return true;
}

static bool gt911WriteReg(uint16_t reg, uint8_t val) {
    Wire.beginTransmission(gt911_i2c_addr);
    Wire.write((uint8_t)(reg >> 8));
    Wire.write((uint8_t)(reg & 0xFF));
    Wire.write(val);
    return Wire.endTransmission() == 0;
}

TouchDriver::TouchDriver() : indev(nullptr) {
}

bool TouchDriver::init(DisplayDriver* display) {
    Serial.println("Initializing GT911 touch controller (direct I2C)...");
    display_instance = display;

    Wire.begin(TOUCH_SDA, TOUCH_SCL);
    Wire.setClock(400000);
    Wire.setTimeOut(50);
    delay(20);

    gt911_ready = false;
    Wire.beginTransmission(GT911_ADDR);
    if (Wire.endTransmission() == 0) {
        gt911_i2c_addr = GT911_ADDR;
        gt911_ready = true;
    } else {
        Wire.beginTransmission(0x14);
        if (Wire.endTransmission() == 0) {
            gt911_i2c_addr = 0x14;
            gt911_ready = true;
        }
    }

    if (gt911_ready) {
        uint8_t cfg[4] = {0};
        if (gt911ReadRegs(GT911_CONFIG_X_MAX_REG, cfg, sizeof(cfg))) {
            uint16_t x_max = (uint16_t)cfg[0] | ((uint16_t)cfg[1] << 8);
            uint16_t y_max = (uint16_t)cfg[2] | ((uint16_t)cfg[3] << 8);
            if (x_max >= 200 && x_max <= 4096 && y_max >= 200 && y_max <= 4096) {
                gt911_max_x = x_max;
                gt911_max_y = y_max;
            }
        }

        Serial.printf("GT911 detected on SDA=%d, SCL=%d at 0x%02X (native range: %ux%u)\n",
                      TOUCH_SDA, TOUCH_SCL, gt911_i2c_addr, gt911_max_x, gt911_max_y);
        gt911WriteReg(GT911_POINT_INFO, 0x00);
    } else {
        Serial.printf("WARNING: GT911 not responding on SDA=%d, SCL=%d!\n",
                      TOUCH_SDA, TOUCH_SCL);
    }

    indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    Serial.println("Touch driver registered with LVGL");
    return true;
}

bool TouchDriver::readGT911(uint16_t* raw_x, uint16_t* raw_y, bool* has_new_data) {
    *has_new_data = false;
    if (!gt911_ready) {
        return false;
    }

    uint8_t status = 0;
    if (!gt911ReadRegs(GT911_POINT_INFO, &status, 1)) {
        return false;
    }

    if ((status & 0x80) == 0) {
        return false;
    }

    *has_new_data = true;
    uint8_t touches = status & 0x0F;
    bool pressed = false;

    if (touches > 0 && touches <= 5) {
        uint8_t data[6] = {0};
        if (gt911ReadRegs(GT911_POINT_1, data, sizeof(data))) {
            *raw_x = (uint16_t)data[1] | ((uint16_t)data[2] << 8);
            *raw_y = (uint16_t)data[3] | ((uint16_t)data[4] << 8);
            pressed = true;
        }
    }

    gt911WriteReg(GT911_POINT_INFO, 0x00);
    return pressed;
}

void TouchDriver::my_touchpad_read(lv_indev_t* indev, lv_indev_data_t* data) {
    uint16_t raw_x = 0;
    uint16_t raw_y = 0;
    bool has_new_data = false;

    bool pressed = readGT911(&raw_x, &raw_y, &has_new_data);

    if (has_new_data) {
        if (pressed) {
            uint16_t tx = raw_x;
            uint16_t ty = raw_y;
            if (tx >= gt911_max_x) tx = gt911_max_x - 1;
            if (ty >= gt911_max_y) ty = gt911_max_y - 1;

#if TOUCH_INVERT_X
            tx = (gt911_max_x - 1) - tx;
#endif
#if TOUCH_INVERT_Y
            ty = (gt911_max_y - 1) - ty;
#endif

            int32_t mapped_x = ((int32_t)tx * SCREEN_WIDTH) / gt911_max_x;
            int32_t mapped_y = ((int32_t)ty * SCREEN_HEIGHT) / gt911_max_y;

            if (mapped_x < 0) mapped_x = 0;
            if (mapped_x >= SCREEN_WIDTH) mapped_x = SCREEN_WIDTH - 1;
            if (mapped_y < 0) mapped_y = 0;
            if (mapped_y >= SCREEN_HEIGHT) mapped_y = SCREEN_HEIGHT - 1;

            if (display_instance && display_instance->getRotation() == 2) {
                mapped_x = (SCREEN_WIDTH - 1) - mapped_x;
                mapped_y = (SCREEN_HEIGHT - 1) - mapped_y;
            }

            touchPoint.x = (uint16_t)mapped_x;
            touchPoint.y = (uint16_t)mapped_y;
            touchPoint.pressed = true;
        } else {
            touchPoint.pressed = false;
        }
    }

    if (touchPoint.pressed && !touchPoint.was_pressed) {
        if (PowerManager::getCurrentState() != PowerManager::FULL_BRIGHTNESS) {
            touchPoint.waking_from_dim = true;
        }
        PowerManager::onUserActivity();
    }

    if (!touchPoint.pressed) {
        touchPoint.waking_from_dim = false;
    }

    touchPoint.was_pressed = touchPoint.pressed;

    if (touchPoint.pressed && !touchPoint.waking_from_dim) {
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = touchPoint.x;
        data->point.y = touchPoint.y;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}