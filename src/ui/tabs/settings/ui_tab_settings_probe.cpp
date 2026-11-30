#include "ui/tabs/settings/ui_tab_settings_probe.h"
#include "ui/ui_theme.h"
#include "ui/machine_config.h"
#include "config.h"
#include <Preferences.h>

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const PRB_SET_FONT_TITLE  = &lv_font_montserrat_22;
static const lv_font_t *const PRB_SET_FONT_LABEL  = &lv_font_montserrat_22;
static const lv_font_t *const PRB_SET_FONT_INPUT  = &lv_font_montserrat_20;
static const lv_font_t *const PRB_SET_FONT_BTN    = &lv_font_montserrat_20;
static const lv_font_t *const PRB_SET_FONT_STATUS = &lv_font_montserrat_18;
static const lv_font_t *const PRB_SET_FONT_KB     = &lv_font_montserrat_24;

static constexpr int PRB_SET_LABEL_X     = 24;
static constexpr int PRB_SET_FIELD_X     = 315;
static constexpr int PRB_SET_TITLE_Y     = 16;
static constexpr int PRB_SET_ROW_START_Y = 66;
static constexpr int PRB_SET_ROW_STEP_Y  = 64;
static constexpr int PRB_SET_LBL_Y_OFF   = 13;
static constexpr int PRB_SET_TA_W        = 150;
static constexpr int PRB_SET_TA_H        = 52;

static constexpr int PRB_SET_BTN_W       = 220;
static constexpr int PRB_SET_BTN_H       = 58;
static constexpr int PRB_SET_BTN_Y       = 355;
static constexpr int PRB_SET_BTN_RESET_X = 264;
static constexpr int PRB_SET_STATUS_Y    = 422;

static constexpr int PRB_SET_KB_H        = 260;
static constexpr int PRB_SET_KB_PAD_B    = 280;
#else
// Layout constants for 800x480 display
static const lv_font_t *const PRB_SET_FONT_TITLE  = &lv_font_montserrat_18;
static const lv_font_t *const PRB_SET_FONT_LABEL  = &lv_font_montserrat_18;
static const lv_font_t *const PRB_SET_FONT_INPUT  = &lv_font_montserrat_18;
static const lv_font_t *const PRB_SET_FONT_BTN    = &lv_font_montserrat_16;
static const lv_font_t *const PRB_SET_FONT_STATUS = &lv_font_montserrat_14;
static const lv_font_t *const PRB_SET_FONT_KB     = &lv_font_montserrat_20;

static constexpr int PRB_SET_LABEL_X     = 20;
static constexpr int PRB_SET_FIELD_X     = 250;
static constexpr int PRB_SET_TITLE_Y     = 20;
static constexpr int PRB_SET_ROW_START_Y = 60;
static constexpr int PRB_SET_ROW_STEP_Y  = 50;
static constexpr int PRB_SET_LBL_Y_OFF   = 12;
static constexpr int PRB_SET_TA_W        = 100;
static constexpr int PRB_SET_TA_H        = 40;

static constexpr int PRB_SET_BTN_W       = 180;
static constexpr int PRB_SET_BTN_H       = 50;
static constexpr int PRB_SET_BTN_Y       = 280;
static constexpr int PRB_SET_BTN_RESET_X = 220;
static constexpr int PRB_SET_STATUS_Y    = 335;

static constexpr int PRB_SET_KB_H        = 220;
static constexpr int PRB_SET_KB_PAD_B    = 240;
#endif

// Static member initialization - default values
int UITabSettingsProbe::default_feed_rate = 100;
int UITabSettingsProbe::default_max_distance = 10;
int UITabSettingsProbe::default_retract = 2;
float UITabSettingsProbe::default_thickness = 0.0f;

// Keyboard
lv_obj_t *UITabSettingsProbe::keyboard = nullptr;
lv_obj_t *UITabSettingsProbe::parent_tab = nullptr;

// UI element references
static lv_obj_t *ta_feed = nullptr;
static lv_obj_t *ta_dist = nullptr;
static lv_obj_t *ta_retract = nullptr;
static lv_obj_t *ta_thickness = nullptr;
static lv_obj_t *status_label = nullptr;

// Forward declarations for event handlers
static void btn_save_probe_event_handler(lv_event_t *e);
static void btn_reset_event_handler(lv_event_t *e);
static void textarea_focused_event_handler(lv_event_t *e);

static lv_obj_t *create_probe_row(lv_obj_t *tab, const char *label_text, int y_pos,
                                  int max_len, const char *accepted, const char *initial_text) {
    lv_obj_t *lbl = lv_label_create(tab);
    lv_label_set_text(lbl, label_text);
    lv_obj_set_style_text_font(lbl, PRB_SET_FONT_LABEL, 0);
    lv_obj_set_style_text_color(lbl, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(lbl, PRB_SET_LABEL_X, y_pos + PRB_SET_LBL_Y_OFF);

    lv_obj_t *ta = lv_textarea_create(tab);
    lv_obj_set_size(ta, PRB_SET_TA_W, PRB_SET_TA_H);
    lv_obj_set_pos(ta, PRB_SET_FIELD_X, y_pos);
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_max_length(ta, max_len);
    lv_textarea_set_accepted_chars(ta, accepted);
    lv_obj_set_style_text_font(ta, PRB_SET_FONT_INPUT, 0);
    lv_obj_add_event_cb(ta, textarea_focused_event_handler, LV_EVENT_FOCUSED, nullptr);
    lv_textarea_set_text(ta, initial_text);
    return ta;
}

void UITabSettingsProbe::create(lv_obj_t *tab) {
    parent_tab = tab;
    
    lv_obj_set_style_bg_color(tab, UITheme::BG_MEDIUM, LV_PART_MAIN);
    lv_obj_clear_flag(tab, LV_OBJ_FLAG_SCROLLABLE);
    
    loadPreferences();
    
    // Title
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "PROBE CONTROL DEFAULTS");
    lv_obj_set_style_text_font(title, PRB_SET_FONT_TITLE, 0);
    lv_obj_set_style_text_color(title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(title, PRB_SET_LABEL_X, PRB_SET_TITLE_Y);
    
    int y_pos = PRB_SET_ROW_START_Y;
    char buf[16];
    
    // === Feed Rate ===
    snprintf(buf, sizeof(buf), "%d", default_feed_rate);
    ta_feed = create_probe_row(tab, "Feed Rate (mm/min):", y_pos, 6, "0123456789", buf);
    y_pos += PRB_SET_ROW_STEP_Y;
    
    // === Max Distance ===
    snprintf(buf, sizeof(buf), "%d", default_max_distance);
    ta_dist = create_probe_row(tab, "Max Distance (mm):", y_pos, 6, "0123456789", buf);
    y_pos += PRB_SET_ROW_STEP_Y;
    
    // === Retract Distance ===
    snprintf(buf, sizeof(buf), "%d", default_retract);
    ta_retract = create_probe_row(tab, "Retract (mm):", y_pos, 6, "0123456789", buf);
    y_pos += PRB_SET_ROW_STEP_Y;
    
    // === Probe Thickness ===
    snprintf(buf, sizeof(buf), "%.1f", default_thickness);
    ta_thickness = create_probe_row(tab, "Probe Thickness (mm):", y_pos, 8, "0123456789.", buf);
    
    // === Action Buttons ===
    lv_obj_t *btn_save = lv_button_create(tab);
    lv_obj_set_size(btn_save, PRB_SET_BTN_W, PRB_SET_BTN_H);
    lv_obj_set_pos(btn_save, PRB_SET_LABEL_X, PRB_SET_BTN_Y);
    lv_obj_set_style_bg_color(btn_save, UITheme::BTN_PLAY, LV_PART_MAIN);
    lv_obj_t *lbl_save = lv_label_create(btn_save);
    lv_label_set_text(lbl_save, "Save Settings");
    lv_obj_set_style_text_font(lbl_save, PRB_SET_FONT_BTN, 0);
    lv_obj_center(lbl_save);
    lv_obj_add_event_cb(btn_save, btn_save_probe_event_handler, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *btn_reset = lv_button_create(tab);
    lv_obj_set_size(btn_reset, PRB_SET_BTN_W, PRB_SET_BTN_H);
    lv_obj_set_pos(btn_reset, PRB_SET_BTN_RESET_X, PRB_SET_BTN_Y);
    lv_obj_set_style_bg_color(btn_reset, UITheme::BG_BUTTON, LV_PART_MAIN);
    lv_obj_t *lbl_reset = lv_label_create(btn_reset);
    lv_label_set_text(lbl_reset, "Reset Defaults");
    lv_obj_set_style_text_font(lbl_reset, PRB_SET_FONT_BTN, 0);
    lv_obj_center(lbl_reset);
    lv_obj_add_event_cb(btn_reset, btn_reset_event_handler, LV_EVENT_CLICKED, NULL);
    
    // Status label
    status_label = lv_label_create(tab);
    lv_label_set_text(status_label, "");
    lv_obj_set_style_text_font(status_label, PRB_SET_FONT_STATUS, 0);
    lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
    lv_obj_set_pos(status_label, PRB_SET_LABEL_X, PRB_SET_STATUS_Y);
}

// Load preferences from current machine configuration
void UITabSettingsProbe::loadPreferences() {
    int machineIndex = MachineConfigManager::getSelectedMachineIndex();
    MachineConfig config;
    
    if (MachineConfigManager::getMachine(machineIndex, config)) {
        default_feed_rate = config.probe_feed_rate;
        default_max_distance = config.probe_max_distance;
        default_retract = config.probe_retract;
        default_thickness = config.probe_thickness;
        
        Serial.printf("Probe settings loaded for machine %d:\n", machineIndex);
        Serial.printf("  Feed Rate: %d mm/min\n", default_feed_rate);
        Serial.printf("  Max Distance: %d mm\n", default_max_distance);
        Serial.printf("  Retract: %d mm\n", default_retract);
        Serial.printf("  Thickness: %.1f mm\n", default_thickness);
    } else {
        Serial.println("Failed to load machine config, using defaults");
    }
}

// Save preferences to current machine configuration
void UITabSettingsProbe::savePreferences() {
    int machineIndex = MachineConfigManager::getSelectedMachineIndex();
    MachineConfig config;
    
    if (MachineConfigManager::getMachine(machineIndex, config)) {
        config.probe_feed_rate = default_feed_rate;
        config.probe_max_distance = default_max_distance;
        config.probe_retract = default_retract;
        config.probe_thickness = default_thickness;
        
        MachineConfigManager::saveMachine(machineIndex, config);
        Serial.printf("Probe settings saved for machine %d\n", machineIndex);
    } else {
        Serial.println("Failed to save machine config");
    }
}

// Getters
int UITabSettingsProbe::getDefaultFeedRate() { return default_feed_rate; }
int UITabSettingsProbe::getDefaultMaxDistance() { return default_max_distance; }
int UITabSettingsProbe::getDefaultRetract() { return default_retract; }
float UITabSettingsProbe::getDefaultThickness() { return default_thickness; }

// Setters
void UITabSettingsProbe::setDefaultFeedRate(int value) { default_feed_rate = value; }
void UITabSettingsProbe::setDefaultMaxDistance(int value) { default_max_distance = value; }
void UITabSettingsProbe::setDefaultRetract(int value) { default_retract = value; }
void UITabSettingsProbe::setDefaultThickness(float value) { default_thickness = value; }

// Textarea focused event handler - show keyboard
static void textarea_focused_event_handler(lv_event_t *e) {
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_target(e);
    UITabSettingsProbe::showKeyboard(ta);
}

// Show keyboard
void UITabSettingsProbe::showKeyboard(lv_obj_t *ta) {
    if (!keyboard) {
        keyboard = lv_keyboard_create(lv_scr_act());
        lv_obj_set_size(keyboard, SCREEN_WIDTH, PRB_SET_KB_H);
        lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_set_style_text_font(keyboard, PRB_SET_FONT_KB, 0);
        lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_NUMBER);
        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) { UITabSettingsProbe::hideKeyboard(); }, LV_EVENT_READY, nullptr);
        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) { UITabSettingsProbe::hideKeyboard(); }, LV_EVENT_CANCEL, nullptr);
        if (parent_tab) {
            lv_obj_add_event_cb(parent_tab, [](lv_event_t *e) { UITabSettingsProbe::hideKeyboard(); }, LV_EVENT_CLICKED, nullptr);
        }
    }
    
    if (parent_tab) {
        lv_obj_add_flag(parent_tab, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_pad_bottom(parent_tab, PRB_SET_KB_PAD_B, 0);
    }
    
    lv_keyboard_set_textarea(keyboard, ta);
    lv_obj_clear_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    
    if (parent_tab && ta) {
        lv_coord_t ta_y = lv_obj_get_y(ta);
        lv_obj_t *parent = lv_obj_get_parent(ta);
        
        while (parent && parent != parent_tab) {
            ta_y += lv_obj_get_y(parent);
            parent = lv_obj_get_parent(parent);
        }
        
        lv_coord_t visible_height = SCREEN_HEIGHT - STATUS_BAR_HEIGHT - PRB_SET_KB_H;
        lv_coord_t ta_height = lv_obj_get_height(ta);
        lv_coord_t target_position = visible_height - ta_height - 10;
        
        lv_coord_t scroll_y = ta_y - target_position;
        if (scroll_y < 0) scroll_y = 0;
        
        lv_obj_scroll_to_y(parent_tab, scroll_y, LV_ANIM_ON);
    }
}

// Hide keyboard
void UITabSettingsProbe::hideKeyboard() {
    if (keyboard) {
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
        
        if (parent_tab) {
            lv_obj_clear_flag(parent_tab, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_pad_bottom(parent_tab, 10, 0);
            lv_obj_scroll_to_y(parent_tab, 0, LV_ANIM_ON);
        }
    }
}

// Save button event handler
static void btn_save_probe_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        const char *feed_text = lv_textarea_get_text(ta_feed);
        const char *dist_text = lv_textarea_get_text(ta_dist);
        const char *retract_text = lv_textarea_get_text(ta_retract);
        const char *thickness_text = lv_textarea_get_text(ta_thickness);
        
        int feed_val = atoi(feed_text);
        int dist_val = atoi(dist_text);
        int retract_val = atoi(retract_text);
        float thickness_val = atof(thickness_text);
        
        if (feed_val < 10) feed_val = 10;
        if (feed_val > 5000) feed_val = 5000;
        if (dist_val < 1) dist_val = 1;
        if (dist_val > 500) dist_val = 500;
        if (retract_val < 0) retract_val = 0;
        if (retract_val > 100) retract_val = 100;
        if (thickness_val < 0.0f) thickness_val = 0.0f;
        if (thickness_val > 100.0f) thickness_val = 100.0f;
        
        UITabSettingsProbe::setDefaultFeedRate(feed_val);
        UITabSettingsProbe::setDefaultMaxDistance(dist_val);
        UITabSettingsProbe::setDefaultRetract(retract_val);
        UITabSettingsProbe::setDefaultThickness(thickness_val);
        
        UITabSettingsProbe::savePreferences();
        
        if (status_label != nullptr) {
            lv_label_set_text(status_label, "Settings saved!");
            lv_obj_set_style_text_color(status_label, UITheme::UI_SUCCESS, 0);
        }
        Serial.println("Probe settings saved");
    }
}

// Reset to defaults button event handler
static void btn_reset_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        lv_textarea_set_text(ta_feed, "100");
        lv_textarea_set_text(ta_dist, "10");
        lv_textarea_set_text(ta_retract, "2");
        lv_textarea_set_text(ta_thickness, "0.0");
        
        if (status_label != nullptr) {
            lv_label_set_text(status_label, "Reset to defaults (not saved)");
            lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
        }
        Serial.println("Probe settings reset to defaults");
    }
}