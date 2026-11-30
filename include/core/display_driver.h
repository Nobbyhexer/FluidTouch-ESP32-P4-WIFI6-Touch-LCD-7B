#ifndef DISPLAY_DRIVER_H
#define DISPLAY_DRIVER_H

#include <Arduino.h>
#include <lvgl.h>
#include "config.h"

#ifdef HARDWARE_WAVESHARE_P4_7B
#include <esp_lcd_mipi_dsi.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_ldo_regulator.h>
#endif

class DisplayDriver {
public:
    DisplayDriver();

    bool init();

    lv_display_t* getDisplay() const { return disp; }
    void setBacklight(uint8_t brightness_percent);
    void setBacklightOn();
    void setBacklightOff();
    void powerDown();

    void setRotation(uint8_t rotation);
    uint8_t getRotation() const;

#ifdef HARDWARE_WAVESHARE_P4_7B
    esp_lcd_panel_handle_t getPanelHandle() const { return panel_handle; }
#endif

private:
    lv_display_t* disp;
    lv_color_t* disp_draw_buf;
    lv_color_t* disp_draw_buf2;
    uint8_t current_rotation;

#ifdef HARDWARE_WAVESHARE_P4_7B
    esp_ldo_channel_handle_t ldo_mipi_phy;
    esp_lcd_dsi_bus_handle_t dsi_bus;
    esp_lcd_panel_io_handle_t dbi_io;
    esp_lcd_panel_handle_t panel_handle;
#endif

    static void my_disp_flush(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map);
};

#endif // DISPLAY_DRIVER_H