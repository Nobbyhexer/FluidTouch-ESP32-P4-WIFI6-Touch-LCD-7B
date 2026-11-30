#include "core/display_driver.h"
#include "esp_lcd_ek79007.h"
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <esp_cache.h>
#include <esp_heap_caps.h>
#include <esp_idf_version.h>
#include <esp_lcd_mipi_dsi.h>
#include <string.h>

#ifdef HARDWARE_WAVESHARE_P4_7B

#define BL_LEDC_TIMER LEDC_TIMER_1
#define BL_LEDC_CH    LEDC_CHANNEL_1

static uint16_t* s_dpi_fb = nullptr;
static bool s_bl_ledc_ready = false;

static void syncRangeC2M(const void* start_ptr, size_t byte_len) {
    if (!start_ptr || byte_len == 0) {
        return;
    }
    const uintptr_t align = 128;
    uintptr_t raw_addr = (uintptr_t)start_ptr;
    uintptr_t aligned_addr = raw_addr & ~(align - 1);
    size_t head_pad = (size_t)(raw_addr - aligned_addr);
    size_t aligned_len = ((byte_len + head_pad + align - 1) / align) * align;

    esp_cache_msync(
        (void*)aligned_addr,
        aligned_len,
        ESP_CACHE_MSYNC_FLAG_DIR_C2M
    );
}

static void fillDpiFramebuffer(uint16_t rgb565_color) {
    if (!s_dpi_fb) {
        return;
    }
    size_t total_pixels = (size_t)PANEL_WIDTH * PANEL_HEIGHT;
    for (size_t i = 0; i < total_pixels; i++) {
        s_dpi_fb[i] = rgb565_color;
    }
    syncRangeC2M(s_dpi_fb, total_pixels * sizeof(uint16_t));
}

static esp_err_t initBacklightLedc() {
    if (s_bl_ledc_ready) {
        return ESP_OK;
    }

    ledc_channel_config_t bl_ch = {};
    bl_ch.gpio_num = (gpio_num_t)LCD_BL_PIN;
    bl_ch.speed_mode = LEDC_LOW_SPEED_MODE;
    bl_ch.channel = BL_LEDC_CH;
    bl_ch.intr_type = LEDC_INTR_DISABLE;
    bl_ch.timer_sel = BL_LEDC_TIMER;
    bl_ch.duty = 0;
    bl_ch.hpoint = 0;
    bl_ch.flags.output_invert = LCD_BL_ACTIVE_LOW ? 1 : 0;

    ledc_timer_config_t bl_timer = {};
    bl_timer.speed_mode = LEDC_LOW_SPEED_MODE;
    bl_timer.duty_resolution = LEDC_TIMER_10_BIT;
    bl_timer.timer_num = BL_LEDC_TIMER;
    bl_timer.freq_hz = 5000;
    bl_timer.clk_cfg = LEDC_AUTO_CLK;

    esp_err_t err = ledc_timer_config(&bl_timer);
    if (err != ESP_OK) {
        return err;
    }
    err = ledc_channel_config(&bl_ch);
    if (err != ESP_OK) {
        return err;
    }

    s_bl_ledc_ready = true;
    return ESP_OK;
}

DisplayDriver::DisplayDriver()
    : disp(nullptr),
      disp_draw_buf(nullptr),
      disp_draw_buf2(nullptr),
      current_rotation(0),
      ldo_mipi_phy(nullptr),
      dsi_bus(nullptr),
      dbi_io(nullptr),
      panel_handle(nullptr) {
}

bool DisplayDriver::init() {
    Serial.println("Initializing Waveshare ESP32-P4-7B via esp_lcd_ek79007 (Native 1024x600)...");
    s_dpi_fb = nullptr;

    esp_err_t err = initBacklightLedc();
    if (err != ESP_OK) {
        Serial.printf("ERROR: Backlight LEDC init failed: %s\n", esp_err_to_name(err));
        return false;
    }
    setBacklightOff();

    esp_ldo_channel_config_t ldo_cfg = {};
    ldo_cfg.chan_id = 3;
    ldo_cfg.voltage_mv = 2500;
    err = esp_ldo_acquire_channel(&ldo_cfg, &ldo_mipi_phy);
    if (err != ESP_OK) {
        Serial.printf("ERROR: Failed to enable MIPI DSI PHY LDO: %s\n", esp_err_to_name(err));
        return false;
    }

    esp_lcd_dsi_bus_config_t bus_cfg = EK79007_PANEL_BUS_DSI_2CH_CONFIG();
    err = esp_lcd_new_dsi_bus(&bus_cfg, &dsi_bus);
    if (err != ESP_OK) {
        Serial.printf("ERROR: esp_lcd_new_dsi_bus failed: %s\n", esp_err_to_name(err));
        return false;
    }

    esp_lcd_dbi_io_config_t dbi_cfg = EK79007_PANEL_IO_DBI_CONFIG();
    err = esp_lcd_new_panel_io_dbi(dsi_bus, &dbi_cfg, &dbi_io);
    if (err != ESP_OK) {
        Serial.printf("ERROR: esp_lcd_new_panel_io_dbi failed: %s\n", esp_err_to_name(err));
        return false;
    }

    esp_lcd_dpi_panel_config_t dpi_cfg = {};
    dpi_cfg.virtual_channel = 0;
    dpi_cfg.dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT;
    dpi_cfg.dpi_clock_freq_mhz = 52;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
    dpi_cfg.in_color_format = LCD_COLOR_FMT_RGB565;
#else
    dpi_cfg.pixel_format = LCD_COLOR_PIXEL_FORMAT_RGB565;
#endif
    dpi_cfg.num_fbs = 1;
    dpi_cfg.video_timing.h_size = PANEL_WIDTH;
    dpi_cfg.video_timing.v_size = PANEL_HEIGHT;
    dpi_cfg.video_timing.hsync_pulse_width = 10;
    dpi_cfg.video_timing.hsync_back_porch = 160;
    dpi_cfg.video_timing.hsync_front_porch = 160;
    dpi_cfg.video_timing.vsync_pulse_width = 1;
    dpi_cfg.video_timing.vsync_back_porch = 23;
    dpi_cfg.video_timing.vsync_front_porch = 12;
    dpi_cfg.flags.use_dma2d = false;

    ek79007_vendor_config_t vendor_cfg = {};
    vendor_cfg.init_cmds = nullptr;
    vendor_cfg.init_cmds_size = 0;
    vendor_cfg.mipi_config.dsi_bus = dsi_bus;
    vendor_cfg.mipi_config.dpi_config = &dpi_cfg;
    vendor_cfg.mipi_config.lane_num = 2;

    esp_lcd_panel_dev_config_t panel_dev_cfg = {};
    panel_dev_cfg.reset_gpio_num = LCD_RST_PIN;
    panel_dev_cfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    panel_dev_cfg.bits_per_pixel = 16;
    panel_dev_cfg.vendor_config = &vendor_cfg;

    err = esp_lcd_new_panel_ek79007(dbi_io, &panel_dev_cfg, &panel_handle);
    if (err != ESP_OK) {
        Serial.printf("ERROR: esp_lcd_new_panel_ek79007 failed: %s\n", esp_err_to_name(err));
        return false;
    }

    err = esp_lcd_panel_reset(panel_handle);
    if (err != ESP_OK) {
        Serial.printf("ERROR: esp_lcd_panel_reset failed: %s\n", esp_err_to_name(err));
        return false;
    }

    err = esp_lcd_panel_init(panel_handle);
    if (err != ESP_OK) {
        Serial.printf("ERROR: esp_lcd_panel_init failed: %s\n", esp_err_to_name(err));
        return false;
    }

    void* fb_ptr = nullptr;
    err = esp_lcd_dpi_panel_get_frame_buffer(panel_handle, 1, &fb_ptr);
    if (err != ESP_OK || !fb_ptr) {
        Serial.printf("ERROR: esp_lcd_dpi_panel_get_frame_buffer failed: %s\n", esp_err_to_name(err));
        return false;
    }
    s_dpi_fb = (uint16_t*)fb_ptr;
    Serial.printf("DPI framebuffer acquired at %p\n", s_dpi_fb);

    fillDpiFramebuffer(0x0000);
    setBacklight(100);

    uint32_t buf_lines = BUFFER_LINES;
    uint32_t buf_bytes = (uint32_t)SCREEN_WIDTH * buf_lines * sizeof(uint16_t);

    disp_draw_buf = (lv_color_t*)heap_caps_aligned_alloc(128, buf_bytes, MALLOC_CAP_SPIRAM);
    disp_draw_buf2 = (lv_color_t*)heap_caps_aligned_alloc(128, buf_bytes, MALLOC_CAP_SPIRAM);

    if (!disp_draw_buf) {
        Serial.println("ERROR: Failed to allocate LVGL PSRAM draw buffer!");
        return false;
    }

    lv_init();
    disp = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(disp, my_disp_flush);
    lv_display_set_buffers(disp, disp_draw_buf, disp_draw_buf2, buf_bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_user_data(disp, this);

    Serial.println("Waveshare P4-7B EK79007 display initialized successfully (Native 1024x600)");
    return true;
}

void DisplayDriver::my_disp_flush(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
    DisplayDriver* self = (DisplayDriver*)lv_display_get_user_data(disp);
    if (!self || !s_dpi_fb) {
        lv_display_flush_ready(disp);
        return;
    }

    const int x1 = area->x1;
    const int y1 = area->y1;
    const int x2 = area->x2;
    const int y2 = area->y2;
    const int w = x2 - x1 + 1;
    const int h = y2 - y1 + 1;
    const uint16_t* src = (const uint16_t*)px_map;

    int sync_y_start = 0;
    int sync_y_end = 0;

    if (self->current_rotation == 2) {
        for (int row = 0; row < h; row++) {
            int dst_y = (PANEL_HEIGHT - 1) - (y1 + row);
            uint16_t* dst_row = s_dpi_fb + (size_t)dst_y * PANEL_WIDTH;
            const uint16_t* src_row = src + (size_t)row * w;
            for (int col = 0; col < w; col++) {
                int dst_x = (PANEL_WIDTH - 1) - (x1 + col);
                dst_row[dst_x] = src_row[col];
            }
        }
        sync_y_start = (PANEL_HEIGHT - 1) - y2;
        sync_y_end   = (PANEL_HEIGHT - 1) - y1 + 1;
    } else {
        for (int row = 0; row < h; row++) {
            uint16_t* dst = s_dpi_fb + (size_t)(y1 + row) * PANEL_WIDTH + x1;
            memcpy(dst, src + (size_t)row * w, (size_t)w * sizeof(uint16_t));
        }
        sync_y_start = y1;
        sync_y_end   = y2 + 1;
    }

    if (sync_y_end > sync_y_start) {
        uint16_t* row_start = s_dpi_fb + (size_t)sync_y_start * PANEL_WIDTH;
        size_t row_bytes = (size_t)(sync_y_end - sync_y_start) * PANEL_WIDTH * sizeof(uint16_t);
        syncRangeC2M(row_start, row_bytes);
    }

    lv_display_flush_ready(disp);
}

void DisplayDriver::setBacklight(uint8_t brightness_percent) {
    if (brightness_percent > 100) {
        brightness_percent = 100;
    }
    if (initBacklightLedc() != ESP_OK) {
        return;
    }

    uint32_t duty = (1023U * brightness_percent) / 100U;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, BL_LEDC_CH, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BL_LEDC_CH);
    Serial.printf("Backlight set to: %d%% (duty=%lu)\n", brightness_percent, (unsigned long)duty);
}

void DisplayDriver::setBacklightOn() {
    setBacklight(100);
}

void DisplayDriver::setBacklightOff() {
    setBacklight(0);
}

void DisplayDriver::powerDown() {
    Serial.println("DisplayDriver: Powering down display for deep sleep...");
    setBacklightOff();
}

void DisplayDriver::setRotation(uint8_t rotation) {
    if (rotation != 0 && rotation != 2) {
        Serial.printf("Invalid rotation %d, must be 0 or 2\n", rotation);
        return;
    }
    current_rotation = rotation;
    if (disp) {
        lv_obj_invalidate(lv_screen_active());
    }
    Serial.printf("Display rotation set to %d degrees\n", rotation * 90);
}

uint8_t DisplayDriver::getRotation() const {
    return current_rotation;
}

#endif // HARDWARE_WAVESHARE_P4_7B