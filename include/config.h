#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// Version
#define FLUIDTOUCH_VERSION "1.1.0"

// Display settings & Hardware-specific pin configurations
#ifdef HARDWARE_WAVESHARE_P4_7B
// Waveshare ESP32-P4-WIFI6-Touch-LCD-7B (native 1024x600 EK79007 MIPI-DSI + GT911)
#define SCREEN_WIDTH      1024
#define SCREEN_HEIGHT     600
#define PANEL_WIDTH       1024
#define PANEL_HEIGHT      600
#define DISPLAY_OFFSET_X  0
#define DISPLAY_OFFSET_Y  0

#define LCD_RST_PIN       33
#define LCD_BL_PIN        32
#define LCD_BL_ACTIVE_LOW 1     // LEDC invertiert für Waveshare 7B Backlight

#define TOUCH_SDA         7
#define TOUCH_SCL         8
#define TOUCH_RST         -1    // Nicht an einem ESP32-P4 GPIO angeschlossen
#define TOUCH_INT         -1    // Polling-Betrieb über I2C

// GT911 auf dem Waveshare 7B ist um 180° gedreht (X und Y invertieren)
#define TOUCH_INVERT_X    1
#define TOUCH_INVERT_Y    1

#elif defined(HARDWARE_ADVANCE)
// CrowPanel 7" Advance - per Elecrow example code
// https://www.elecrow.com/pub/wiki/ESP32_Display-7.0_inch%28Advance_Series%29wiki.html
#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 480

#define TOUCH_SDA  15
#define TOUCH_SCL  16
#define TOUCH_RST  -1  // Reset handled by STC8H1K28 microcontroller via I2C
#define TOUCH_INT  -1  // Not used

#else
// CrowPanel 7" Basic
#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 480

#define TOUCH_SDA  19
#define TOUCH_SCL  20
#define TOUCH_RST  38
#define TOUCH_INT  -1
#endif

// Touch controller I2C address
#define GT911_ADDR 0x5D

// GT911 register addresses
#define GT911_POINT_INFO  0x814E
#define GT911_POINT_1     0x814F
#define GT911_CONFIG_REG  0x8047
#define GT911_PRODUCT_ID  0x8140

// UI Layout constants
#define STATUS_BAR_HEIGHT 60
#define TAB_BUTTON_HEIGHT 60

// Display buffer configuration
#define BUFFER_LINES SCREEN_HEIGHT  // Full screen buffer for smooth rendering (PSRAM available)

// Timing constants
#define SPLASH_DURATION_MS 2500
#define LIMIT_SWITCH_HOLD_MS 500  // Duration to keep limit switch indicators visible after trigger clears

// Preferences namespaces
#define PREFS_NAMESPACE "fluidtouch"        // Machine configurations
#define PREFS_SYSTEM_NAMESPACE "ft_system"  // System flags (clean_shutdown, etc.)

// Screenshot server configuration (kann per -DENABLE_SCREENSHOT_SERVER=0 deaktiviert werden)
#ifndef ENABLE_SCREENSHOT_SERVER
#define ENABLE_SCREENSHOT_SERVER true
#endif

// SD Card Configuration
#ifdef HARDWARE_WAVESHARE_P4_7B
// Waveshare 7B nutzt 4-Bit SDMMC + GPIO 45 Power-MOSFET (LOW = AN) + LDO Kanal 4
#define SD_MMC_CLK  43
#define SD_MMC_CMD  44
#define SD_MMC_D0   39
#define SD_MMC_D1   40
#define SD_MMC_D2   41
#define SD_MMC_D3   42
#define SD_MMC_PWR  45

#define SD_MOSI     -1
#define SD_MISO     -1
#define SD_CLK      -1
#define SD_CS       -1
#elif defined(HARDWARE_ADVANCE)
// Advance: SPI mode SD card
#define SD_MOSI  6
#define SD_MISO  4
#define SD_CLK   5
#define SD_CS    0  // Not actually connected - CS tied to GND in hardware (per Elecrow example)
#else
// Basic: SPI mode SD card
#define SD_MOSI  11
#define SD_MISO  13
#define SD_CLK   12
#define SD_CS    10
#endif

// Upload Configuration
#define FLUIDNC_UPLOAD_PATH "/fluidtouch/uploads/"  // Automatically created if missing

#endif // CONFIG_H