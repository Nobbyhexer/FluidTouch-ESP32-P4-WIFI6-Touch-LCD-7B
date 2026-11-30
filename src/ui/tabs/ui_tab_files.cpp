#include "ui/tabs/ui_tab_files.h"
#include "ui/ui_theme.h"
#include "ui/ui_tabs.h"
#include "ui/upload_manager.h"
#include "core/usb_storage.h"
#include "network/fluidnc_client.h"
#include "network/xmodem_sender.h"
#include "config.h"
#include <Arduino.h>
#include <algorithm>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <dirent.h>
#include <sys/stat.h>
#ifdef HARDWARE_WAVESHARE_P4_7B
#include <SD_MMC.h>
#define SD_FS SD_MMC
#else
#include <SD.h>
#include <SPI.h>
#define SD_FS SD
#endif

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const FILES_FONT_TOP     = &lv_font_montserrat_20;
static const lv_font_t *const FILES_FONT_STATUS  = &lv_font_montserrat_18;
static const lv_font_t *const FILES_FONT_ROW     = &lv_font_montserrat_22;
static const lv_font_t *const FILES_FONT_ROW_BTN = &lv_font_montserrat_20;
static const lv_font_t *const FILES_FONT_ICON    = &lv_font_montserrat_22;

static constexpr int TOP_CTRL_H       = 54;
static constexpr int DD_W             = 210;
static constexpr int BTN_REFRESH_X    = 228;
static constexpr int BTN_REFRESH_W    = 150;
static constexpr int BTN_UP_X         = 390;
static constexpr int BTN_UP_W         = 120;
static constexpr int PATH_X           = 528;
static constexpr int PATH_Y           = 6;
static constexpr int PATH_W           = 465;
static constexpr int STATUS_Y         = 34;

static constexpr int FILES_LIST_Y     = 72;
static constexpr int FILES_LIST_W     = 994;
static constexpr int FILES_LIST_H     = 375;
static constexpr int ROW_W            = 970;
static constexpr int ROW_H            = 58;
static constexpr int ROW_DIR_LBL_W    = 940;
static constexpr int ROW_FILE_LBL_W   = 570;
static constexpr int ROW_SIZE_X       = 590;
static constexpr int ROW_UPLOAD_W     = 155;
static constexpr int ROW_ACTION_W     = 84;
static constexpr int ROW_BTN_H        = 46;
static constexpr int ROW_DEL_X_OFF    = -98;
static constexpr int ROW_PLAY_X_OFF   = -6;

static constexpr int BROWSER_LIST_W   = 994;
static constexpr int BROWSER_LIST_H   = 400;
static constexpr int BROWSER_PATH_W   = 840;
static constexpr int BROWSER_BTN_Y    = 515;
static constexpr int BROWSER_SEL_X    = 240;
static constexpr int BROWSER_CAN_X    = 560;
#else
// Layout constants for 800x480 display
static const lv_font_t *const FILES_FONT_TOP     = &lv_font_montserrat_16;
static const lv_font_t *const FILES_FONT_STATUS  = &lv_font_montserrat_16;
static const lv_font_t *const FILES_FONT_ROW     = &lv_font_montserrat_20;
static const lv_font_t *const FILES_FONT_ROW_BTN = &lv_font_montserrat_18;
static const lv_font_t *const FILES_FONT_ICON    = &lv_font_montserrat_18;

static constexpr int TOP_CTRL_H       = 45;
static constexpr int DD_W             = 150;
static constexpr int BTN_REFRESH_X    = 165;
static constexpr int BTN_REFRESH_W    = 120;
static constexpr int BTN_UP_X         = 295;
static constexpr int BTN_UP_W         = 100;
static constexpr int PATH_X           = 415;
static constexpr int PATH_Y           = 9;
static constexpr int PATH_W           = 250;
static constexpr int STATUS_Y         = 32;

static constexpr int FILES_LIST_Y     = 65;
static constexpr int FILES_LIST_W     = 770;
static constexpr int FILES_LIST_H     = 270;
static constexpr int ROW_W            = 750;
static constexpr int ROW_H            = 46;
static constexpr int ROW_DIR_LBL_W    = 720;
static constexpr int ROW_FILE_LBL_W   = 400;
static constexpr int ROW_SIZE_X       = 420;
static constexpr int ROW_UPLOAD_W     = 120;
static constexpr int ROW_ACTION_W     = 70;
static constexpr int ROW_BTN_H        = 38;
static constexpr int ROW_DEL_X_OFF    = -80;
static constexpr int ROW_PLAY_X_OFF   = -5;

static constexpr int BROWSER_LIST_W   = 770;
static constexpr int BROWSER_LIST_H   = 300;
static constexpr int BROWSER_PATH_W   = 640;
static constexpr int BROWSER_BTN_Y    = 400;
static constexpr int BROWSER_SEL_X    = 140;
static constexpr int BROWSER_CAN_X    = 440;
#endif

// Static member initialization
lv_obj_t *UITabFiles::file_list_container = nullptr;
lv_obj_t *UITabFiles::status_label = nullptr;
lv_obj_t *UITabFiles::path_label = nullptr;
lv_obj_t *UITabFiles::storage_dropdown = nullptr;
lv_obj_t *UITabFiles::upload_dialog = nullptr;
lv_obj_t *UITabFiles::upload_progress_dialog = nullptr;
lv_obj_t *UITabFiles::upload_progress_bar = nullptr;
lv_obj_t *UITabFiles::upload_progress_label = nullptr;
lv_obj_t *UITabFiles::xmodem_progress_dialog = nullptr;
lv_obj_t *UITabFiles::xmodem_progress_bar = nullptr;
lv_obj_t *UITabFiles::xmodem_progress_label = nullptr;
std::vector<std::string> UITabFiles::file_names;
std::string UITabFiles::current_path = "/sd/";  // Default to SD card root
bool UITabFiles::initial_load_done = false;     // Track initial load
bool UITabFiles::refresh_pending = false;       // Track pending refresh request
StorageSource UITabFiles::current_storage = StorageSource::FLUIDNC_SD;

// Cache for each storage source
UITabFiles::StorageCache UITabFiles::fluidnc_sd_cache = {"", false, {}};
UITabFiles::StorageCache UITabFiles::fluidnc_flash_cache = {"", false, {}};
UITabFiles::StorageCache UITabFiles::display_sd_cache = {"", false, {}};
UITabFiles::StorageCache UITabFiles::display_usb_cache = {"", false, {}};

// Helper to get current storage cache
static UITabFiles::StorageCache* getCurrentCache() {
    if (UITabFiles::current_storage == StorageSource::FLUIDNC_SD) {
        return &UITabFiles::fluidnc_sd_cache;
    } else if (UITabFiles::current_storage == StorageSource::FLUIDNC_FLASH) {
        return &UITabFiles::fluidnc_flash_cache;
    } else if (UITabFiles::current_storage == StorageSource::DISPLAY_USB) {
        return &UITabFiles::display_usb_cache;
    } else {
        return &UITabFiles::display_sd_cache;
    }
}

// Check if Display SD card is available
bool UITabFiles::isDisplaySDAvailable() {
    uint8_t cardType = SD_FS.cardType();
    if (cardType == CARD_NONE) {
        Serial.println("[Files] No SD card detected (cardType = NONE)");
        return false;
    }
    
    uint64_t cardSize = SD_FS.cardSize();
    if (cardSize == 0) {
        Serial.println("[Files] SD card not accessible (cardSize = 0)");
        return false;
    }
    
    return true;
}

// Check if Display USB stick is mounted
bool UITabFiles::isDisplayUSBAvailable() {
    return UsbStorage::isMounted();
}

// Request a refresh (called from callbacks)
void UITabFiles::requestRefresh() {
    refresh_pending = true;
}

// Check and execute pending refresh (called from main loop)
void UITabFiles::checkPendingRefresh() {
    if (!refresh_pending) return;
    
    refresh_pending = false;
    
    if (current_storage == StorageSource::FLUIDNC_SD) {
        fluidnc_sd_cache.is_cached = false;
    } else if (current_storage == StorageSource::FLUIDNC_FLASH) {
        fluidnc_flash_cache.is_cached = false;
    } else if (current_storage == StorageSource::DISPLAY_SD) {
        display_sd_cache.is_cached = false;
    } else if (current_storage == StorageSource::DISPLAY_USB) {
        display_usb_cache.is_cached = false;
    }
    
    if (current_storage == StorageSource::DISPLAY_SD) {
        listDisplaySDFiles(current_path);
    } else if (current_storage == StorageSource::DISPLAY_USB) {
        listDisplayUSBFiles(current_path);
    } else {
        refreshFileList(current_path);
    }
}

void UITabFiles::create(lv_obj_t *tab) {
    lv_obj_set_style_bg_color(tab, UITheme::BG_MEDIUM, LV_PART_MAIN);
    lv_obj_set_style_pad_all(tab, 10, 0);

    // Storage selection dropdown
    storage_dropdown = lv_dropdown_create(tab);
    lv_dropdown_set_options(storage_dropdown, "FluidNC SD\nFluidNC Flash\nDisplay SD\nDisplay USB");
    lv_dropdown_set_selected(storage_dropdown, 0);
    lv_obj_set_size(storage_dropdown, DD_W, TOP_CTRL_H);
    lv_obj_set_pos(storage_dropdown, 5, 5);
    lv_obj_set_style_text_font(storage_dropdown, FILES_FONT_TOP, 0);
    lv_obj_set_style_bg_color(storage_dropdown, UITheme::BG_BUTTON, 0);
    lv_obj_set_style_text_color(storage_dropdown, lv_color_white(), 0);
    lv_obj_add_event_cb(storage_dropdown, storage_dropdown_event_cb, LV_EVENT_VALUE_CHANGED, nullptr);
    
    lv_obj_t *dropdown_list = lv_dropdown_get_list(storage_dropdown);
    if (dropdown_list) {
        lv_obj_set_style_max_height(dropdown_list, 260, 0);
        lv_obj_set_style_text_font(dropdown_list, FILES_FONT_TOP, 0);
    }

    // Refresh button
    lv_obj_t *btn_refresh = lv_button_create(tab);
    lv_obj_set_size(btn_refresh, BTN_REFRESH_W, TOP_CTRL_H);
    lv_obj_set_pos(btn_refresh, BTN_REFRESH_X, 5);
    lv_obj_set_style_bg_color(btn_refresh, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_add_event_cb(btn_refresh, refresh_button_event_cb, LV_EVENT_CLICKED, nullptr);
    
    lv_obj_t *lbl_refresh = lv_label_create(btn_refresh);
    lv_label_set_text(lbl_refresh, LV_SYMBOL_REFRESH " Refresh");
    lv_obj_set_style_text_font(lbl_refresh, FILES_FONT_TOP, 0);
    lv_obj_center(lbl_refresh);

    // Up button (navigate to parent directory)
    lv_obj_t *btn_up = lv_button_create(tab);
    lv_obj_set_size(btn_up, BTN_UP_W, TOP_CTRL_H);
    lv_obj_set_pos(btn_up, BTN_UP_X, 5);
    lv_obj_set_style_bg_color(btn_up, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(btn_up, up_button_event_cb, LV_EVENT_CLICKED, nullptr);
    
    lv_obj_t *lbl_up = lv_label_create(btn_up);
    lv_label_set_text(lbl_up, LV_SYMBOL_UP " Up");
    lv_obj_set_style_text_font(lbl_up, FILES_FONT_TOP, 0);
    lv_obj_center(lbl_up);

    // Path label (shows current directory)
    path_label = lv_label_create(tab);
    lv_label_set_text(path_label, "/sd/");
    lv_obj_set_style_text_font(path_label, FILES_FONT_TOP, 0);
    lv_obj_set_style_text_color(path_label, UITheme::ACCENT_SECONDARY, 0);
    lv_obj_set_pos(path_label, PATH_X, PATH_Y);
    lv_label_set_long_mode(path_label, LV_LABEL_LONG_DOT);
    lv_obj_set_width(path_label, PATH_W);

    // Status label
    status_label = lv_label_create(tab);
    lv_label_set_text(status_label, "Click Refresh");
    lv_obj_set_style_text_font(status_label, FILES_FONT_STATUS, 0);
    lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
    lv_obj_set_pos(status_label, PATH_X, STATUS_Y);

    // File list container with scrolling
    file_list_container = lv_obj_create(tab);
    lv_obj_set_size(file_list_container, FILES_LIST_W, FILES_LIST_H);
    lv_obj_set_pos(file_list_container, 5, FILES_LIST_Y);
    lv_obj_set_style_bg_color(file_list_container, UITheme::BG_DARKER, LV_PART_MAIN);
    lv_obj_set_style_border_color(file_list_container, UITheme::BORDER_LIGHT, LV_PART_MAIN);
    lv_obj_set_style_border_width(file_list_container, 2, LV_PART_MAIN);
    lv_obj_set_style_pad_all(file_list_container, 5, LV_PART_MAIN);
    lv_obj_set_flex_flow(file_list_container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(file_list_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(file_list_container, 6, 0);
    lv_obj_set_scroll_dir(file_list_container, LV_DIR_VER);
}

void UITabFiles::refreshFileList() {
    if (!initial_load_done) {
        initial_load_done = true;
        refreshFileList(current_path);
    }
}

void UITabFiles::refreshFileList(const std::string &path) {
    if (!FluidNCClient::isConnected()) {
        if (status_label) {
            lv_label_set_text(status_label, "Not connected");
            lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
        }
        Serial.println("[Files] Not connected to FluidNC");
        return;
    }
    
    const FluidNCStatus& status = FluidNCClient::getStatus();
    if (!status.isIdle()) {
        if (status_label) {
            lv_label_set_text(status_label, "Machine must be IDLE to list files");
            lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
        }
        Serial.printf("[Files] Machine not in IDLE state (state=%d), skipping file list\n", status.state);
        return;
    }
    
    current_path = path;
    
    if (path_label) {
        lv_label_set_text(path_label, path.c_str());
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "Loading...");
        lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
    }
    
    Serial.printf("[Files] Requesting file list for: %s\n", path.c_str());
    
    file_names.clear();
    
    FluidNCClient::setMessageCallback([](const char* message) {
        static String jsonBuffer;
        static bool collecting = false;
        static uint32_t lastMessageTime = 0;
        
        String msg(message);
        while (msg.endsWith("\r") || msg.endsWith("\n")) {
            msg.remove(msg.length() - 1);
        }
        uint32_t now = millis();
        
        if (now - lastMessageTime > 3000) {
            if (jsonBuffer.length() > 0 && collecting) {
                Serial.printf("[Files] Timeout - parsing JSON buffer (%d bytes)\n", jsonBuffer.length());
                parseFileList(jsonBuffer.c_str());
                FluidNCClient::clearMessageCallback();
            }
            jsonBuffer = "";
            collecting = false;
        }
        lastMessageTime = now;
        
        if (msg.startsWith("<") || msg.startsWith("[GC:") || msg.startsWith("[MSG:")) {
            return;
        }
        
        if (msg == "PING" || msg.startsWith("PING:")) {
            return;
        }

        bool response_complete = msg.equalsIgnoreCase("ok");
        if (!response_complete) {
            int last_newline = msg.lastIndexOf('\n');
            if (last_newline >= 0) {
                String last_line = msg.substring(last_newline + 1);
                last_line.trim();
                if (last_line.equalsIgnoreCase("ok")) {
                    response_complete = true;
                    msg = msg.substring(0, last_newline);
                    while (msg.endsWith("\r")) {
                        msg.remove(msg.length() - 1);
                    }
                }
            }
        }

        if (response_complete && msg.equalsIgnoreCase("ok")) {
            msg = "";
        }

        if (msg.length() > 0) {
            Serial.printf("[Files] Received line: %s\n", msg.c_str());
        }

        if (msg.length() == 0) {
        } else if (msg.startsWith("[JSON:") || msg.startsWith("{\"files")) {
            if (!collecting) {
                Serial.println("[Files] Starting to collect JSON response");
                collecting = true;
                jsonBuffer = "";
            }
            String jsonLine = msg;
            if (jsonLine.startsWith("[JSON:")) {
                jsonLine.replace("[JSON:", "");
                if (jsonLine.endsWith("]")) {
                    jsonLine.remove(jsonLine.length() - 1);
                }
            }
            jsonBuffer += jsonLine;
            Serial.printf("[Files] JSON buffer now: %d bytes\n", jsonBuffer.length());
        } else if (collecting) {
            jsonBuffer += msg;
            Serial.printf("[Files] JSON buffer now: %d bytes\n", jsonBuffer.length());
        }

        if (response_complete && collecting) {
            Serial.printf("[Files] Received 'ok', parsing %d bytes\n", jsonBuffer.length());
            parseFileList(jsonBuffer.c_str());
            jsonBuffer = "";
            collecting = false;
            FluidNCClient::clearMessageCallback();
        }
    });
    
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "$Files/ListGcode=%s\n", path.c_str());
    FluidNCClient::sendCommand(cmd);
}

void UITabFiles::refresh_button_event_cb(lv_event_t *e) {
    Serial.println("[Files] Refresh button clicked");
    
    if (current_storage == StorageSource::FLUIDNC_SD) {
        fluidnc_sd_cache.is_cached = false;
    } else if (current_storage == StorageSource::FLUIDNC_FLASH) {
        fluidnc_flash_cache.is_cached = false;
    } else if (current_storage == StorageSource::DISPLAY_SD) {
        display_sd_cache.is_cached = false;
        
        if (!isDisplaySDAvailable()) {
            Serial.println("[Files] SD card not available, attempting to initialize...");
            if (UploadManager::init()) {
                Serial.println("[Files] SD card initialized successfully");
            } else {
                Serial.println("[Files] SD card initialization failed");
            }
        }
    } else if (current_storage == StorageSource::DISPLAY_USB) {
        display_usb_cache.is_cached = false;
    }
    
    if (current_storage == StorageSource::DISPLAY_SD) {
        listDisplaySDFiles(current_path);
    } else if (current_storage == StorageSource::DISPLAY_USB) {
        listDisplayUSBFiles(current_path);
    } else {
        refreshFileList(current_path);
    }
}

void UITabFiles::storage_dropdown_event_cb(lv_event_t *e) {
    lv_obj_t *dropdown = (lv_obj_t*)lv_event_get_target(e);
    uint16_t selected = lv_dropdown_get_selected(dropdown);
    Serial.printf("[Files] Storage changed to index: %d\n", selected);
    
    current_storage = static_cast<StorageSource>(selected);
    
    if (current_storage == StorageSource::FLUIDNC_SD) {
        Serial.println("[Files] Switched to FluidNC SD Card");
        
        if (fluidnc_sd_cache.is_cached) {
            current_path = fluidnc_sd_cache.cached_path;
            Serial.printf("[Files] Using cached FluidNC SD file list (%d items) at %s\n", fluidnc_sd_cache.file_list.size(), current_path.c_str());
            if (path_label) {
                lv_label_set_text(path_label, current_path.c_str());
            }
            updateFileListUI();
            return;
        }
        
        current_path = "/sd/";
        refreshFileList(current_path);
    } else if (current_storage == StorageSource::FLUIDNC_FLASH) {
        Serial.println("[Files] Switched to FluidNC Flash");
        
        if (fluidnc_flash_cache.is_cached) {
            current_path = fluidnc_flash_cache.cached_path;
            Serial.printf("[Files] Using cached FluidNC Flash file list (%d items) at %s\n", fluidnc_flash_cache.file_list.size(), current_path.c_str());
            if (path_label) {
                lv_label_set_text(path_label, current_path.c_str());
            }
            updateFileListUI();
            return;
        }
        
        current_path = "/localfs/";
        refreshFileList(current_path);
    } else if (current_storage == StorageSource::DISPLAY_SD) {
        Serial.println("[Files] Switched to Display SD Card");
        
        if (display_sd_cache.is_cached) {
            if (!isDisplaySDAvailable()) {
                Serial.println("[Files] SD card no longer available, invalidating cache");
                display_sd_cache.is_cached = false;
                display_sd_cache.file_list.clear();
                if (status_label) {
                    lv_label_set_text(status_label, "SD card not available");
                    lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
                }
                if (path_label) {
                    lv_label_set_text(path_label, "/");
                }
                if (file_list_container) {
                    lv_obj_clean(file_list_container);
                }
                return;
            }
            
            current_path = display_sd_cache.cached_path;
            Serial.printf("[Files] Using cached Display SD file list (%d items) at %s\n", display_sd_cache.file_list.size(), current_path.c_str());
            if (path_label) {
                lv_label_set_text(path_label, current_path.c_str());
            }
            updateFileListUI();
            return;
        }
        
        current_path = "/";
        Serial.println("[Files] Attempting to initialize SD card...");
        bool sdInitialized = UploadManager::init();
        
        if (!sdInitialized) {
            Serial.println("[Files] Display SD card initialization failed");
            if (status_label) {
                lv_label_set_text(status_label, "SD card not available");
                lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
            }
            if (path_label) {
                lv_label_set_text(path_label, "/");
            }
            if (file_list_container) {
                lv_obj_clean(file_list_container);
            }
            return;
        }
        
        Serial.println("[Files] SD card initialized successfully");
        listDisplaySDFiles(current_path);
    } else if (current_storage == StorageSource::DISPLAY_USB) {
        Serial.println("[Files] Switched to Display USB");
        
        if (display_usb_cache.is_cached) {
            if (!isDisplayUSBAvailable()) {
                Serial.println("[Files] USB drive no longer available, invalidating cache");
                display_usb_cache.is_cached = false;
                display_usb_cache.file_list.clear();
                if (status_label) {
                    lv_label_set_text(status_label, "USB drive not connected");
                    lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
                }
                if (path_label) {
                    lv_label_set_text(path_label, "/usb");
                }
                if (file_list_container) {
                    lv_obj_clean(file_list_container);
                }
                return;
            }
            
            current_path = display_usb_cache.cached_path;
            Serial.printf("[Files] Using cached Display USB file list (%d items) at %s\n", display_usb_cache.file_list.size(), current_path.c_str());
            if (path_label) {
                lv_label_set_text(path_label, current_path.c_str());
            }
            updateFileListUI();
            return;
        }
        
        current_path = UsbStorage::getMountPoint();
        listDisplayUSBFiles(current_path);
    }
    
    if (path_label) {
        lv_label_set_text(path_label, current_path.c_str());
    }
}

void UITabFiles::up_button_event_cb(lv_event_t *e) {
    Serial.printf("[Files] Up button clicked, current path: %s\n", current_path.c_str());
    
    if (current_path == "/sd/" || current_path == "/sd" || 
        current_path == "/localfs/" || current_path == "/localfs" ||
        current_path == "/usb/" || current_path == "/usb" ||
        current_path == "/") {
        Serial.println("[Files] Already at root, cannot go up");
        if (status_label) {
            lv_label_set_text(status_label, "At root");
            lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
        }
        return;
    }
    
    std::string parent = getParentPath(current_path);
    Serial.printf("[Files] Navigating to parent: %s\n", parent.c_str());
    
    if (current_storage == StorageSource::FLUIDNC_SD) {
        fluidnc_sd_cache.is_cached = false;
    } else if (current_storage == StorageSource::FLUIDNC_FLASH) {
        fluidnc_flash_cache.is_cached = false;
    } else if (current_storage == StorageSource::DISPLAY_SD) {
        display_sd_cache.is_cached = false;
    } else if (current_storage == StorageSource::DISPLAY_USB) {
        display_usb_cache.is_cached = false;
    }
    
    if (current_storage == StorageSource::DISPLAY_SD) {
        listDisplaySDFiles(parent);
    } else if (current_storage == StorageSource::DISPLAY_USB) {
        listDisplayUSBFiles(parent);
    } else {
        refreshFileList(parent);
    }
}

std::string UITabFiles::getParentPath(const std::string &path) {
    std::string p = path;
    if (p.length() > 1 && p[p.length() - 1] == '/') {
        p = p.substr(0, p.length() - 1);
    }
    
    size_t lastSlash = p.find_last_of('/');
    if (lastSlash == std::string::npos || lastSlash == 0) {
        if (current_storage == StorageSource::FLUIDNC_FLASH) {
            return "/localfs/";
        } else if (current_storage == StorageSource::DISPLAY_SD) {
            return "/";
        } else if (current_storage == StorageSource::DISPLAY_USB) {
            return UsbStorage::getMountPoint();
        } else {
            return "/sd/";
        }
    }
    
    std::string parent = p.substr(0, lastSlash);
    if (parent.length() > 1 && parent[parent.length() - 1] == '/') {
        parent = parent.substr(0, parent.length() - 1);
    }
    
    if (current_storage == StorageSource::DISPLAY_USB && parent.length() < strlen(UsbStorage::getMountPoint())) {
        return UsbStorage::getMountPoint();
    }
    
    return parent;
}

static void directory_button_event_cb(lv_event_t *e) {
    const char *dirname = (const char*)lv_event_get_user_data(e);
    if (dirname) {
        Serial.printf("[Files] Opening directory: %s\n", dirname);
        
        if (UITabFiles::current_storage == StorageSource::FLUIDNC_SD) {
            UITabFiles::fluidnc_sd_cache.is_cached = false;
        } else if (UITabFiles::current_storage == StorageSource::FLUIDNC_FLASH) {
            UITabFiles::fluidnc_flash_cache.is_cached = false;
        } else if (UITabFiles::current_storage == StorageSource::DISPLAY_SD) {
            UITabFiles::display_sd_cache.is_cached = false;
        } else if (UITabFiles::current_storage == StorageSource::DISPLAY_USB) {
            UITabFiles::display_usb_cache.is_cached = false;
        }
        
        if (UITabFiles::current_storage == StorageSource::DISPLAY_SD) {
            UITabFiles::listDisplaySDFiles(dirname);
        } else if (UITabFiles::current_storage == StorageSource::DISPLAY_USB) {
            UITabFiles::listDisplayUSBFiles(dirname);
        } else {
            UITabFiles::refreshFileList(dirname);
        }
    }
}

static void play_button_event_cb(lv_event_t *e) {
    const char *filename = (const char*)lv_event_get_user_data(e);
    if (filename) {
        Serial.printf("[Files] Play file: %s\n", filename);
        
        const char *cmd_prefix;
        if (strncmp(filename, "/localfs/", 9) == 0) {
            cmd_prefix = "$LocalFS/Run=";
        } else {
            cmd_prefix = "$SD/Run=";
        }
        
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "%s%s\n", cmd_prefix, filename);
        FluidNCClient::sendCommand(cmd);
        
        lv_obj_t *tabview = UITabs::getTabview();
        if (tabview) {
            lv_tabview_set_active(tabview, 0, LV_ANIM_OFF);
        }
    }
}

static void delete_confirm_event_cb(lv_event_t *e) {
    const char *filename = (const char*)lv_event_get_user_data(e);
    
    if (filename) {
        Serial.printf("[Files] Deleting file: %s\n", filename);
        
        const char *cmd_prefix;
        if (strncmp(filename, "/localfs/", 9) == 0) {
            cmd_prefix = "$LocalFS/Delete=";
        } else {
            cmd_prefix = "$SD/Delete=";
        }
        
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "%s%s\n", cmd_prefix, filename);
        FluidNCClient::sendCommand(cmd);
        
        lv_timer_create([](lv_timer_t *timer) {
            UITabFiles::requestRefresh();
            lv_timer_delete(timer);
        }, 500, nullptr);
    }
    
    lv_obj_t *dialog = (lv_obj_t*)lv_obj_get_user_data((lv_obj_t*)lv_event_get_current_target(e));
    if (dialog) {
        lv_obj_del(dialog);
    }
}

static void delete_cancel_event_cb(lv_event_t *e) {
    Serial.println("[Files] Delete cancelled");
    
    lv_obj_t *dialog = (lv_obj_t*)lv_obj_get_user_data((lv_obj_t*)lv_event_get_current_target(e));
    if (dialog) {
        lv_obj_del(dialog);
    }
}

static void delete_button_event_cb(lv_event_t *e) {
    const char *filename = (const char*)lv_event_get_user_data(e);
    if (filename) {
        Serial.printf("[Files] Delete requested for: %s\n", filename);
        
        lv_obj_t *dialog = lv_obj_create(lv_scr_act());
        lv_obj_set_size(dialog, LV_PCT(100), LV_PCT(100));
        lv_obj_set_style_bg_color(dialog, lv_color_make(0, 0, 0), 0);
        lv_obj_set_style_bg_opa(dialog, LV_OPA_70, 0);
        lv_obj_set_style_border_width(dialog, 0, 0);
        lv_obj_clear_flag(dialog, LV_OBJ_FLAG_SCROLLABLE);
        
        lv_obj_t *content = lv_obj_create(dialog);
        lv_obj_set_size(content, 500, 220);
        lv_obj_center(content);
        lv_obj_set_style_bg_color(content, UITheme::BG_MEDIUM, 0);
        lv_obj_set_style_border_color(content, UITheme::STATE_ALARM, 0);
        lv_obj_set_style_border_width(content, 3, 0);
        lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(content, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_all(content, 20, 0);
        lv_obj_set_style_pad_gap(content, 15, 0);
        lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);
        
        lv_obj_t *title = lv_label_create(content);
        lv_label_set_text_fmt(title, "%s Delete File?", LV_SYMBOL_WARNING);
        lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_color(title, UITheme::STATE_ALARM, 0);
        
        lv_obj_t *name_label = lv_label_create(content);
        lv_label_set_text_fmt(name_label, "%s", filename);
        lv_obj_set_style_text_font(name_label, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_color(name_label, UITheme::TEXT_LIGHT, 0);
        lv_obj_set_style_text_align(name_label, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(name_label, LV_LABEL_LONG_DOT);
        lv_obj_set_width(name_label, 450);
        
        lv_obj_t *msg_label = lv_label_create(content);
        lv_label_set_text(msg_label, "This action cannot be undone.");
        lv_obj_set_style_text_font(msg_label, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(msg_label, UITheme::UI_WARNING, 0);
        
        lv_obj_t *btn_container = lv_obj_create(content);
        lv_obj_set_size(btn_container, LV_PCT(100), LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(btn_container, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(btn_container, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(btn_container, 0, 0);
        lv_obj_set_style_pad_all(btn_container, 0, 0);
        lv_obj_clear_flag(btn_container, LV_OBJ_FLAG_SCROLLABLE);
        
        static char filename_storage[10][128];
        static int storage_index = 0;
        strncpy(filename_storage[storage_index], filename, 127);
        filename_storage[storage_index][127] = '\0';
        
        lv_obj_t *cancel_btn = lv_btn_create(btn_container);
        lv_obj_set_size(cancel_btn, 180, 50);
        lv_obj_set_style_bg_color(cancel_btn, UITheme::BG_BUTTON, 0);
        lv_obj_set_user_data(cancel_btn, dialog);
        lv_obj_add_event_cb(cancel_btn, delete_cancel_event_cb, LV_EVENT_CLICKED, nullptr);
        
        lv_obj_t *cancel_label = lv_label_create(cancel_btn);
        lv_label_set_text(cancel_label, "Cancel");
        lv_obj_set_style_text_font(cancel_label, &lv_font_montserrat_18, 0);
        lv_obj_center(cancel_label);
        
        lv_obj_t *delete_btn = lv_btn_create(btn_container);
        lv_obj_set_size(delete_btn, 180, 50);
        lv_obj_set_style_bg_color(delete_btn, UITheme::STATE_ALARM, 0);
        lv_obj_set_user_data(delete_btn, dialog);
        lv_obj_add_event_cb(delete_btn, delete_confirm_event_cb, LV_EVENT_CLICKED, filename_storage[storage_index]);
        
        lv_obj_t *delete_label = lv_label_create(delete_btn);
        lv_label_set_text(delete_label, LV_SYMBOL_TRASH " Delete");
        lv_obj_set_style_text_font(delete_label, &lv_font_montserrat_18, 0);
        lv_obj_center(delete_label);
        
        storage_index = (storage_index + 1) % 10;
    }
}

void UITabFiles::parseFileList(const std::string &response) {
    file_names.clear();
    
    StorageCache* cache = getCurrentCache();
    cache->file_list.clear();
    
    Serial.printf("[Files] Parsing JSON file list, response length: %d\n", response.length());
    Serial.printf("[Files] JSON: %s\n", response.c_str());
    
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, response);
    
    if (error) {
        Serial.printf("[Files] JSON parsing failed: %s\n", error.c_str());
        if (status_label) {
            lv_label_set_text(status_label, "Error parsing file list");
            lv_obj_set_style_text_color(status_label, UITheme::STATE_ALARM, 0);
        }
        return;
    }
    
    if (doc["error"].is<const char*>()) {
        const char* error_msg = doc["error"];
        Serial.printf("[Files] FluidNC error: %s\n", error_msg);
        if (status_label) {
            char msg[128];
            snprintf(msg, sizeof(msg), "Error: %s", error_msg);
            lv_label_set_text(status_label, msg);
            lv_obj_set_style_text_color(status_label, UITheme::STATE_ALARM, 0);
        }
        updateFileListUI();
        return;
    }
    
    if (!doc["files"].is<JsonArray>()) {
        Serial.println("[Files] No 'files' array in JSON response");
        if (status_label) {
            lv_label_set_text(status_label, "No files found");
            lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
        }
        updateFileListUI();
        return;
    }
    
    JsonArray files = doc["files"];
    
    for (JsonObject file : files) {
        if (file["name"].is<const char*>()) {
            const char* filename = file["name"];
            int32_t filesize = 0;
            
            if (file["size"].is<const char*>()) {
                const char* size_str = file["size"];
                filesize = atoi(size_str);
            } else if (file["size"].is<int>()) {
                filesize = file["size"];
            } else {
                Serial.printf("[Files] Warning: Could not parse size for '%s'\n", filename);
                continue;
            }
            
            bool is_dir = (filesize == -1);
            
            file_names.push_back(filename);
            cache->file_list.push_back({filename, filesize, is_dir});
            Serial.printf("[Files] Added %s: '%s' (%d bytes)\n", 
                is_dir ? "directory" : "file", filename, filesize);
        }
    }
    
    Preferences prefs;
    prefs.begin(PREFS_SYSTEM_NAMESPACE, true);
    bool folders_on_top = prefs.getBool("folders_on_top", false);
    prefs.end();
    
    if (folders_on_top) {
        std::sort(cache->file_list.begin(), cache->file_list.end(), 
            [](const FileInfo &a, const FileInfo &b) {
                if (a.is_directory != b.is_directory) {
                    return a.is_directory;
                }
                std::string a_lower = a.name;
                std::string b_lower = b.name;
                std::transform(a_lower.begin(), a_lower.end(), a_lower.begin(), ::tolower);
                std::transform(b_lower.begin(), b_lower.end(), b_lower.begin(), ::tolower);
                return a_lower < b_lower;
            });
    } else {
        std::sort(cache->file_list.begin(), cache->file_list.end(), 
            [](const FileInfo &a, const FileInfo &b) {
                if (a.is_directory != b.is_directory) {
                    return !a.is_directory;
                }
                std::string a_lower = a.name;
                std::string b_lower = b.name;
                std::transform(a_lower.begin(), a_lower.end(), a_lower.begin(), ::tolower);
                std::transform(b_lower.begin(), b_lower.end(), b_lower.begin(), ::tolower);
                return a_lower < b_lower;
            });
    }
    
    Serial.printf("[Files] Parsed %d files from JSON (folders_on_top=%d)\n", cache->file_list.size(), folders_on_top);
    
    cache->cached_path = current_path;
    cache->is_cached = true;
    
    updateFileListUI();
}

void UITabFiles::updateFileListUI() {
    if (!file_list_container) return;
    
    StorageCache* cache = getCurrentCache();
    
    lv_obj_clean(file_list_container);
    
    if (cache->file_list.empty()) {
        lv_obj_t *empty_label = lv_label_create(file_list_container);
        lv_label_set_text(empty_label, "No files found");
        lv_obj_set_style_text_font(empty_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(empty_label, UITheme::TEXT_MEDIUM, 0);
        
        if (status_label) {
            lv_label_set_text(status_label, current_storage == StorageSource::DISPLAY_USB ? "No files on USB drive" : "No files on SD card");
            lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
        }
        return;
    }
    
    static char filenames_storage[100][256];
    size_t max_files = std::min(cache->file_list.size(), (size_t)100);
    
    for (size_t i = 0; i < max_files; i++) {
        const FileInfo &file = cache->file_list[i];
        
        std::string full_path = current_path;
        if (full_path.empty() || full_path[full_path.length() - 1] != '/') {
            full_path += "/";
        }
        full_path += file.name;
        
        strncpy(filenames_storage[i], full_path.c_str(), 255);
        filenames_storage[i][255] = '\0';
        
        lv_obj_t *file_row = lv_obj_create(file_list_container);
        lv_obj_set_size(file_row, ROW_W, ROW_H);
        lv_obj_set_style_bg_color(file_row, file.is_directory ? UITheme::BG_BUTTON : UITheme::BG_DARKER, 0);
        lv_obj_set_style_border_width(file_row, 1, 0);
        lv_obj_set_style_border_color(file_row, UITheme::BORDER_MEDIUM, 0);
        lv_obj_set_style_pad_all(file_row, 5, 0);
        lv_obj_set_style_radius(file_row, 3, 0);
        lv_obj_clear_flag(file_row, LV_OBJ_FLAG_SCROLLABLE);
        
        if (file.is_directory) {
            lv_obj_add_flag(file_row, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(file_row, directory_button_event_cb, LV_EVENT_CLICKED, filenames_storage[i]);
        } else {
            lv_obj_clear_flag(file_row, LV_OBJ_FLAG_CLICKABLE);
        }
        
        lv_obj_t *lbl_filename = lv_label_create(file_row);
        if (file.is_directory) {
            char label_text[256];
            snprintf(label_text, sizeof(label_text), LV_SYMBOL_DIRECTORY " %s", file.name.c_str());
            lv_label_set_text(lbl_filename, label_text);
            lv_obj_set_style_text_color(lbl_filename, UITheme::ACCENT_SECONDARY, 0);
        } else {
            lv_label_set_text(lbl_filename, file.name.c_str());
            lv_obj_set_style_text_color(lbl_filename, lv_color_white(), 0);
        }
        lv_obj_set_style_text_font(lbl_filename, FILES_FONT_ROW, 0);
        lv_obj_align(lbl_filename, LV_ALIGN_LEFT_MID, 8, 0);
        lv_label_set_long_mode(lbl_filename, LV_LABEL_LONG_DOT);
        lv_obj_set_width(lbl_filename, file.is_directory ? ROW_DIR_LBL_W : ROW_FILE_LBL_W);
        
        if (!file.is_directory) {
            lv_obj_t *lbl_size = lv_label_create(file_row);
            char size_str[32];
            if (file.size >= 1024 * 1024) {
                snprintf(size_str, sizeof(size_str), "%.2f MB", file.size / (1024.0f * 1024.0f));
            } else if (file.size >= 1024) {
                snprintf(size_str, sizeof(size_str), "%.1f KB", file.size / 1024.0f);
            } else {
                snprintf(size_str, sizeof(size_str), "%d B", file.size);
            }
            lv_label_set_text(lbl_size, size_str);
            lv_obj_set_style_text_font(lbl_size, FILES_FONT_ROW, 0);
            lv_obj_set_style_text_color(lbl_size, UITheme::TEXT_MEDIUM, 0);
            lv_obj_align(lbl_size, LV_ALIGN_LEFT_MID, ROW_SIZE_X, 0);
            
            if (current_storage == StorageSource::DISPLAY_SD || current_storage == StorageSource::DISPLAY_USB) {
                if (!FluidNCClient::isEspNowMode()) {
                    lv_obj_t *btn_upload = lv_button_create(file_row);
                    lv_obj_set_size(btn_upload, ROW_UPLOAD_W, ROW_BTN_H);
                    lv_obj_align(btn_upload, LV_ALIGN_RIGHT_MID, ROW_PLAY_X_OFF, 0);
                    lv_obj_set_style_bg_color(btn_upload, UITheme::ACCENT_PRIMARY, 0);
                    lv_obj_set_style_radius(btn_upload, 4, 0);
                    lv_obj_add_event_cb(btn_upload, upload_button_event_cb, LV_EVENT_CLICKED, filenames_storage[i]);
                
                    lv_obj_t *lbl_upload = lv_label_create(btn_upload);
                    lv_label_set_text(lbl_upload, LV_SYMBOL_UPLOAD " Upload");
                    lv_obj_set_style_text_font(lbl_upload, FILES_FONT_ROW_BTN, 0);
                    lv_obj_center(lbl_upload);
                }
            } else {
                lv_obj_t *btn_delete = lv_button_create(file_row);
                lv_obj_set_size(btn_delete, ROW_ACTION_W, ROW_BTN_H);
                lv_obj_align(btn_delete, LV_ALIGN_RIGHT_MID, ROW_DEL_X_OFF, 0);
                lv_obj_set_style_bg_color(btn_delete, UITheme::BTN_ESTOP, 0);
                lv_obj_set_style_radius(btn_delete, 4, 0);
                lv_obj_add_event_cb(btn_delete, delete_button_event_cb, LV_EVENT_CLICKED, filenames_storage[i]);
                
                lv_obj_t *lbl_delete = lv_label_create(btn_delete);
                lv_label_set_text(lbl_delete, LV_SYMBOL_TRASH);
                lv_obj_set_style_text_font(lbl_delete, FILES_FONT_ICON, 0);
                lv_obj_center(lbl_delete);
                
                lv_obj_t *btn_play = lv_button_create(file_row);
                lv_obj_set_size(btn_play, ROW_ACTION_W, ROW_BTN_H);
                lv_obj_align(btn_play, LV_ALIGN_RIGHT_MID, ROW_PLAY_X_OFF, 0);
                lv_obj_set_style_bg_color(btn_play, UITheme::BTN_PLAY, 0);
                lv_obj_set_style_radius(btn_play, 4, 0);
                lv_obj_add_event_cb(btn_play, play_button_event_cb, LV_EVENT_CLICKED, filenames_storage[i]);
                
                lv_obj_t *lbl_play = lv_label_create(btn_play);
                lv_label_set_text(lbl_play, LV_SYMBOL_PLAY);
                lv_obj_set_style_text_font(lbl_play, FILES_FONT_ICON, 0);
                lv_obj_center(lbl_play);
            }
        }
    }
    
    if (status_label) {
        char buf[64];
        int file_count = 0;
        int dir_count = 0;
        for (const auto &f : cache->file_list) {
            if (f.is_directory) dir_count++;
            else file_count++;
        }
        if (dir_count > 0 && file_count > 0) {
            snprintf(buf, sizeof(buf), "%d folder(s), %d file(s)", dir_count, file_count);
        } else if (dir_count > 0) {
            snprintf(buf, sizeof(buf), "%d folder(s)", dir_count);
        } else {
            snprintf(buf, sizeof(buf), "%d file(s)", file_count);
        }
        lv_label_set_text(status_label, buf);
        lv_obj_set_style_text_color(status_label, UITheme::UI_SUCCESS, 0);
    }
}

// List files from Display SD card
void UITabFiles::listDisplaySDFiles(const std::string &path) {
    Serial.printf("[Files] Listing Display SD: %s\n", path.c_str());
    
    if (!isDisplaySDAvailable()) {
        Serial.println("[Files] SD card not available");
        display_sd_cache.is_cached = false;
        display_sd_cache.file_list.clear();
        if (status_label) {
            lv_label_set_text(status_label, "SD card not available");
            lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
        }
        if (path_label) {
            lv_label_set_text(path_label, "/");
        }
        if (file_list_container) {
            lv_obj_clean(file_list_container);
        }
        return;
    }
    
    current_path = path;
    display_sd_cache.file_list.clear();
    
    File root = SD_FS.open(path.c_str());
    if (!root || !root.isDirectory()) {
        Serial.println("[Files] Failed to open Display SD directory (card may have been removed)");
        display_sd_cache.is_cached = false;
        display_sd_cache.file_list.clear();
        if (status_label) {
            lv_label_set_text(status_label, "SD card not available");
            lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
        }
        if (path_label) {
            lv_label_set_text(path_label, "/");
        }
        if (file_list_container) {
            lv_obj_clean(file_list_container);
        }
        return;
    }
    
    File file = root.openNextFile();
    while (file) {
        FileInfo info;
        info.name = file.name();
        
        size_t lastSlash = info.name.find_last_of('/');
        if (lastSlash != std::string::npos) {
            info.name = info.name.substr(lastSlash + 1);
        }
        
        if (info.name == "System Volume Information") {
            file = root.openNextFile();
            continue;
        }
        
        info.is_directory = file.isDirectory();
        info.size = info.is_directory ? -1 : file.size();
        
        display_sd_cache.file_list.push_back(info);
        file = root.openNextFile();
    }
    
    root.close();
    
    Preferences prefs;
    prefs.begin(PREFS_SYSTEM_NAMESPACE, true);
    bool folders_on_top = prefs.getBool("folders_on_top", false);
    prefs.end();
    
    if (folders_on_top) {
        std::sort(display_sd_cache.file_list.begin(), display_sd_cache.file_list.end(),
                 [](const FileInfo &a, const FileInfo &b) {
                     if (a.is_directory != b.is_directory) {
                         return a.is_directory;
                     }
                     return a.name < b.name;
                 });
    } else {
        std::sort(display_sd_cache.file_list.begin(), display_sd_cache.file_list.end(),
                 [](const FileInfo &a, const FileInfo &b) {
                     return a.name < b.name;
                 });
    }
    
    Serial.printf("[Files] Found %d items on Display SD\n", display_sd_cache.file_list.size());
    
    display_sd_cache.cached_path = current_path;
    display_sd_cache.is_cached = true;
    
    if (path_label) {
        lv_label_set_text(path_label, current_path.c_str());
    }
    
    updateFileListUI();
}

// List files from Display USB drive (/usb)
void UITabFiles::listDisplayUSBFiles(const std::string &path) {
    Serial.printf("[Files] Listing Display USB: %s\n", path.c_str());
    
    if (!isDisplayUSBAvailable()) {
        Serial.println("[Files] USB drive not connected");
        display_usb_cache.is_cached = false;
        display_usb_cache.file_list.clear();
        if (status_label) {
            lv_label_set_text(status_label, "USB drive not connected");
            lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
        }
        if (path_label) {
            lv_label_set_text(path_label, UsbStorage::getMountPoint());
        }
        if (file_list_container) {
            lv_obj_clean(file_list_container);
        }
        return;
    }
    
    current_path = path;
    display_usb_cache.file_list.clear();
    
    DIR *dir = opendir(path.c_str());
    if (!dir) {
        Serial.printf("[Files] Failed to open Display USB directory: %s\n", path.c_str());
        display_usb_cache.is_cached = false;
        display_usb_cache.file_list.clear();
        if (status_label) {
            lv_label_set_text(status_label, "USB drive not available");
            lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
        }
        if (path_label) {
            lv_label_set_text(path_label, UsbStorage::getMountPoint());
        }
        if (file_list_container) {
            lv_obj_clean(file_list_container);
        }
        return;
    }
    
    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name(entry->d_name);
        if (name == "." || name == ".." || name == "System Volume Information") {
            continue;
        }
        
        std::string full = path;
        if (!full.empty() && full[full.length() - 1] != '/') {
            full += "/";
        }
        full += name;
        
        struct stat st = {};
        if (stat(full.c_str(), &st) != 0) {
            continue;
        }
        
        FileInfo info;
        info.name = name;
        info.is_directory = S_ISDIR(st.st_mode);
        info.size = info.is_directory ? -1 : (int32_t)st.st_size;
        display_usb_cache.file_list.push_back(info);
    }
    closedir(dir);
    
    Preferences prefs;
    prefs.begin(PREFS_SYSTEM_NAMESPACE, true);
    bool folders_on_top = prefs.getBool("folders_on_top", false);
    prefs.end();
    
    if (folders_on_top) {
        std::sort(display_usb_cache.file_list.begin(), display_usb_cache.file_list.end(),
                 [](const FileInfo &a, const FileInfo &b) {
                     if (a.is_directory != b.is_directory) {
                         return a.is_directory;
                     }
                     return a.name < b.name;
                 });
    } else {
        std::sort(display_usb_cache.file_list.begin(), display_usb_cache.file_list.end(),
                 [](const FileInfo &a, const FileInfo &b) {
                     return a.name < b.name;
                 });
    }
    
    Serial.printf("[Files] Found %d items on Display USB\n", display_usb_cache.file_list.size());
    
    display_usb_cache.cached_path = current_path;
    display_usb_cache.is_cached = true;
    
    if (path_label) {
        lv_label_set_text(path_label, current_path.c_str());
    }
    
    updateFileListUI();
}

// Upload button event callback
void UITabFiles::upload_button_event_cb(lv_event_t *e) {
    const char* fullPath = (const char*)lv_event_get_user_data(e);
    bool isUsb = (current_storage == StorageSource::DISPLAY_USB);

    if (isUsb ? !isDisplayUSBAvailable() : !isDisplaySDAvailable()) {
        Serial.printf("[Files] %s not available for upload\n", isUsb ? "USB drive" : "SD card");
        lv_obj_t *dialog = lv_obj_create(lv_scr_act());
        lv_obj_set_size(dialog, LV_PCT(100), LV_PCT(100));
        lv_obj_set_style_bg_color(dialog, lv_color_make(0, 0, 0), 0);
        lv_obj_set_style_bg_opa(dialog, LV_OPA_70, 0);
        lv_obj_set_style_border_width(dialog, 0, 0);
        lv_obj_clear_flag(dialog, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t *content = lv_obj_create(dialog);
        lv_obj_set_size(content, 500, 200);
        lv_obj_center(content);
        lv_obj_set_style_bg_color(content, UITheme::BG_MEDIUM, 0);
        lv_obj_set_style_border_color(content, UITheme::UI_WARNING, 0);
        lv_obj_set_style_border_width(content, 3, 0);

        lv_obj_t *label = lv_label_create(content);
        lv_label_set_text(label, isUsb ? "USB drive not available.\nPlease insert USB drive."
                                       : "SD card not available.\nPlease insert SD card.");
        lv_obj_set_style_text_font(label, &lv_font_montserrat_18, 0);
        lv_obj_align(label, LV_ALIGN_CENTER, 0, -20);

        lv_obj_t *btn = lv_btn_create(content);
        lv_obj_set_size(btn, 120, 45);
        lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -10);
        lv_obj_add_event_cb(btn, [](lv_event_t *e) {
            lv_obj_delete((lv_obj_t*)lv_event_get_user_data(e));
        }, LV_EVENT_CLICKED, dialog);

        lv_obj_t *btn_label = lv_label_create(btn);
        lv_label_set_text(btn_label, "OK");
        lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_18, 0);
        lv_obj_center(btn_label);

        return;
    }

    std::string pathStr(fullPath);
    size_t lastSlash = pathStr.find_last_of('/');
    const char* filename = (lastSlash != std::string::npos) ? fullPath + lastSlash + 1 : fullPath;

    size_t fileSize = 0;
    if (isUsb) {
        struct stat st = {};
        if (stat(fullPath, &st) != 0) {
            Serial.printf("[Files] Failed to stat USB file: %s\n", fullPath);
            return;
        }
        fileSize = (size_t)st.st_size;
    } else {
        File file = SD_FS.open(fullPath);
        if (!file) {
            Serial.printf("[Files] Failed to open file: %s\n", fullPath);
            return;
        }
        fileSize = file.size();
        file.close();
    }

    Serial.printf("[Files] File size: %zu bytes (%.2f MB)\n", fileSize, fileSize / (1024.0f * 1024.0f));

    showUploadDialog(filename, fullPath, fileSize);
}

// ============================================================================
// Upload destination - shared by HTTP (WiFi) and XModem (UART / USB CDC)
// ============================================================================

static bool upload_to_flash = false;
static String upload_folder = FLUIDNC_UPLOAD_PATH;

static char upload_local_path[256] = {};
static char upload_display_name[128] = {};
static char xmodem_remote_path[256] = {};

static lv_obj_t *upload_dest_dd = nullptr;
static lv_obj_t *upload_folder_label = nullptr;
static lv_obj_t *upload_path_label = nullptr;

static void formatTransferProgress(char *buf, size_t len, size_t sent, size_t total,
                                   size_t rateBytes, uint32_t rateMs) {
    int pct = total > 0 ? (int)((sent * 100) / total) : 0;
    int n;
    if (total >= 1048576) {
        n = snprintf(buf, len, "%.2f MB / %.2f MB (%d%%)", sent / 1048576.0f, total / 1048576.0f, pct);
    } else if (total >= 1024) {
        n = snprintf(buf, len, "%u KB / %u KB (%d%%)", (unsigned)(sent / 1024), (unsigned)(total / 1024), pct);
    } else {
        n = snprintf(buf, len, "%u B / %u B (%d%%)", (unsigned)sent, (unsigned)total, pct);
    }
    if (rateMs >= 500 && n > 0 && (size_t)n < len) {
        snprintf(buf + n, len - n, "  |  %.1f KB/s", rateBytes / 1024.0f / (rateMs / 1000.0f));
    }
}

static uint32_t transfer_start_ms = 0;
static bool upload_finalized = true;
static size_t transfer_start_bytes = 0;

static String normalizeFolder(String folder) {
    folder.trim();
    while (folder.indexOf("//") >= 0) {
        folder.replace("//", "/");
    }
    if (!folder.startsWith("/")) folder = "/" + folder;
    if (!folder.endsWith("/")) folder += "/";
    return folder;
}

static String remoteDir(bool toFlash, const String& folder) {
    String dir = String(toFlash ? "/localfs" : "/sd") + folder;
    while (dir.endsWith("/")) dir.remove(dir.length() - 1);
    return dir;
}

static String parentFolder(const String& folder) {
    if (folder == "/") return folder;
    String f = folder.substring(0, folder.length() - 1);
    return f.substring(0, f.lastIndexOf('/') + 1);
}

static void updateUploadDestLabels() {
    if (upload_folder_label) {
        lv_label_set_text(upload_folder_label, upload_folder.c_str());
    }
    if (upload_path_label) {
        String path = remoteDir(upload_to_flash, upload_folder) + "/" + upload_display_name;
        lv_label_set_text_fmt(upload_path_label, "Path: %s", path.c_str());
    }
}

void UITabFiles::closeUploadDialog() {
    if (upload_dialog) {
        lv_obj_delete(upload_dialog);
        upload_dialog = nullptr;
    }
    upload_dest_dd = upload_folder_label = upload_path_label = nullptr;
}

static void (*remote_list_cb)(bool responded, const String &json) = nullptr;
static bool remote_list_pending = false;
static bool remote_list_collecting = false;
static String remote_list_json;
static lv_timer_t *remote_list_timer = nullptr;

void UITabFiles::finishRemoteList(bool responded) {
    if (!remote_list_pending) return;
    remote_list_pending = false;
    FluidNCClient::clearMessageCallback();
    if (remote_list_timer) {
        lv_timer_delete(remote_list_timer);
        remote_list_timer = nullptr;
    }
    auto cb = remote_list_cb;
    remote_list_cb = nullptr;
    if (cb) cb(responded, remote_list_json);
}

void UITabFiles::requestRemoteList(const String &dir, void (*cb)(bool responded, const String &json)) {
    if (remote_list_pending) finishRemoteList(false);
    remote_list_cb = cb;
    remote_list_json = "";
    remote_list_collecting = false;
    remote_list_pending = true;

    FluidNCClient::setMessageCallback([](const char* message) {
        String msg(message);
        while (msg.endsWith("\r") || msg.endsWith("\n")) msg.remove(msg.length() - 1);
        if (msg.startsWith("<") || msg.startsWith("[GC:") || msg.startsWith("[MSG:") ||
            msg == "PING" || msg.startsWith("PING:")) {
            return;
        }
        if (msg.startsWith("error:")) {
            finishRemoteList(false);
            return;
        }
        bool done = false;
        String last = msg.substring(msg.lastIndexOf('\n') + 1);
        last.trim();
        if (last.equalsIgnoreCase("ok")) {
            done = true;
            int nl = msg.lastIndexOf('\n');
            msg = nl >= 0 ? msg.substring(0, nl) : "";
        }
        if (msg.length() > 0) {
            if (msg.startsWith("[JSON:") || msg.startsWith("{")) remote_list_collecting = true;
            if (remote_list_collecting) {
                if (msg.startsWith("[JSON:")) {
                    msg.remove(0, 6);
                    if (msg.endsWith("]")) msg.remove(msg.length() - 1);
                }
                remote_list_json += msg;
            }
        }
        if (done && remote_list_collecting) finishRemoteList(true);
    });
    remote_list_timer = lv_timer_create([](lv_timer_t *t) {
        remote_list_timer = nullptr;
        Serial.println("[Files] Folder listing timed out");
        finishRemoteList(false);
    }, 5000, nullptr);
    lv_timer_set_repeat_count(remote_list_timer, 1);

    Serial.printf("[Files] Listing %s\n", dir.c_str());
    String cmd = "$Files/ListGcode=" + dir + "\n";
    FluidNCClient::sendCommand(cmd.c_str());
}

static lv_obj_t *browser_dialog = nullptr;
static lv_obj_t *browser_path_label = nullptr;
static lv_obj_t *browser_status_label = nullptr;
static lv_obj_t *browser_list = nullptr;
static String browser_folder = "/";
static bool browser_fallback_to_root = false;
static char browser_dir_names[100][128];

void UITabFiles::browserNavigate(const String &folder) {
    browser_folder = normalizeFolder(folder);
    if (browser_path_label) {
        lv_label_set_text(browser_path_label, (remoteDir(upload_to_flash, browser_folder) + "/").c_str());
    }
    if (browser_status_label) {
        lv_label_set_text(browser_status_label, "Loading...");
        lv_obj_set_style_text_color(browser_status_label, UITheme::UI_INFO, 0);
    }
    if (browser_list) lv_obj_clean(browser_list);

    requestRemoteList(remoteDir(upload_to_flash, browser_folder), [](bool responded, const String &json) {
        if (!browser_dialog || !browser_list) return;

        JsonDocument doc;
        bool parsed = responded && !deserializeJson(doc, json);
        if (!parsed || doc["error"].is<const char*>()) {
            if (browser_fallback_to_root && browser_folder != "/") {
                browser_fallback_to_root = false;
                browserNavigate("/");
                return;
            }
            lv_label_set_text(browser_status_label, parsed ? doc["error"].as<const char*>() : "No response from FluidNC");
            lv_obj_set_style_text_color(browser_status_label, UITheme::STATE_ALARM, 0);
            return;
        }
        browser_fallback_to_root = false;

        int folders = 0, files = 0;
        JsonArray entries = doc["files"].as<JsonArray>();
        for (int pass = 0; pass < 2; pass++) {
            for (JsonObject entry : entries) {
                String name = entry["name"].as<String>();
                bool is_dir = entry["size"].as<String>() == "-1";
                if (is_dir != (pass == 0)) continue;

                lv_obj_t *row = lv_obj_create(browser_list);
                lv_obj_set_size(row, ROW_W, ROW_H);
                lv_obj_set_style_bg_color(row, is_dir ? UITheme::BG_BUTTON : UITheme::BG_DARKER, 0);
                lv_obj_set_style_border_width(row, 1, 0);
                lv_obj_set_style_border_color(row, UITheme::BORDER_MEDIUM, 0);
                lv_obj_set_style_pad_all(row, 5, 0);
                lv_obj_set_style_radius(row, 3, 0);
                lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

                lv_obj_t *lbl = lv_label_create(row);
                lv_obj_set_style_text_font(lbl, FILES_FONT_ROW, 0);
                lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 8, 0);
                lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
                lv_obj_set_width(lbl, ROW_DIR_LBL_W);

                if (is_dir && folders < 100) {
                    strncpy(browser_dir_names[folders], name.c_str(), sizeof(browser_dir_names[0]) - 1);
                    browser_dir_names[folders][sizeof(browser_dir_names[0]) - 1] = '\0';
                    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_add_event_cb(row, [](lv_event_t *e) {
                        const char *dir_name = (const char*)lv_event_get_user_data(e);
                        browserNavigate(browser_folder + dir_name + "/");
                    }, LV_EVENT_CLICKED, browser_dir_names[folders]);
                    lv_label_set_text_fmt(lbl, LV_SYMBOL_DIRECTORY " %s", name.c_str());
                    lv_obj_set_style_text_color(lbl, UITheme::ACCENT_SECONDARY, 0);
                    folders++;
                } else {
                    lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);
                    lv_label_set_text(lbl, name.c_str());
                    lv_obj_set_style_text_color(lbl, UITheme::TEXT_DISABLED, 0);
                    files++;
                }
            }
        }
        lv_label_set_text_fmt(browser_status_label, "%d folder(s), %d file(s)", folders, files);
        lv_obj_set_style_text_color(browser_status_label, UITheme::UI_SUCCESS, 0);
    });
}

void UITabFiles::showFolderBrowser() {
    browser_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(browser_dialog, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(browser_dialog, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_bg_opa(browser_dialog, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(browser_dialog, 0, 0);
    lv_obj_set_style_radius(browser_dialog, 0, 0);
    lv_obj_set_style_pad_all(browser_dialog, 10, 0);
    lv_obj_clear_flag(browser_dialog, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(browser_dialog);
    lv_label_set_text_fmt(title, LV_SYMBOL_DIRECTORY " Choose a folder on %s",
                          upload_to_flash ? "FluidNC Flash" : "FluidNC SD Card");
    lv_obj_set_style_text_font(title, FILES_FONT_ROW, 0);
    lv_obj_set_style_text_color(title, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_set_pos(title, 5, 0);

    lv_obj_t *btn_up = lv_button_create(browser_dialog);
    lv_obj_set_size(btn_up, BTN_UP_W, TOP_CTRL_H);
    lv_obj_set_pos(btn_up, 5, 35);
    lv_obj_set_style_bg_color(btn_up, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(btn_up, [](lv_event_t *e) {
        browserNavigate(parentFolder(browser_folder));
    }, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *lbl_up = lv_label_create(btn_up);
    lv_label_set_text(lbl_up, LV_SYMBOL_UP " Up");
    lv_obj_set_style_text_font(lbl_up, FILES_FONT_TOP, 0);
    lv_obj_center(lbl_up);

    browser_path_label = lv_label_create(browser_dialog);
    lv_obj_set_style_text_font(browser_path_label, FILES_FONT_TOP, 0);
    lv_obj_set_style_text_color(browser_path_label, UITheme::ACCENT_SECONDARY, 0);
    lv_obj_set_pos(browser_path_label, BTN_UP_W + 25, 37);
    lv_label_set_long_mode(browser_path_label, LV_LABEL_LONG_DOT);
    lv_obj_set_width(browser_path_label, BROWSER_PATH_W);

    browser_status_label = lv_label_create(browser_dialog);
    lv_obj_set_style_text_font(browser_status_label, FILES_FONT_STATUS, 0);
    lv_obj_set_pos(browser_status_label, BTN_UP_W + 25, 64);

    browser_list = lv_obj_create(browser_dialog);
    lv_obj_set_size(browser_list, BROWSER_LIST_W, BROWSER_LIST_H);
    lv_obj_set_pos(browser_list, 5, 95);
    lv_obj_set_style_bg_color(browser_list, UITheme::BG_DARKER, LV_PART_MAIN);
    lv_obj_set_style_border_color(browser_list, UITheme::BORDER_LIGHT, LV_PART_MAIN);
    lv_obj_set_style_border_width(browser_list, 2, LV_PART_MAIN);
    lv_obj_set_style_pad_all(browser_list, 5, LV_PART_MAIN);
    lv_obj_set_flex_flow(browser_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(browser_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(browser_list, 6, 0);
    lv_obj_set_scroll_dir(browser_list, LV_DIR_VER);

    lv_obj_t *btn_select = lv_button_create(browser_dialog);
    lv_obj_set_size(btn_select, 280, TOP_CTRL_H);
    lv_obj_set_pos(btn_select, BROWSER_SEL_X, BROWSER_BTN_Y);
    lv_obj_set_style_bg_color(btn_select, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_add_event_cb(btn_select, [](lv_event_t *e) {
        upload_folder = browser_folder;
        updateUploadDestLabels();
        closeFolderBrowser();
    }, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *lbl_select = lv_label_create(btn_select);
    lv_label_set_text(lbl_select, LV_SYMBOL_OK " Select This Folder");
    lv_obj_set_style_text_font(lbl_select, FILES_FONT_TOP, 0);
    lv_obj_center(lbl_select);

    lv_obj_t *btn_cancel = lv_button_create(browser_dialog);
    lv_obj_set_size(btn_cancel, 200, TOP_CTRL_H);
    lv_obj_set_pos(btn_cancel, BROWSER_CAN_X, BROWSER_BTN_Y);
    lv_obj_set_style_bg_color(btn_cancel, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(btn_cancel, [](lv_event_t *e) {
        closeFolderBrowser();
    }, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
    lv_label_set_text(lbl_cancel, "Cancel");
    lv_obj_set_style_text_font(lbl_cancel, FILES_FONT_TOP, 0);
    lv_obj_center(lbl_cancel);

    browser_fallback_to_root = true;
    browserNavigate(upload_folder);
}

void UITabFiles::closeFolderBrowser() {
    if (remote_list_pending) finishRemoteList(false);
    if (browser_dialog) {
        lv_obj_delete(browser_dialog);
        browser_dialog = nullptr;
    }
    browser_path_label = browser_status_label = browser_list = nullptr;
}

enum class FolderCheck { Exists, Missing, Unknown };

void UITabFiles::startUpload() {
    if (FluidNCClient::isSerialMode()) {
        if (!FluidNCClient::startXModemUpload(upload_local_path, xmodem_remote_path, upload_display_name)) {
            closeXModemProgress(false, "Failed to start transfer task");
        }
    } else {
        if (!UploadManager::startUpload(upload_local_path, upload_display_name, upload_to_flash,
                                        upload_folder.c_str())) {
            closeUploadProgress(false, "Couldn't start the upload");
        }
    }
}

void UITabFiles::finishFolderCheck(int check) {
    FolderCheck result = (FolderCheck)check;
    bool serial = FluidNCClient::isSerialMode();
    bool is_default = upload_folder == normalizeFolder(FLUIDNC_UPLOAD_PATH);
    if (result == FolderCheck::Missing && (serial || !is_default)) {
        String dir = remoteDir(upload_to_flash, upload_folder);
        char msg[256];
        snprintf(msg, sizeof(msg), "Folder %s doesn't exist on FluidNC.\n%s", dir.c_str(),
                 serial ? "Create it from FluidNC's WebUI, or choose another folder."
                        : "Choose another folder.");
        if (serial) closeXModemProgress(false, msg);
        else closeUploadProgress(false, msg);
        return;
    }
    startUpload();
}

void UITabFiles::checkFolderThenUpload() {
    requestRemoteList(remoteDir(upload_to_flash, upload_folder), [](bool responded, const String &json) {
        FolderCheck result = FolderCheck::Unknown;
        if (responded) {
            if (json.indexOf("\"error\"") >= 0) result = FolderCheck::Missing;
            else if (json.indexOf("\"files\"") >= 0) result = FolderCheck::Exists;
        }
        finishFolderCheck((int)result);
    });
}

void UITabFiles::showUploadDialog(const char* filename, const char* fullPath, size_t fileSize) {
    closeUploadDialog();

    strncpy(upload_local_path, fullPath, sizeof(upload_local_path) - 1);
    upload_local_path[sizeof(upload_local_path) - 1] = '\0';
    strncpy(upload_display_name, filename, sizeof(upload_display_name) - 1);
    upload_display_name[sizeof(upload_display_name) - 1] = '\0';

    upload_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(upload_dialog, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(upload_dialog, lv_color_make(0, 0, 0), 0);
    lv_obj_set_style_bg_opa(upload_dialog, LV_OPA_70, 0);
    lv_obj_set_style_border_width(upload_dialog, 0, 0);
    lv_obj_clear_flag(upload_dialog, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *content = lv_obj_create(upload_dialog);
    lv_obj_set_size(content, 640, 340);
    lv_obj_center(content);
    lv_obj_set_style_bg_color(content, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_color(content, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_set_style_border_width(content, 3, 0);
    lv_obj_set_style_pad_all(content, 20, 0);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(content);
    lv_label_set_text(title, LV_SYMBOL_UPLOAD " Upload to FluidNC");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(title, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);

    char sizeText[48];
    if (fileSize >= 1048576) snprintf(sizeText, sizeof(sizeText), "%.2f MB", fileSize / 1048576.0f);
    else if (fileSize >= 1024) snprintf(sizeText, sizeof(sizeText), "%.1f KB", fileSize / 1024.0f);
    else snprintf(sizeText, sizeof(sizeText), "%u B", (unsigned)fileSize);
    lv_obj_t *lbl_filename = lv_label_create(content);
    lv_label_set_text_fmt(lbl_filename, "File: %s  (%s)", filename, sizeText);
    lv_obj_set_style_text_font(lbl_filename, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(lbl_filename, UITheme::TEXT_LIGHT, 0);
    lv_label_set_long_mode(lbl_filename, LV_LABEL_LONG_DOT);
    lv_obj_set_width(lbl_filename, 590);
    lv_obj_align(lbl_filename, LV_ALIGN_TOP_LEFT, 0, 42);

    lv_obj_t *lbl_dest = lv_label_create(content);
    lv_label_set_text(lbl_dest, "Destination:");
    lv_obj_set_style_text_font(lbl_dest, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(lbl_dest, UITheme::TEXT_LIGHT, 0);
    lv_obj_align(lbl_dest, LV_ALIGN_TOP_LEFT, 0, 88);

    upload_dest_dd = lv_dropdown_create(content);
    lv_dropdown_set_options(upload_dest_dd, "FluidNC SD Card\nFluidNC Flash");
    lv_dropdown_set_selected(upload_dest_dd, upload_to_flash ? 1 : 0);
    lv_obj_set_size(upload_dest_dd, 300, 44);
    lv_obj_align(upload_dest_dd, LV_ALIGN_TOP_LEFT, 130, 80);
    lv_obj_set_style_text_font(upload_dest_dd, &lv_font_montserrat_16, 0);
    lv_obj_set_style_bg_color(upload_dest_dd, UITheme::BG_BUTTON, 0);
    lv_obj_set_style_text_color(upload_dest_dd, lv_color_white(), 0);
    lv_obj_add_event_cb(upload_dest_dd, [](lv_event_t *e) {
        bool to_flash = lv_dropdown_get_selected(upload_dest_dd) == 1;
        if (to_flash != upload_to_flash) {
            upload_to_flash = to_flash;
            upload_folder = FLUIDNC_UPLOAD_PATH;
        }
        updateUploadDestLabels();
    }, LV_EVENT_VALUE_CHANGED, nullptr);

    lv_obj_t *lbl_folder = lv_label_create(content);
    lv_label_set_text(lbl_folder, "Folder:");
    lv_obj_set_style_text_font(lbl_folder, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(lbl_folder, UITheme::TEXT_LIGHT, 0);
    lv_obj_align(lbl_folder, LV_ALIGN_TOP_LEFT, 0, 146);

    upload_folder_label = lv_label_create(content);
    lv_obj_set_style_text_font(upload_folder_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(upload_folder_label, UITheme::ACCENT_SECONDARY, 0);
    lv_label_set_long_mode(upload_folder_label, LV_LABEL_LONG_DOT);
    lv_obj_set_width(upload_folder_label, 300);
    lv_obj_align(upload_folder_label, LV_ALIGN_TOP_LEFT, 130, 146);

    lv_obj_t *btn_browse = lv_btn_create(content);
    lv_obj_set_size(btn_browse, 150, 44);
    lv_obj_align(btn_browse, LV_ALIGN_TOP_LEFT, 440, 136);
    lv_obj_set_style_bg_color(btn_browse, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(btn_browse, [](lv_event_t *e) {
        showFolderBrowser();
    }, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *lbl_browse = lv_label_create(btn_browse);
    lv_label_set_text(lbl_browse, LV_SYMBOL_DIRECTORY " Change");
    lv_obj_set_style_text_font(lbl_browse, &lv_font_montserrat_16, 0);
    lv_obj_center(lbl_browse);

    upload_path_label = lv_label_create(content);
    lv_obj_set_style_text_font(upload_path_label, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(upload_path_label, UITheme::TEXT_DISABLED, 0);
    lv_label_set_long_mode(upload_path_label, LV_LABEL_LONG_DOT);
    lv_obj_set_width(upload_path_label, 590);
    lv_obj_align(upload_path_label, LV_ALIGN_TOP_LEFT, 0, 196);
    updateUploadDestLabels();

    lv_obj_t *btn_container = lv_obj_create(content);
    lv_obj_set_size(btn_container, 590, 60);
    lv_obj_set_flex_flow(btn_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_container, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_container, 0, 0);
    lv_obj_set_style_pad_all(btn_container, 0, 0);
    lv_obj_align(btn_container, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_clear_flag(btn_container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *btn_upload = lv_btn_create(btn_container);
    lv_obj_set_size(btn_upload, 180, 50);
    lv_obj_set_style_bg_color(btn_upload, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_add_event_cb(btn_upload, [](lv_event_t *e) {
        Serial.printf("[UITabFiles] Upload %s to %s\n", upload_display_name,
                      (remoteDir(upload_to_flash, upload_folder) + "/").c_str());

        closeUploadDialog();

        lv_timer_create([](lv_timer_t *timer) {
            lv_timer_delete(timer);
            if (FluidNCClient::isSerialMode()) {
                snprintf(xmodem_remote_path, sizeof(xmodem_remote_path), "%s/%s",
                         remoteDir(upload_to_flash, upload_folder).c_str(), upload_display_name);
                showXModemProgress(upload_display_name);
            } else {
                showUploadProgress(upload_display_name);
            }
            if (upload_folder == "/") {
                startUpload();
            } else {
                lv_obj_t *label = FluidNCClient::isSerialMode() ? xmodem_progress_label : upload_progress_label;
                if (label) lv_label_set_text(label, "Checking folder...");
                checkFolderThenUpload();
            }
        }, 50, nullptr);
    }, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *lbl_upload = lv_label_create(btn_upload);
    lv_label_set_text(lbl_upload, LV_SYMBOL_UPLOAD " Upload");
    lv_obj_set_style_text_font(lbl_upload, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_upload);

    lv_obj_t *btn_cancel = lv_btn_create(btn_container);
    lv_obj_set_size(btn_cancel, 180, 50);
    lv_obj_set_style_bg_color(btn_cancel, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(btn_cancel, [](lv_event_t *e) {
        closeUploadDialog();
    }, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
    lv_label_set_text(lbl_cancel, "Cancel");
    lv_obj_set_style_text_font(lbl_cancel, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_cancel);
}

void UITabFiles::showUploadProgress(const char* filename) {
    transfer_start_ms = 0;
    Serial.printf("[UITabFiles] showUploadProgress called for: %s\n", filename);
    
    if (upload_progress_dialog) {
        Serial.println("[UITabFiles] Deleting existing progress dialog");
        lv_obj_delete(upload_progress_dialog);
        upload_progress_dialog = nullptr;
        upload_progress_bar = nullptr;
        upload_progress_label = nullptr;
    }
    
    upload_progress_dialog = lv_obj_create(lv_scr_act());
    if (!upload_progress_dialog) {
        Serial.println("[UITabFiles] ERROR: Failed to create upload_progress_dialog!");
        return;
    }
    
    lv_obj_set_size(upload_progress_dialog, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(upload_progress_dialog, lv_color_make(0, 0, 0), 0);
    lv_obj_set_style_bg_opa(upload_progress_dialog, LV_OPA_70, 0);
    lv_obj_set_style_border_width(upload_progress_dialog, 0, 0);
    lv_obj_clear_flag(upload_progress_dialog, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_move_foreground(upload_progress_dialog);
    
    lv_obj_t *content = lv_obj_create(upload_progress_dialog);
    lv_obj_set_size(content, 600, 320);
    lv_obj_center(content);
    lv_obj_set_style_bg_color(content, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_color(content, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_set_style_border_width(content, 3, 0);
    lv_obj_set_style_pad_all(content, 20, 0);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);
    
    Serial.printf("[UITabFiles] Upload progress dialog created at %p\n", upload_progress_dialog);
    
    lv_obj_t *title = lv_label_create(content);
    lv_label_set_text(title, LV_SYMBOL_UPLOAD " Uploading...");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(title, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);
    
    lv_obj_t *lbl_filename = lv_label_create(content);
    lv_label_set_text_fmt(lbl_filename, "File: %s", filename);
    lv_obj_set_style_text_font(lbl_filename, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(lbl_filename, UITheme::TEXT_LIGHT, 0);
    lv_label_set_long_mode(lbl_filename, LV_LABEL_LONG_DOT);
    lv_obj_set_width(lbl_filename, 550);
    lv_obj_align(lbl_filename, LV_ALIGN_TOP_LEFT, 0, 45);
    
    upload_progress_bar = lv_bar_create(content);
    lv_obj_set_size(upload_progress_bar, 560, 30);
    lv_obj_align(upload_progress_bar, LV_ALIGN_TOP_LEFT, 0, 85);
    lv_bar_set_value(upload_progress_bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(upload_progress_bar, UITheme::BG_DARKER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(upload_progress_bar, UITheme::ACCENT_PRIMARY, LV_PART_INDICATOR);
    
    Serial.printf("[UITabFiles] Progress bar created at %p\n", upload_progress_bar);
    
    upload_progress_label = lv_label_create(content);
    lv_label_set_text(upload_progress_label, "0 KB / 0 KB (0%)");
    lv_obj_set_style_text_font(upload_progress_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(upload_progress_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_align(upload_progress_label, LV_ALIGN_TOP_LEFT, 0, 130);
    
    Serial.printf("[UITabFiles] Progress label created at %p\n", upload_progress_label);
    
    lv_obj_t *btn_cancel = lv_btn_create(content);
    lv_obj_set_size(btn_cancel, 180, 50);
    lv_obj_align(btn_cancel, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(btn_cancel, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(btn_cancel, [](lv_event_t *e) {
        lv_obj_t *btn = (lv_obj_t*)lv_event_get_target(e);
        if (!UploadManager::isUploading()) return;
        UploadManager::cancel();
        lv_obj_add_state(btn, LV_STATE_DISABLED);
        lv_obj_t *lbl = lv_obj_get_child(btn, 0);
        if (lbl) lv_label_set_text(lbl, "Cancelling...");
    }, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
    lv_label_set_text(lbl_cancel, LV_SYMBOL_CLOSE " Cancel");
    lv_obj_set_style_text_font(lbl_cancel, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_cancel);
    upload_finalized = false;
}

void UITabFiles::checkUploadProgress() {
    if (!upload_progress_dialog || upload_finalized) return;
    const HttpUploadState &st = UploadManager::state();
    if (st.active && st.totalBytes > 0) {
        static size_t last_bytes = (size_t)-1;
        if (st.bytesSent != last_bytes || transfer_start_ms == 0) {
            last_bytes = st.bytesSent;
            updateUploadProgress(st.bytesSent, st.totalBytes);
        }
    } else if (st.completed) {
        upload_finalized = true;
        if (st.success) updateUploadProgress(st.totalBytes, st.totalBytes);
        closeUploadProgress(st.success, st.error[0] ? st.error : nullptr);
    }
}

void UITabFiles::updateUploadProgress(size_t current, size_t total) {
    if (!upload_progress_bar || !upload_progress_label) {
        return;
    }
    
    int percent = total > 0 ? (int)((current * 100) / total) : 0;
    lv_bar_set_value(upload_progress_bar, percent, LV_ANIM_OFF);
    
    if (current == 0 || transfer_start_ms == 0) {
        transfer_start_ms = millis();
        transfer_start_bytes = current;
    }
    char prog_text[96];
    formatTransferProgress(prog_text, sizeof(prog_text), current, total,
                           current - transfer_start_bytes, millis() - transfer_start_ms);
    lv_label_set_text(upload_progress_label, prog_text);
}

void UITabFiles::closeUploadProgress(bool success, const char* error) {
    Serial.printf("[UITabFiles] closeUploadProgress called: success=%d, error=%s\n", success, error ? error : "null");
    
    if (!upload_progress_dialog) {
        Serial.println("[UITabFiles] upload_progress_dialog is null, already closed");
        return;
    }
    
    if (success) {
        lv_obj_t *content = lv_obj_get_child(upload_progress_dialog, 0);
        if (content) {
            lv_obj_t *title = lv_obj_get_child(content, 0);
            if (title) {
                lv_label_set_text(title, LV_SYMBOL_OK " UPLOAD COMPLETE");
                lv_obj_set_style_text_color(title, UITheme::UI_SUCCESS, 0);
            }
            
            uint32_t child_count = lv_obj_get_child_count(content);
            if (child_count > 0) {
                lv_obj_t *last_child = lv_obj_get_child(content, child_count - 1);
                if (last_child) {
                    lv_obj_delete(last_child);
                }
            }
            
            lv_obj_t *btn_container = lv_obj_create(content);
            lv_obj_set_size(btn_container, LV_PCT(100), 60);
            lv_obj_align(btn_container, LV_ALIGN_BOTTOM_MID, 0, 0);
            lv_obj_set_style_border_width(btn_container, 0, 0);
            lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);
            lv_obj_set_style_pad_all(btn_container, 0, 0);
            lv_obj_set_flex_flow(btn_container, LV_FLEX_FLOW_ROW);
            lv_obj_set_flex_align(btn_container, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
            
            lv_obj_t *btn_goto = lv_btn_create(btn_container);
            lv_obj_set_size(btn_goto, 250, 50);
            lv_obj_set_style_bg_color(btn_goto, UITheme::ACCENT_PRIMARY, 0);
            lv_obj_add_event_cb(btn_goto, [](lv_event_t *e) {
                if (upload_progress_dialog) {
                    lv_obj_delete(upload_progress_dialog);
                    upload_progress_dialog = nullptr;
                    upload_progress_bar = nullptr;
                    upload_progress_label = nullptr;
                }
                navigateToUploadDirectory();
            }, LV_EVENT_CLICKED, nullptr);
            
            lv_obj_t *lbl_goto = lv_label_create(btn_goto);
            lv_label_set_text(lbl_goto, LV_SYMBOL_DIRECTORY " Open Folder");
            lv_obj_set_style_text_font(lbl_goto, &lv_font_montserrat_18, 0);
            lv_obj_center(lbl_goto);
            
            lv_obj_t *btn_close = lv_btn_create(btn_container);
            lv_obj_set_size(btn_close, 180, 50);
            lv_obj_set_style_bg_color(btn_close, UITheme::BG_BUTTON, 0);
            lv_obj_set_style_border_color(btn_close, UITheme::BORDER_MEDIUM, 0);
            lv_obj_set_style_border_width(btn_close, 2, 0);
            lv_obj_add_event_cb(btn_close, [](lv_event_t *e) {
                if (upload_progress_dialog) {
                    lv_obj_delete(upload_progress_dialog);
                    upload_progress_dialog = nullptr;
                    upload_progress_bar = nullptr;
                    upload_progress_label = nullptr;
                }
            }, LV_EVENT_CLICKED, nullptr);
            
            lv_obj_t *lbl_close = lv_label_create(btn_close);
            lv_label_set_text(lbl_close, "Close");
            lv_obj_set_style_text_font(lbl_close, &lv_font_montserrat_18, 0);
            lv_obj_center(lbl_close);
        }
        
        lv_refr_now(NULL);
    } else {
        lv_obj_t *content = lv_obj_get_child(upload_progress_dialog, 0);
        if (content) {
            lv_obj_t *title = lv_obj_get_child(content, 0);
            if (title) {
                if (error && strstr(error, "cancelled")) {
                    lv_label_set_text(title, LV_SYMBOL_CLOSE " UPLOAD CANCELLED");
                    lv_obj_set_style_text_color(title, UITheme::UI_WARNING, 0);
                } else {
                    lv_label_set_text_fmt(title, LV_SYMBOL_WARNING " UPLOAD FAILED");
                    lv_obj_set_style_text_color(title, UITheme::STATE_ALARM, 0);
                }
            }
            
            if (upload_progress_label && error && !strstr(error, "cancelled")) {
                lv_label_set_long_mode(upload_progress_label, LV_LABEL_LONG_WRAP);
                lv_obj_set_width(upload_progress_label, 550);
                lv_label_set_text(upload_progress_label, error);
                lv_obj_set_style_text_color(upload_progress_label, UITheme::STATE_ALARM, 0);
            }
            
            uint32_t child_count = lv_obj_get_child_count(content);
            if (child_count > 0) {
                lv_obj_delete(lv_obj_get_child(content, child_count - 1));
            }
            lv_obj_t *btn_close = lv_btn_create(content);
            lv_obj_set_size(btn_close, 160, 50);
            lv_obj_align(btn_close, LV_ALIGN_BOTTOM_MID, 0, 0);
            lv_obj_set_style_bg_color(btn_close, UITheme::BG_BUTTON, 0);
            lv_obj_add_event_cb(btn_close, [](lv_event_t *e) {
                if (upload_progress_dialog) {
                    lv_obj_delete(upload_progress_dialog);
                    upload_progress_dialog = nullptr;
                    upload_progress_bar = nullptr;
                    upload_progress_label = nullptr;
                }
            }, LV_EVENT_CLICKED, nullptr);
            lv_obj_t *lbl_close = lv_label_create(btn_close);
            lv_label_set_text(lbl_close, "Close");
            lv_obj_set_style_text_font(lbl_close, &lv_font_montserrat_18, 0);
            lv_obj_center(lbl_close);
        }
        lv_refr_now(NULL);
    }
}

void UITabFiles::navigateToUploadDirectory() {
    Serial.println("[Files] Navigating to upload directory");

    current_storage = upload_to_flash ? StorageSource::FLUIDNC_FLASH : StorageSource::FLUIDNC_SD;

    if (storage_dropdown) {
        lv_dropdown_set_selected(storage_dropdown, static_cast<uint16_t>(current_storage));
    }

    current_path = remoteDir(upload_to_flash, upload_folder).c_str();

    if (upload_to_flash) {
        fluidnc_flash_cache.is_cached = false;
    } else {
        fluidnc_sd_cache.is_cached = false;
    }
    
    refreshFileList(current_path);
}

// ============================================================================
// XModem (wired) upload dialog and progress
// ============================================================================

void UITabFiles::showXModemProgress(const char* filename) {
    transfer_start_ms = 0;
    if (xmodem_progress_dialog) {
        lv_obj_delete(xmodem_progress_dialog);
        xmodem_progress_dialog = nullptr;
        xmodem_progress_bar    = nullptr;
        xmodem_progress_label  = nullptr;
    }

    xmodem_progress_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(xmodem_progress_dialog, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(xmodem_progress_dialog, lv_color_make(0, 0, 0), 0);
    lv_obj_set_style_bg_opa(xmodem_progress_dialog, LV_OPA_70, 0);
    lv_obj_set_style_border_width(xmodem_progress_dialog, 0, 0);
    lv_obj_clear_flag(xmodem_progress_dialog, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_move_foreground(xmodem_progress_dialog);

    lv_obj_t *content = lv_obj_create(xmodem_progress_dialog);
    lv_obj_set_size(content, 600, 350);
    lv_obj_center(content);
    lv_obj_set_style_bg_color(content, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_color(content, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_set_style_border_width(content, 3, 0);
    lv_obj_set_style_pad_all(content, 20, 0);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(content);
    lv_label_set_text(title, LV_SYMBOL_UPLOAD " XModem Transfer...");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(title, UITheme::ACCENT_PRIMARY, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *lbl_file = lv_label_create(content);
    lv_label_set_text_fmt(lbl_file, "File: %s", filename);
    lv_obj_set_style_text_font(lbl_file, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(lbl_file, UITheme::TEXT_LIGHT, 0);
    lv_label_set_long_mode(lbl_file, LV_LABEL_LONG_DOT);
    lv_obj_set_width(lbl_file, 550);
    lv_obj_align(lbl_file, LV_ALIGN_TOP_LEFT, 0, 45);

    lv_obj_t *lbl_dest = lv_label_create(content);
    lv_label_set_text_fmt(lbl_dest, "Destination: %s", xmodem_remote_path);
    lv_obj_set_style_text_font(lbl_dest, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(lbl_dest, UITheme::TEXT_DISABLED, 0);
    lv_label_set_long_mode(lbl_dest, LV_LABEL_LONG_DOT);
    lv_obj_set_width(lbl_dest, 550);
    lv_obj_align(lbl_dest, LV_ALIGN_TOP_LEFT, 0, 75);

    xmodem_progress_bar = lv_bar_create(content);
    lv_obj_set_size(xmodem_progress_bar, 560, 30);
    lv_obj_align(xmodem_progress_bar, LV_ALIGN_TOP_LEFT, 0, 110);
    lv_bar_set_value(xmodem_progress_bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(xmodem_progress_bar, UITheme::BG_DARKER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(xmodem_progress_bar, UITheme::ACCENT_PRIMARY, LV_PART_INDICATOR);

    xmodem_progress_label = lv_label_create(content);
    lv_label_set_text(xmodem_progress_label, "Waiting for FluidNC...");
    lv_label_set_long_mode(xmodem_progress_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(xmodem_progress_label, 550);
    lv_obj_set_style_text_font(xmodem_progress_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(xmodem_progress_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_align(xmodem_progress_label, LV_ALIGN_TOP_LEFT, 0, 155);

    lv_obj_t *btn_cancel = lv_btn_create(content);
    lv_obj_set_size(btn_cancel, 180, 50);
    lv_obj_align(btn_cancel, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(btn_cancel, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(btn_cancel, [](lv_event_t *e) {
        lv_obj_t *btn = (lv_obj_t*)lv_event_get_target(e);
        if (!FluidNCClient::isXModemTransferActive()) return;
        FluidNCClient::cancelXModemUpload();
        lv_obj_add_state(btn, LV_STATE_DISABLED);
        lv_obj_t *lbl = lv_obj_get_child(btn, 0);
        if (lbl) lv_label_set_text(lbl, "Cancelling...");
    }, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
    lv_label_set_text(lbl_cancel, LV_SYMBOL_CLOSE " Cancel");
    lv_obj_set_style_text_font(lbl_cancel, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_cancel);

    lv_refr_now(NULL);
}

void UITabFiles::closeXModemProgress(bool success, const char* error) {
    if (!xmodem_progress_dialog) return;

    xmodem_progress_bar   = nullptr;
    xmodem_progress_label = nullptr;

    lv_obj_t *content = lv_obj_get_child(xmodem_progress_dialog, 0);
    if (!content) return;

    bool cancelled = !success && error && strcmp(error, XModemSender::CANCELLED) == 0;
    lv_obj_t *title = lv_obj_get_child(content, 0);
    if (title) {
        if (success) {
            lv_label_set_text(title, LV_SYMBOL_OK " Transfer Complete");
            lv_obj_set_style_text_color(title, UITheme::UI_SUCCESS, 0);
        } else if (cancelled) {
            lv_label_set_text(title, LV_SYMBOL_CLOSE " Transfer Cancelled");
            lv_obj_set_style_text_color(title, UITheme::UI_WARNING, 0);
        } else {
            lv_label_set_text(title, LV_SYMBOL_WARNING " Transfer Failed");
            lv_obj_set_style_text_color(title, UITheme::STATE_ALARM, 0);
        }
    }

    lv_obj_t *status_lbl = lv_obj_get_child(content, 4);
    if (status_lbl) {
        const XModemTransferState& st = FluidNCClient::getXModemState();
        char problems[96] = "";
        if (st.naks || st.timeouts) {
            snprintf(problems, sizeof(problems), "%u rejected, %u timed out%s",
                     (unsigned)st.naks, (unsigned)st.timeouts,
                     st.smallBlocks ? " (switched to small blocks)" : "");
        }
        if (success) {
            uint32_t ms = transfer_start_ms ? millis() - transfer_start_ms : 0;
            char done_text[160];
            if (ms >= 500 && st.totalBytes > transfer_start_bytes) {
                snprintf(done_text, sizeof(done_text), "Transferred %u KB in %.1f s (%.1f KB/s)",
                         (unsigned)(st.totalBytes / 1024), ms / 1000.0f,
                         (st.totalBytes - transfer_start_bytes) / 1024.0f / (ms / 1000.0f));
            } else {
                snprintf(done_text, sizeof(done_text), "File transferred successfully");
            }
            if (problems[0]) {
                size_t n = strlen(done_text);
                snprintf(done_text + n, sizeof(done_text) - n, "\nBlocks resent: %s", problems);
            }
            lv_label_set_text(status_lbl, done_text);
            lv_obj_set_style_text_color(status_lbl, UITheme::UI_SUCCESS, 0);
        } else if (cancelled) {
            lv_label_set_text(status_lbl, "Upload cancelled");
            lv_obj_set_style_text_color(status_lbl, UITheme::UI_WARNING, 0);
        } else {
            if (problems[0]) {
                lv_label_set_text_fmt(status_lbl, "Error: %s\nBlocks resent: %s", error ? error : "unknown", problems);
            } else {
                lv_label_set_text_fmt(status_lbl, "Error: %s", error ? error : "unknown");
            }
            lv_obj_set_style_text_color(status_lbl, UITheme::STATE_ALARM, 0);
        }
    }

    uint32_t n = lv_obj_get_child_count(content);
    if (n > 0) {
        lv_obj_delete(lv_obj_get_child(content, n - 1));
    }
    lv_obj_t *btn_row = lv_obj_create(content);
    lv_obj_set_size(btn_row, LV_PCT(100), 60);
    lv_obj_align(btn_row, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_border_width(btn_row, 0, 0);
    lv_obj_set_style_bg_opa(btn_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_all(btn_row, 0, 0);
    lv_obj_set_flex_flow(btn_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_row, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(btn_row, LV_OBJ_FLAG_SCROLLABLE);

    if (success) {
        lv_obj_t *btn_goto = lv_btn_create(btn_row);
        lv_obj_set_size(btn_goto, 220, 50);
        lv_obj_set_style_bg_color(btn_goto, UITheme::ACCENT_PRIMARY, 0);
        lv_obj_add_event_cb(btn_goto, [](lv_event_t *e) {
            if (xmodem_progress_dialog) {
                lv_obj_delete(xmodem_progress_dialog);
                xmodem_progress_dialog = nullptr;
                xmodem_progress_bar    = nullptr;
                xmodem_progress_label  = nullptr;
            }
            navigateToUploadDirectory();
        }, LV_EVENT_CLICKED, nullptr);
        lv_obj_t *gl = lv_label_create(btn_goto);
        lv_label_set_text(gl, LV_SYMBOL_DIRECTORY " Open Folder");
        lv_obj_set_style_text_font(gl, &lv_font_montserrat_18, 0);
        lv_obj_center(gl);
    }

    lv_obj_t *btn_close = lv_btn_create(btn_row);
    lv_obj_set_size(btn_close, 160, 50);
    lv_obj_set_style_bg_color(btn_close, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(btn_close, [](lv_event_t *e) {
        if (xmodem_progress_dialog) {
            lv_obj_delete(xmodem_progress_dialog);
            xmodem_progress_dialog = nullptr;
            xmodem_progress_bar    = nullptr;
            xmodem_progress_label  = nullptr;
        }
    }, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *bl = lv_label_create(btn_close);
    lv_label_set_text(bl, "Close");
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_18, 0);
    lv_obj_center(bl);

    lv_refr_now(NULL);
}

void UITabFiles::checkXModemProgress() {
    if (!FluidNCClient::isXModemTransferActive() && !xmodem_progress_dialog) {
        return;
    }

    const XModemTransferState& state = FluidNCClient::getXModemState();

    if (state.active && !state.completed) {
        if (xmodem_progress_bar && state.totalBytes > 0) {
            int pct = (int)((state.bytesSent * 100) / state.totalBytes);
            lv_bar_set_value(xmodem_progress_bar, pct, LV_ANIM_OFF);
        }
        if (xmodem_progress_label && state.totalBytes > 0 && state.bytesSent > 0) {
            if (transfer_start_ms == 0) {
                transfer_start_ms = millis();
                transfer_start_bytes = state.bytesSent;
            }
            char prog_text[96];
            formatTransferProgress(prog_text, sizeof(prog_text), state.bytesSent, state.totalBytes,
                                   state.bytesSent - transfer_start_bytes, millis() - transfer_start_ms);
            lv_label_set_text(xmodem_progress_label, prog_text);
        }
        return;
    }

    if (state.completed && xmodem_progress_dialog && xmodem_progress_bar) {
        if (state.success) {
            lv_bar_set_value(xmodem_progress_bar, 100, LV_ANIM_OFF);
        }
        closeXModemProgress(state.success,
                            state.error[0] ? state.error : nullptr);
    }
}