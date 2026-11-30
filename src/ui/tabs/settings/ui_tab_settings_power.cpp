#include "ui/tabs/settings/ui_tab_settings_power.h"
#include "ui/ui_theme.h"
#include "config.h"
#include "core/power_manager.h"

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const PWR_FONT_SECTION = &lv_font_montserrat_22;
static const lv_font_t *const PWR_FONT_LABEL   = &lv_font_montserrat_22;
static const lv_font_t *const PWR_FONT_DD      = &lv_font_montserrat_20;
static const lv_font_t *const PWR_FONT_NOTE    = &lv_font_montserrat_16;
static const lv_font_t *const PWR_FONT_BTN     = &lv_font_montserrat_20;
static const lv_font_t *const PWR_FONT_STATUS  = &lv_font_montserrat_18;

static constexpr int PWR_LEFT_X       = 24;
static constexpr int PWR_LEFT_CTRL_X  = 185;
static constexpr int PWR_RIGHT_X      = 410;
static constexpr int PWR_RIGHT_CTRL_X = 575;

static constexpr int PWR_SEC_Y        = 16;
static constexpr int PWR_SW_W         = 64;
static constexpr int PWR_SW_H         = 34;
static constexpr int PWR_SW_Y         = 68;

static constexpr int PWR_DD_W         = 170;
static constexpr int PWR_DD_H         = 54;
static constexpr int PWR_DD_PAD_TOP   = 13;

static constexpr int PWR_ROW1_LBL_Y   = 74;
static constexpr int PWR_ROW1_DD_Y    = 58;
static constexpr int PWR_ROW2_LBL_Y   = 142;
static constexpr int PWR_ROW2_DD_Y    = 126;
static constexpr int PWR_ROW3_LBL_Y   = 210;
static constexpr int PWR_ROW3_DD_Y    = 194;

static constexpr int PWR_NOTE_Y       = 272;
static constexpr int PWR_NOTE_W       = 760;

static constexpr int PWR_BTN_W        = 220;
static constexpr int PWR_BTN_H        = 58;
static constexpr int PWR_BTN_Y        = 355;
static constexpr int PWR_BTN_RESET_X  = 264;
static constexpr int PWR_STATUS_Y     = 422;
#else
// Layout constants for 800x480 display
static const lv_font_t *const PWR_FONT_SECTION = &lv_font_montserrat_18;
static const lv_font_t *const PWR_FONT_LABEL   = &lv_font_montserrat_18;
static const lv_font_t *const PWR_FONT_DD      = &lv_font_montserrat_18;
static const lv_font_t *const PWR_FONT_NOTE    = &lv_font_montserrat_14;
static const lv_font_t *const PWR_FONT_BTN     = &lv_font_montserrat_16;
static const lv_font_t *const PWR_FONT_STATUS  = &lv_font_montserrat_16;

static constexpr int PWR_LEFT_X       = 20;
static constexpr int PWR_LEFT_CTRL_X  = 140;
static constexpr int PWR_RIGHT_X      = 300;
static constexpr int PWR_RIGHT_CTRL_X = 420;

static constexpr int PWR_SEC_Y        = 20;
static constexpr int PWR_SW_W         = 50;
static constexpr int PWR_SW_H         = 25;
static constexpr int PWR_SW_Y         = 65;

static constexpr int PWR_DD_W         = 130;
static constexpr int PWR_DD_H         = 48;
static constexpr int PWR_DD_PAD_TOP   = 12;

static constexpr int PWR_ROW1_LBL_Y   = 70;
static constexpr int PWR_ROW1_DD_Y    = 56;
static constexpr int PWR_ROW2_LBL_Y   = 120;
static constexpr int PWR_ROW2_DD_Y    = 107;
static constexpr int PWR_ROW3_LBL_Y   = 172;
static constexpr int PWR_ROW3_DD_Y    = 158;

static constexpr int PWR_NOTE_Y       = 215;
static constexpr int PWR_NOTE_W       = 760;

static constexpr int PWR_BTN_W        = 180;
static constexpr int PWR_BTN_H        = 50;
static constexpr int PWR_BTN_Y        = 280;
static constexpr int PWR_BTN_RESET_X  = 220;
static constexpr int PWR_STATUS_Y     = 335;
#endif

// Global references for UI elements
static lv_obj_t *power_mgmt_switch = NULL;
static lv_obj_t *dim_timeout_dropdown = NULL;
static lv_obj_t *sleep_timeout_dropdown = NULL;
static lv_obj_t *normal_brightness_dropdown = NULL;
static lv_obj_t *dim_brightness_dropdown = NULL;
static lv_obj_t *deep_sleep_timeout_dropdown = NULL;
static lv_obj_t *status_label = NULL;

// Forward declarations for event handlers
static void btn_save_power_event_handler(lv_event_t *e);
static void btn_reset_event_handler(lv_event_t *e);
static void power_mgmt_switch_event_handler(lv_event_t *e);

static void style_power_dropdown(lv_obj_t *dd, int x, int y) {
    lv_obj_set_size(dd, PWR_DD_W, PWR_DD_H);
    lv_obj_set_style_pad_top(dd, PWR_DD_PAD_TOP, LV_PART_MAIN);
    lv_obj_set_pos(dd, x, y);
    lv_obj_set_style_text_font(dd, PWR_FONT_DD, 0);
    lv_obj_t *list = lv_dropdown_get_list(dd);
    if (list) {
        lv_obj_set_style_text_font(list, PWR_FONT_DD, 0);
    }
}

void UITabSettingsPower::create(lv_obj_t *tab) {
    // Set dark background
    lv_obj_set_style_bg_color(tab, UITheme::BG_MEDIUM, LV_PART_MAIN);
    
    // Disable scrolling for fixed layout
    lv_obj_clear_flag(tab, LV_OBJ_FLAG_SCROLLABLE);
    
    // === Power Management Section ===
    lv_obj_t *section_title = lv_label_create(tab);
    lv_label_set_text(section_title, "POWER MANAGEMENT");
    lv_obj_set_style_text_font(section_title, PWR_FONT_SECTION, 0);
    lv_obj_set_style_text_color(section_title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(section_title, PWR_LEFT_X, PWR_SEC_Y);
    
    // Column 1: Left side
    // Enable power management switch
    lv_obj_t *pm_label = lv_label_create(tab);
    lv_label_set_text(pm_label, "Enabled:");
    lv_obj_set_style_text_font(pm_label, PWR_FONT_LABEL, 0);
    lv_obj_set_style_text_color(pm_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(pm_label, PWR_LEFT_X, PWR_ROW1_LBL_Y);
    
    power_mgmt_switch = lv_switch_create(tab);
    lv_obj_set_size(power_mgmt_switch, PWR_SW_W, PWR_SW_H);
    lv_obj_set_pos(power_mgmt_switch, PWR_LEFT_CTRL_X, PWR_SW_Y);
    if (PowerManager::isEnabled()) {
        lv_obj_add_state(power_mgmt_switch, LV_STATE_CHECKED);
    }
    lv_obj_add_event_cb(power_mgmt_switch, power_mgmt_switch_event_handler, LV_EVENT_VALUE_CHANGED, NULL);
    
    // Dim timeout dropdown
    lv_obj_t *dim_label = lv_label_create(tab);
    lv_label_set_text(dim_label, "Dim After:");
    lv_obj_set_style_text_font(dim_label, PWR_FONT_LABEL, 0);
    lv_obj_set_style_text_color(dim_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(dim_label, PWR_LEFT_X, PWR_ROW2_LBL_Y);
    
    dim_timeout_dropdown = lv_dropdown_create(tab);
    lv_dropdown_set_options(dim_timeout_dropdown, "Disabled\n15 sec\n30 sec\n45 sec\n60 sec\n90 sec\n2 min\n5 min");
    style_power_dropdown(dim_timeout_dropdown, PWR_LEFT_CTRL_X, PWR_ROW2_DD_Y);
    
    uint32_t dim_sec = PowerManager::getDimTimeout();
    uint16_t dim_idx = 2;
    if (dim_sec == 0) dim_idx = 0;
    else if (dim_sec == 15) dim_idx = 1;
    else if (dim_sec == 30) dim_idx = 2;
    else if (dim_sec == 45) dim_idx = 3;
    else if (dim_sec == 60) dim_idx = 4;
    else if (dim_sec == 90) dim_idx = 5;
    else if (dim_sec == 120) dim_idx = 6;
    else if (dim_sec == 300) dim_idx = 7;
    lv_dropdown_set_selected(dim_timeout_dropdown, dim_idx);
    
    // Sleep timeout dropdown
    lv_obj_t *sleep_label = lv_label_create(tab);
    lv_label_set_text(sleep_label, "Sleep After:");
    lv_obj_set_style_text_font(sleep_label, PWR_FONT_LABEL, 0);
    lv_obj_set_style_text_color(sleep_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(sleep_label, PWR_LEFT_X, PWR_ROW3_LBL_Y);
    
    sleep_timeout_dropdown = lv_dropdown_create(tab);
    lv_dropdown_set_options(sleep_timeout_dropdown, "Disabled\n1 min\n2 min\n5 min\n10 min\n15 min\n30 min\n60 min");
    style_power_dropdown(sleep_timeout_dropdown, PWR_LEFT_CTRL_X, PWR_ROW3_DD_Y);
    
    uint32_t sleep_sec = PowerManager::getSleepTimeout();
    uint16_t sleep_idx = 3;
    if (sleep_sec == 0) sleep_idx = 0;
    else if (sleep_sec == 60) sleep_idx = 1;
    else if (sleep_sec == 120) sleep_idx = 2;
    else if (sleep_sec == 300) sleep_idx = 3;
    else if (sleep_sec == 600) sleep_idx = 4;
    else if (sleep_sec == 900) sleep_idx = 5;
    else if (sleep_sec == 1800) sleep_idx = 6;
    else if (sleep_sec == 3600) sleep_idx = 7;
    lv_dropdown_set_selected(sleep_timeout_dropdown, sleep_idx);
    
    // Column 2: Right side
    // Normal brightness dropdown
    lv_obj_t *normal_brightness_label = lv_label_create(tab);
    lv_label_set_text(normal_brightness_label, "Brightness:");
    lv_obj_set_style_text_font(normal_brightness_label, PWR_FONT_LABEL, 0);
    lv_obj_set_style_text_color(normal_brightness_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(normal_brightness_label, PWR_RIGHT_X, PWR_ROW1_LBL_Y);
    
    normal_brightness_dropdown = lv_dropdown_create(tab);
    lv_dropdown_set_options(normal_brightness_dropdown, "25%\n50%\n75%\n100%");
    style_power_dropdown(normal_brightness_dropdown, PWR_RIGHT_CTRL_X, PWR_ROW1_DD_Y);
    
    uint8_t normal_bright = PowerManager::getNormalBrightness();
    uint16_t normal_idx = 3;
    if (normal_bright <= 25) normal_idx = 0;
    else if (normal_bright <= 50) normal_idx = 1;
    else if (normal_bright <= 75) normal_idx = 2;
    else normal_idx = 3;
    lv_dropdown_set_selected(normal_brightness_dropdown, normal_idx);
    
    // Dim brightness dropdown
    lv_obj_t *brightness_label = lv_label_create(tab);
    lv_label_set_text(brightness_label, "Dim Level:");
    lv_obj_set_style_text_font(brightness_label, PWR_FONT_LABEL, 0);
    lv_obj_set_style_text_color(brightness_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(brightness_label, PWR_RIGHT_X, PWR_ROW2_LBL_Y);
    
    dim_brightness_dropdown = lv_dropdown_create(tab);
    lv_dropdown_set_options(dim_brightness_dropdown, "5%\n10%\n25%\n50%");
    style_power_dropdown(dim_brightness_dropdown, PWR_RIGHT_CTRL_X, PWR_ROW2_DD_Y);
    
    uint8_t dim_bright = PowerManager::getDimBrightness();
    uint16_t bright_idx = 2;
    if (dim_bright <= 5) bright_idx = 0;
    else if (dim_bright <= 10) bright_idx = 1;
    else if (dim_bright <= 25) bright_idx = 2;
    else bright_idx = 3;
    lv_dropdown_set_selected(dim_brightness_dropdown, bright_idx);
    
    // Deep Sleep label
    lv_obj_t *deep_sleep_label = lv_label_create(tab);
    lv_label_set_text(deep_sleep_label, "Deep Sleep:");
    lv_obj_set_style_text_font(deep_sleep_label, PWR_FONT_LABEL, 0);
    lv_obj_set_style_text_color(deep_sleep_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(deep_sleep_label, PWR_RIGHT_X, PWR_ROW3_LBL_Y);
    
    // Deep Sleep timeout dropdown
    deep_sleep_timeout_dropdown = lv_dropdown_create(tab);
    lv_dropdown_set_options(deep_sleep_timeout_dropdown, "Disabled\n5 min\n10 min\n15 min\n30 min\n60 min\n90 min");
    style_power_dropdown(deep_sleep_timeout_dropdown, PWR_RIGHT_CTRL_X, PWR_ROW3_DD_Y);
    
    uint32_t deep_sleep_sec = PowerManager::getDeepSleepTimeout();
    uint16_t deep_idx = 3;
    if (deep_sleep_sec == 0) deep_idx = 0;
    else if (deep_sleep_sec <= 300) deep_idx = 1;
    else if (deep_sleep_sec <= 600) deep_idx = 2;
    else if (deep_sleep_sec <= 900) deep_idx = 3;
    else if (deep_sleep_sec <= 1800) deep_idx = 4;
    else if (deep_sleep_sec <= 3600) deep_idx = 5;
    else deep_idx = 6;
    lv_dropdown_set_selected(deep_sleep_timeout_dropdown, deep_idx);
    
    // Explanatory note about IDLE/OFFLINE only
    lv_obj_t *note_label = lv_label_create(tab);
    lv_label_set_text(note_label, "Note: Power management is only active during IDLE or OFFLINE states.");
    lv_obj_set_pos(note_label, PWR_LEFT_X, PWR_NOTE_Y);
    lv_obj_set_style_text_font(note_label, PWR_FONT_NOTE, 0);
    lv_obj_set_style_text_color(note_label, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_width(note_label, PWR_NOTE_W);
    
    // Enable/disable power management controls based on switch state
    if (!PowerManager::isEnabled()) {
        lv_obj_add_state(dim_timeout_dropdown, LV_STATE_DISABLED);
        lv_obj_add_state(sleep_timeout_dropdown, LV_STATE_DISABLED);
        lv_obj_add_state(normal_brightness_dropdown, LV_STATE_DISABLED);
        lv_obj_add_state(dim_brightness_dropdown, LV_STATE_DISABLED);
        lv_obj_add_state(deep_sleep_timeout_dropdown, LV_STATE_DISABLED);
    }
    
    // === Action Buttons ===
    lv_obj_t *btn_save = lv_button_create(tab);
    lv_obj_set_size(btn_save, PWR_BTN_W, PWR_BTN_H);
    lv_obj_set_pos(btn_save, PWR_LEFT_X, PWR_BTN_Y);
    lv_obj_set_style_bg_color(btn_save, UITheme::BTN_PLAY, LV_PART_MAIN);
    lv_obj_t *lbl_save = lv_label_create(btn_save);
    lv_label_set_text(lbl_save, "Save Settings");
    lv_obj_set_style_text_font(lbl_save, PWR_FONT_BTN, 0);
    lv_obj_center(lbl_save);
    lv_obj_add_event_cb(btn_save, btn_save_power_event_handler, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *btn_reset = lv_button_create(tab);
    lv_obj_set_size(btn_reset, PWR_BTN_W, PWR_BTN_H);
    lv_obj_set_pos(btn_reset, PWR_BTN_RESET_X, PWR_BTN_Y);
    lv_obj_set_style_bg_color(btn_reset, UITheme::BG_BUTTON, LV_PART_MAIN);
    lv_obj_t *lbl_reset = lv_label_create(btn_reset);
    lv_label_set_text(lbl_reset, "Reset Defaults");
    lv_obj_set_style_text_font(lbl_reset, PWR_FONT_BTN, 0);
    lv_obj_center(lbl_reset);
    lv_obj_add_event_cb(btn_reset, btn_reset_event_handler, LV_EVENT_CLICKED, NULL);
    
    // Status label
    status_label = lv_label_create(tab);
    lv_label_set_text(status_label, "");
    lv_obj_set_style_text_font(status_label, PWR_FONT_STATUS, 0);
    lv_obj_set_pos(status_label, PWR_LEFT_X, PWR_STATUS_Y);
}

// Save button event handler
static void btn_save_power_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        bool pm_enabled = lv_obj_has_state(power_mgmt_switch, LV_STATE_CHECKED);
        PowerManager::setEnabled(pm_enabled);
        
        uint16_t dim_idx = lv_dropdown_get_selected(dim_timeout_dropdown);
        uint32_t dim_seconds[] = {0, 15, 30, 45, 60, 90, 120, 300};
        if (dim_idx < 8) {
            PowerManager::setDimTimeout(dim_seconds[dim_idx]);
        }
        
        uint16_t sleep_idx = lv_dropdown_get_selected(sleep_timeout_dropdown);
        uint32_t sleep_seconds[] = {0, 60, 120, 300, 600, 900, 1800, 3600};
        if (sleep_idx < 8) {
            PowerManager::setSleepTimeout(sleep_seconds[sleep_idx]);
        }
        
        uint16_t normal_idx = lv_dropdown_get_selected(normal_brightness_dropdown);
        uint8_t normal_brightness_values[] = {25, 50, 75, 100};
        if (normal_idx < 4) {
            PowerManager::setNormalBrightness(normal_brightness_values[normal_idx]);
        }
        
        uint16_t bright_idx = lv_dropdown_get_selected(dim_brightness_dropdown);
        uint8_t brightness_values[] = {5, 10, 25, 50};
        if (bright_idx < 4) {
            PowerManager::setDimBrightness(brightness_values[bright_idx]);
        }
        
        uint16_t deep_idx = lv_dropdown_get_selected(deep_sleep_timeout_dropdown);
        uint32_t deep_sleep_seconds[] = {0, 300, 600, 900, 1800, 3600, 5400};
        if (deep_idx < 7) {
            PowerManager::setDeepSleepTimeout(deep_sleep_seconds[deep_idx]);
        }
        
        PowerManager::saveSettings();
        PowerManager::applyNormalBrightness();
        
        if (status_label != NULL) {
            lv_label_set_text(status_label, "Settings saved!");
            lv_obj_set_style_text_color(status_label, UITheme::UI_SUCCESS, 0);
        }
    }
}

// Reset to defaults button event handler
static void btn_reset_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        lv_obj_add_state(power_mgmt_switch, LV_STATE_CHECKED);
        lv_dropdown_set_selected(dim_timeout_dropdown, 2);
        lv_dropdown_set_selected(sleep_timeout_dropdown, 3);
        lv_dropdown_set_selected(normal_brightness_dropdown, 3);
        lv_dropdown_set_selected(dim_brightness_dropdown, 2);
        lv_dropdown_set_selected(deep_sleep_timeout_dropdown, 3);
        
        lv_obj_clear_state(dim_timeout_dropdown, LV_STATE_DISABLED);
        lv_obj_clear_state(sleep_timeout_dropdown, LV_STATE_DISABLED);
        lv_obj_clear_state(normal_brightness_dropdown, LV_STATE_DISABLED);
        lv_obj_clear_state(dim_brightness_dropdown, LV_STATE_DISABLED);
        lv_obj_clear_state(deep_sleep_timeout_dropdown, LV_STATE_DISABLED);
        
        if (status_label != NULL) {
            lv_label_set_text(status_label, "Reset to defaults");
            lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
        }
        Serial.println("Power Reset button clicked");
    }
}

// Power management switch event handler
static void power_mgmt_switch_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_VALUE_CHANGED) {
        bool enabled = lv_obj_has_state(power_mgmt_switch, LV_STATE_CHECKED);
        
        if (enabled) {
            lv_obj_clear_state(dim_timeout_dropdown, LV_STATE_DISABLED);
            lv_obj_clear_state(sleep_timeout_dropdown, LV_STATE_DISABLED);
            lv_obj_clear_state(normal_brightness_dropdown, LV_STATE_DISABLED);
            lv_obj_clear_state(dim_brightness_dropdown, LV_STATE_DISABLED);
            lv_obj_clear_state(deep_sleep_timeout_dropdown, LV_STATE_DISABLED);
        } else {
            lv_obj_add_state(dim_timeout_dropdown, LV_STATE_DISABLED);
            lv_obj_add_state(sleep_timeout_dropdown, LV_STATE_DISABLED);
            lv_obj_add_state(normal_brightness_dropdown, LV_STATE_DISABLED);
            lv_obj_add_state(dim_brightness_dropdown, LV_STATE_DISABLED);
            lv_obj_add_state(deep_sleep_timeout_dropdown, LV_STATE_DISABLED);
        }
    }
}