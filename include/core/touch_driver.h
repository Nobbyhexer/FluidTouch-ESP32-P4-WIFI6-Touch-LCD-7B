#ifndef TOUCH_DRIVER_H
#define TOUCH_DRIVER_H

#include <Arduino.h>
#include <lvgl.h>
#include "config.h"

class DisplayDriver;

class TouchDriver {
public:
    TouchDriver();

    bool init(DisplayDriver* display);
    lv_indev_t* getIndev() const { return indev; }

private:
    lv_indev_t* indev;

    static bool readGT911(uint16_t* raw_x, uint16_t* raw_y, bool* has_new_data);
    static void my_touchpad_read(lv_indev_t* indev, lv_indev_data_t* data);
};

#endif // TOUCH_DRIVER_H