#include "ui/tabs/settings/ui_tab_settings_jog.h"
#include "ui/ui_theme.h"
#include "ui/ui_common.h"
#include "ui/machine_config.h"
#include "config.h"
#include <Preferences.h>

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const JOG_SET_FONT_TITLE  = &lv_font_montserrat_22;
static const lv_font_t *const JOG_SET_FONT_HDR    = &lv_font_montserrat_18;
static const lv_font_t *const JOG_SET_FONT_UNIT   = &lv_font_montserrat_16;
static const lv_font_t *const JOG_SET_FONT_AXIS   = &lv_font_montserrat_24;
static const lv_font_t *const JOG_SET_FONT_INPUT  = &lv_font_montserrat_20;
static const lv_font_t *const JOG_SET_FONT_BTN    = &lv_font_montserrat_20;
static const lv_font_t *const JOG_SET_FONT_STATUS = &lv_font_montserrat_18;
static const lv_font_t *const JOG_SET_FONT_KB     = &lv_font_montserrat_24;

static constexpr int JOG_SET_COL1_X      = 24;
static constexpr int JOG_SET_COL2_X      = 90;
static constexpr int JOG_SET_COL3_X      = 215;
static constexpr int JOG_SET_COL4_X      = 345;
static constexpr int JOG_SET_COL5_X      = 475;

static constexpr int JOG_SET_STEP_W      = 110;
static constexpr int JOG_SET_FEED_W      = 115;
static constexpr int JOG_SET_MAX_W       = 115;
static constexpr int JOG_SET_STEPS_W     = 315;
static constexpr int JOG_SET_TA_H        = 52;
static constexpr int JOG_SET_AXIS_Y_OFF  = 12;

static constexpr int JOG_SET_TITLE_Y     = 16;
static constexpr int JOG_SET_HDR_Y       = 58;
static constexpr int JOG_SET_UNIT_Y_OFF  = 22;
static constexpr int JOG_SET_ROW_START_Y = 108;
static constexpr int JOG_SET_ROW_STEP_Y  = 66;

static constexpr int JOG_SET_BTN_W       = 220;
static constexpr int JOG_SET_BTN_H       = 58;
static constexpr int JOG_SET_BTN_Y       = 355;
static constexpr int JOG_SET_BTN_RESET_X = 264;
static constexpr int JOG_SET_STATUS_Y    = 422;

static constexpr int JOG_SET_KB_H        = 260;
static constexpr int JOG_SET_KB_PAD_B    = 280;
#else
// Layout constants for 800x480 display
static const lv_font_t *const JOG_SET_FONT_TITLE  = &lv_font_montserrat_18;
static const lv_font_t *const JOG_SET_FONT_HDR    = &lv_font_montserrat_16;
static const lv_font_t *const JOG_SET_FONT_UNIT   = &lv_font_montserrat_14;
static const lv_font_t *const JOG_SET_FONT_AXIS   = &lv_font_montserrat_20;
static const lv_font_t *const JOG_SET_FONT_INPUT  = &lv_font_montserrat_18;
static const lv_font_t *const JOG_SET_FONT_BTN    = &lv_font_montserrat_16;
static const lv_font_t *const JOG_SET_FONT_STATUS = &lv_font_montserrat_14;
static const lv_font_t *const JOG_SET_FONT_KB     = &lv_font_montserrat_20;

static constexpr int JOG_SET_COL1_X      = 20;
static constexpr int JOG_SET_COL2_X      = 70;
static constexpr int JOG_SET_COL3_X      = 165;
static constexpr int JOG_SET_COL4_X      = 260;
static constexpr int JOG_SET_COL5_X      = 355;

static constexpr int JOG_SET_STEP_W      = 85;
static constexpr int JOG_SET_FEED_W      = 85;
static constexpr int JOG_SET_MAX_W       = 85;
static constexpr int JOG_SET_STEPS_W     = 220;
static constexpr int JOG_SET_TA_H        = 40;
static constexpr int JOG_SET_AXIS_Y_OFF  = 8;

static constexpr int JOG_SET_TITLE_Y     = 20;
static constexpr int JOG_SET_HDR_Y       = 50;
static constexpr int JOG_SET_UNIT_Y_OFF  = 18;
static constexpr int JOG_SET_ROW_START_Y = 90;
static constexpr int JOG_SET_ROW_STEP_Y  = 50;

static constexpr int JOG_SET_BTN_W       = 180;
static constexpr int JOG_SET_BTN_H       = 50;
static constexpr int JOG_SET_BTN_Y       = 280;
static constexpr int JOG_SET_BTN_RESET_X = 220;
static constexpr int JOG_SET_STATUS_Y    = 335;

static constexpr int JOG_SET_KB_H        = 220;
static constexpr int JOG_SET_KB_PAD_B    = 240;
#endif

// Static member initialization - default values
float UITabSettingsJog::default_xy_step = 10.0f;
float UITabSettingsJog::default_z_step = 1.0f;
float UITabSettingsJog::default_a_step = 1.0f;
int UITabSettingsJog::default_xy_feed = 3000;
int UITabSettingsJog::default_z_feed = 1000;
int UITabSettingsJog::default_a_feed = 1000;
int UITabSettingsJog::max_xy_feed = 3000;
int UITabSettingsJog::max_z_feed = 1000;
int UITabSettingsJog::max_a_feed = 1000;
char UITabSettingsJog::xy_steps[64] = "100,50,10,1,0.1";
char UITabSettingsJog::z_steps[64] = "50,25,10,1,0.1";
char UITabSettingsJog::a_steps[64] = "50,25,10,1,0.1";

// Keyboard
lv_obj_t *UITabSettingsJog::keyboard = nullptr;
lv_obj_t *UITabSettingsJog::parent_tab = nullptr;

// UI element references
static lv_obj_t *ta_xy_step = nullptr;
static lv_obj_t *ta_z_step = nullptr;
static lv_obj_t *ta_a_step = nullptr;
static lv_obj_t *ta_xy_feed = nullptr;
static lv_obj_t *ta_z_feed = nullptr;
static lv_obj_t *ta_a_feed = nullptr;
static lv_obj_t *ta_max_xy_feed = nullptr;
static lv_obj_t *ta_max_z_feed = nullptr;
static lv_obj_t *ta_max_a_feed = nullptr;
static lv_obj_t *ta_xy_steps = nullptr;
static lv_obj_t *ta_z_steps = nullptr;
static lv_obj_t *ta_a_steps = nullptr;
static lv_obj_t *status_label = nullptr;

// Forward declarations for event handlers
static void btn_save_jog_event_handler(lv_event_t *e);
static void btn_reset_event_handler(lv_event_t *e);
static void textarea_focused_event_handler(lv_event_t *e);

static lv_obj_t *create_jog_textarea(lv_obj_t *tab, int x, int y, int w, int max_len,
                                     const char *accepted, const char *text) {
    lv_obj_t *ta = lv_textarea_create(tab);
    lv_obj_set_size(ta, w, JOG_SET_TA_H);
    lv_obj_set_pos(ta, x, y);
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_max_length(ta, max_len);
    lv_textarea_set_accepted_chars(ta, accepted);
    lv_obj_set_style_text_font(ta, JOG_SET_FONT_INPUT, 0);
    lv_obj_add_event_cb(ta, textarea_focused_event_handler, LV_EVENT_FOCUSED, nullptr);
    lv_textarea_set_text(ta, text);
    return ta;
}

void UITabSettingsJog::create(lv_obj_t *tab) {
    parent_tab = tab;
    
    lv_obj_set_style_bg_color(tab, UITheme::BG_MEDIUM, LV_PART_MAIN);
    lv_obj_clear_flag(tab, LV_OBJ_FLAG_SCROLLABLE);
    
    loadPreferences();

    // Title
    lv_obj_t *title = lv_label_create(tab);
    lv_label_set_text(title, "JOG & JOYSTICK CONTROL DEFAULTS");
    lv_obj_set_style_text_font(title, JOG_SET_FONT_TITLE, 0);
    lv_obj_set_style_text_color(title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(title, JOG_SET_COL1_X, JOG_SET_TITLE_Y);

    // Column headers
    lv_obj_t *hdr_axis = lv_label_create(tab);
    lv_label_set_text(hdr_axis, "Axis");
    lv_obj_set_style_text_font(hdr_axis, JOG_SET_FONT_HDR, 0);
    lv_obj_set_style_text_color(hdr_axis, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(hdr_axis, JOG_SET_COL1_X, JOG_SET_HDR_Y + JOG_SET_UNIT_Y_OFF);

    lv_obj_t *hdr_step = lv_label_create(tab);
    lv_label_set_text(hdr_step, "Step");
    lv_obj_set_style_text_font(hdr_step, JOG_SET_FONT_HDR, 0);
    lv_obj_set_style_text_color(hdr_step, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(hdr_step, JOG_SET_COL2_X, JOG_SET_HDR_Y);

    lv_obj_t *hdr_step_unit = lv_label_create(tab);
    lv_label_set_text(hdr_step_unit, "(mm)");
    lv_obj_set_style_text_font(hdr_step_unit, JOG_SET_FONT_UNIT, 0);
    lv_obj_set_style_text_color(hdr_step_unit, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(hdr_step_unit, JOG_SET_COL2_X, JOG_SET_HDR_Y + JOG_SET_UNIT_Y_OFF);

    lv_obj_t *hdr_feed = lv_label_create(tab);
    lv_label_set_text(hdr_feed, "Feed");
    lv_obj_set_style_text_font(hdr_feed, JOG_SET_FONT_HDR, 0);
    lv_obj_set_style_text_color(hdr_feed, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(hdr_feed, JOG_SET_COL3_X, JOG_SET_HDR_Y);

    lv_obj_t *hdr_feed_unit = lv_label_create(tab);
    lv_label_set_text(hdr_feed_unit, "(mm/min)");
    lv_obj_set_style_text_font(hdr_feed_unit, JOG_SET_FONT_UNIT, 0);
    lv_obj_set_style_text_color(hdr_feed_unit, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(hdr_feed_unit, JOG_SET_COL3_X, JOG_SET_HDR_Y + JOG_SET_UNIT_Y_OFF);

    lv_obj_t *hdr_max = lv_label_create(tab);
    lv_label_set_text(hdr_max, "Max");
    lv_obj_set_style_text_font(hdr_max, JOG_SET_FONT_HDR, 0);
    lv_obj_set_style_text_color(hdr_max, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(hdr_max, JOG_SET_COL4_X, JOG_SET_HDR_Y);

    lv_obj_t *hdr_max_unit = lv_label_create(tab);
    lv_label_set_text(hdr_max_unit, "(mm/min)");
    lv_obj_set_style_text_font(hdr_max_unit, JOG_SET_FONT_UNIT, 0);
    lv_obj_set_style_text_color(hdr_max_unit, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(hdr_max_unit, JOG_SET_COL4_X, JOG_SET_HDR_Y + JOG_SET_UNIT_Y_OFF);

    lv_obj_t *hdr_steps = lv_label_create(tab);
    lv_label_set_text(hdr_steps, "Step List");
    lv_obj_set_style_text_font(hdr_steps, JOG_SET_FONT_HDR, 0);
    lv_obj_set_style_text_color(hdr_steps, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(hdr_steps, JOG_SET_COL5_X, JOG_SET_HDR_Y);

    lv_obj_t *hdr_steps_unit = lv_label_create(tab);
    lv_label_set_text(hdr_steps_unit, "(comma separated, max 5)");
    lv_obj_set_style_text_font(hdr_steps_unit, JOG_SET_FONT_UNIT, 0);
    lv_obj_set_style_text_color(hdr_steps_unit, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(hdr_steps_unit, JOG_SET_COL5_X, JOG_SET_HDR_Y + JOG_SET_UNIT_Y_OFF);

    int y_pos = JOG_SET_ROW_START_Y;
    char buf[64];

    // ========== XY ROW ==========
    lv_obj_t *lbl_xy = lv_label_create(tab);
    lv_label_set_text(lbl_xy, "XY");
    lv_obj_set_style_text_font(lbl_xy, JOG_SET_FONT_AXIS, 0);
    lv_obj_set_style_text_color(lbl_xy, UITheme::AXIS_XY, 0);
    lv_obj_set_pos(lbl_xy, JOG_SET_COL1_X, y_pos + JOG_SET_AXIS_Y_OFF);

    snprintf(buf, sizeof(buf), "%.0f", default_xy_step);
    ta_xy_step = create_jog_textarea(tab, JOG_SET_COL2_X, y_pos, JOG_SET_STEP_W, 6, "0123456789", buf);

    snprintf(buf, sizeof(buf), "%d", default_xy_feed);
    ta_xy_feed = create_jog_textarea(tab, JOG_SET_COL3_X, y_pos, JOG_SET_FEED_W, 6, "0123456789", buf);

    snprintf(buf, sizeof(buf), "%d", max_xy_feed);
    ta_max_xy_feed = create_jog_textarea(tab, JOG_SET_COL4_X, y_pos, JOG_SET_MAX_W, 6, "0123456789", buf);

    ta_xy_steps = create_jog_textarea(tab, JOG_SET_COL5_X, y_pos, JOG_SET_STEPS_W, 60, "0123456789,.", xy_steps);

    y_pos += JOG_SET_ROW_STEP_Y;

    // ========== Z ROW ==========
    lv_obj_t *lbl_z = lv_label_create(tab);
    lv_label_set_text(lbl_z, "Z");
    lv_obj_set_style_text_font(lbl_z, JOG_SET_FONT_AXIS, 0);
    lv_obj_set_style_text_color(lbl_z, UITheme::AXIS_Z, 0);
    lv_obj_set_pos(lbl_z, JOG_SET_COL1_X, y_pos + JOG_SET_AXIS_Y_OFF);

    snprintf(buf, sizeof(buf), "%.0f", default_z_step);
    ta_z_step = create_jog_textarea(tab, JOG_SET_COL2_X, y_pos, JOG_SET_STEP_W, 6, "0123456789", buf);

    snprintf(buf, sizeof(buf), "%d", default_z_feed);
    ta_z_feed = create_jog_textarea(tab, JOG_SET_COL3_X, y_pos, JOG_SET_FEED_W, 6, "0123456789", buf);

    snprintf(buf, sizeof(buf), "%d", max_z_feed);
    ta_max_z_feed = create_jog_textarea(tab, JOG_SET_COL4_X, y_pos, JOG_SET_MAX_W, 6, "0123456789", buf);

    ta_z_steps = create_jog_textarea(tab, JOG_SET_COL5_X, y_pos, JOG_SET_STEPS_W, 60, "0123456789,.", z_steps);

    y_pos += JOG_SET_ROW_STEP_Y;

    // ========== A ROW (conditional) ==========
    if (UICommon::isAAxisEnabled()) {
        lv_obj_t *lbl_a = lv_label_create(tab);
        lv_label_set_text(lbl_a, "A");
        lv_obj_set_style_text_font(lbl_a, JOG_SET_FONT_AXIS, 0);
        lv_obj_set_style_text_color(lbl_a, UITheme::AXIS_A, 0);
        lv_obj_set_pos(lbl_a, JOG_SET_COL1_X, y_pos + JOG_SET_AXIS_Y_OFF);

        snprintf(buf, sizeof(buf), "%.0f", default_a_step);
        ta_a_step = create_jog_textarea(tab, JOG_SET_COL2_X, y_pos, JOG_SET_STEP_W, 6, "0123456789", buf);

        snprintf(buf, sizeof(buf), "%d", default_a_feed);
        ta_a_feed = create_jog_textarea(tab, JOG_SET_COL3_X, y_pos, JOG_SET_FEED_W, 6, "0123456789", buf);

        snprintf(buf, sizeof(buf), "%d", max_a_feed);
        ta_max_a_feed = create_jog_textarea(tab, JOG_SET_COL4_X, y_pos, JOG_SET_MAX_W, 6, "0123456789", buf);

        ta_a_steps = create_jog_textarea(tab, JOG_SET_COL5_X, y_pos, JOG_SET_STEPS_W, 60, "0123456789,.", a_steps);
    }

    // === Action Buttons ===
    lv_obj_t *btn_save = lv_button_create(tab);
    lv_obj_set_size(btn_save, JOG_SET_BTN_W, JOG_SET_BTN_H);
    lv_obj_set_pos(btn_save, JOG_SET_COL1_X, JOG_SET_BTN_Y);
    lv_obj_set_style_bg_color(btn_save, UITheme::BTN_PLAY, LV_PART_MAIN);
    lv_obj_t *lbl_save = lv_label_create(btn_save);
    lv_label_set_text(lbl_save, "Save Settings");
    lv_obj_set_style_text_font(lbl_save, JOG_SET_FONT_BTN, 0);
    lv_obj_center(lbl_save);
    lv_obj_add_event_cb(btn_save, btn_save_jog_event_handler, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *btn_reset = lv_button_create(tab);
    lv_obj_set_size(btn_reset, JOG_SET_BTN_W, JOG_SET_BTN_H);
    lv_obj_set_pos(btn_reset, JOG_SET_BTN_RESET_X, JOG_SET_BTN_Y);
    lv_obj_set_style_bg_color(btn_reset, UITheme::BG_BUTTON, LV_PART_MAIN);
    lv_obj_t *lbl_reset = lv_label_create(btn_reset);
    lv_label_set_text(lbl_reset, "Reset Defaults");
    lv_obj_set_style_text_font(lbl_reset, JOG_SET_FONT_BTN, 0);
    lv_obj_center(lbl_reset);
    lv_obj_add_event_cb(btn_reset, btn_reset_event_handler, LV_EVENT_CLICKED, NULL);
    
    // Status label
    status_label = lv_label_create(tab);
    lv_label_set_text(status_label, "");
    lv_obj_set_style_text_font(status_label, JOG_SET_FONT_STATUS, 0);
    lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
    lv_obj_set_pos(status_label, JOG_SET_COL1_X, JOG_SET_STATUS_Y);
}

// Load preferences from current machine configuration
void UITabSettingsJog::loadPreferences() {
    int machineIndex = MachineConfigManager::getSelectedMachineIndex();
    MachineConfig config;
    
    if (MachineConfigManager::getMachine(machineIndex, config)) {
        default_xy_step = config.jog_xy_step;
        default_z_step = config.jog_z_step;
        default_a_step = config.jog_a_step;
        default_xy_feed = config.jog_xy_feed;
        default_z_feed = config.jog_z_feed;
        default_a_feed = config.jog_a_feed;
        max_xy_feed = config.jog_max_xy_feed;
        max_z_feed = config.jog_max_z_feed;
        max_a_feed = config.jog_max_a_feed;
        strncpy(xy_steps, config.jog_xy_steps, sizeof(xy_steps) - 1);
        strncpy(z_steps, config.jog_z_steps, sizeof(z_steps) - 1);
        strncpy(a_steps, config.jog_a_steps, sizeof(a_steps) - 1);

        Serial.printf("Jog settings loaded for machine %d:\n", machineIndex);
        Serial.printf("  XY Step: %.0f mm\n", default_xy_step);
        Serial.printf("  Z Step: %.0f mm\n", default_z_step);
        Serial.printf("  A Step: %.0f mm\n", default_a_step);
        Serial.printf("  XY Feed: %d mm/min\n", default_xy_feed);
        Serial.printf("  Z Feed: %d mm/min\n", default_z_feed);
        Serial.printf("  A Feed: %d mm/min\n", default_a_feed);
        Serial.printf("  Max XY Feed: %d mm/min\n", max_xy_feed);
        Serial.printf("  Max Z Feed: %d mm/min\n", max_z_feed);
        Serial.printf("  Max A Feed: %d mm/min\n", max_a_feed);
        Serial.printf("  XY Steps: %s\n", xy_steps);
        Serial.printf("  Z Steps: %s\n", z_steps);
        Serial.printf("  A Steps: %s\n", a_steps);
    } else {
        Serial.println("Failed to load machine config, using defaults");
    }
}

// Save preferences to current machine configuration
void UITabSettingsJog::savePreferences() {
    int machineIndex = MachineConfigManager::getSelectedMachineIndex();
    MachineConfig config;
    
    if (MachineConfigManager::getMachine(machineIndex, config)) {
        config.jog_xy_step = default_xy_step;
        config.jog_z_step = default_z_step;
        config.jog_a_step = default_a_step;
        config.jog_xy_feed = default_xy_feed;
        config.jog_z_feed = default_z_feed;
        config.jog_a_feed = default_a_feed;
        config.jog_max_xy_feed = max_xy_feed;
        config.jog_max_z_feed = max_z_feed;
        config.jog_max_a_feed = max_a_feed;
        strncpy(config.jog_xy_steps, xy_steps, sizeof(config.jog_xy_steps) - 1);
        strncpy(config.jog_z_steps, z_steps, sizeof(config.jog_z_steps) - 1);
        strncpy(config.jog_a_steps, a_steps, sizeof(config.jog_a_steps) - 1);
        
        if (MachineConfigManager::saveMachine(machineIndex, config)) {
            Serial.println("Jog settings saved successfully");
        } else {
            Serial.println("Failed to save jog settings");
        }
    } else {
        Serial.println("Failed to get machine config for saving");
    }
}

// Getters
float UITabSettingsJog::getDefaultXYStep() { return default_xy_step; }
float UITabSettingsJog::getDefaultZStep() { return default_z_step; }
float UITabSettingsJog::getDefaultAStep() { return default_a_step; }
int UITabSettingsJog::getDefaultXYFeed() { return default_xy_feed; }
int UITabSettingsJog::getDefaultZFeed() { return default_z_feed; }
int UITabSettingsJog::getDefaultAFeed() { return default_a_feed; }
int UITabSettingsJog::getMaxXYFeed() { return max_xy_feed; }
int UITabSettingsJog::getMaxZFeed() { return max_z_feed; }
int UITabSettingsJog::getMaxAFeed() { return max_a_feed; }
const char* UITabSettingsJog::getXYSteps() { return xy_steps; }
const char* UITabSettingsJog::getZSteps() { return z_steps; }
const char* UITabSettingsJog::getASteps() { return a_steps; }

// Setters
void UITabSettingsJog::setDefaultXYStep(float value) { default_xy_step = value; }
void UITabSettingsJog::setDefaultZStep(float value) { default_z_step = value; }
void UITabSettingsJog::setDefaultAStep(float value) { default_a_step = value; }
void UITabSettingsJog::setDefaultXYFeed(int value) { default_xy_feed = value; }
void UITabSettingsJog::setDefaultZFeed(int value) { default_z_feed = value; }
void UITabSettingsJog::setDefaultAFeed(int value) { default_a_feed = value; }
void UITabSettingsJog::setMaxXYFeed(int value) { max_xy_feed = value; }
void UITabSettingsJog::setMaxZFeed(int value) { max_z_feed = value; }
void UITabSettingsJog::setMaxAFeed(int value) { max_a_feed = value; }
void UITabSettingsJog::setXYSteps(const char* value) { strncpy(xy_steps, value, sizeof(xy_steps) - 1); xy_steps[sizeof(xy_steps) - 1] = '\0'; }
void UITabSettingsJog::setZSteps(const char* value) { strncpy(z_steps, value, sizeof(z_steps) - 1); z_steps[sizeof(z_steps) - 1] = '\0'; }
void UITabSettingsJog::setASteps(const char* value) { strncpy(a_steps, value, sizeof(a_steps) - 1); a_steps[sizeof(a_steps) - 1] = '\0'; }

// Validate step list string - returns true if valid, false otherwise
static bool validateStepList(const char* step_list, char* error_msg, size_t error_msg_size) {
    if (!step_list || strlen(step_list) == 0) {
        snprintf(error_msg, error_msg_size, "Step list cannot be empty");
        return false;
    }
    
    char buffer[64];
    strncpy(buffer, step_list, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    
    int count = 0;
    bool valid_number_found = false;
    char* token = strtok(buffer, ",");
    
    while (token != nullptr) {
        count++;
        
        if (count > 5) {
            snprintf(error_msg, error_msg_size, "Maximum 5 values allowed");
            return false;
        }
        
        while (*token == ' ') token++;
        char* end = token + strlen(token) - 1;
        while (end > token && *end == ' ') *end-- = '\0';
        
        if (strlen(token) == 0) {
            snprintf(error_msg, error_msg_size, "Empty value in list");
            return false;
        }
        
        bool has_decimal = false;
        for (size_t i = 0; i < strlen(token); i++) {
            char c = token[i];
            if (c == '.') {
                if (has_decimal) {
                    snprintf(error_msg, error_msg_size, "Invalid number format");
                    return false;
                }
                has_decimal = true;
            } else if (c < '0' || c > '9') {
                snprintf(error_msg, error_msg_size, "Invalid character in number");
                return false;
            }
        }
        
        float value = atof(token);
        if (value <= 0.0f || value > 10000.0f) {
            snprintf(error_msg, error_msg_size, "Values must be 0.01-10000");
            return false;
        }
        
        valid_number_found = true;
        token = strtok(nullptr, ",");
    }
    
    if (!valid_number_found) {
        snprintf(error_msg, error_msg_size, "No valid values found");
        return false;
    }
    
    return true;
}

// Textarea focused event handler - show keyboard
static void textarea_focused_event_handler(lv_event_t *e) {
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_target(e);
    UITabSettingsJog::showKeyboard(ta);
}

// Show keyboard
void UITabSettingsJog::showKeyboard(lv_obj_t *ta) {
    if (!keyboard) {
        keyboard = lv_keyboard_create(lv_scr_act());
        lv_obj_set_size(keyboard, SCREEN_WIDTH, JOG_SET_KB_H);
        lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_set_style_text_font(keyboard, JOG_SET_FONT_KB, 0);
        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) { UITabSettingsJog::hideKeyboard(); }, LV_EVENT_READY, nullptr);
        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) { UITabSettingsJog::hideKeyboard(); }, LV_EVENT_CANCEL, nullptr);
        if (parent_tab) {
            lv_obj_add_event_cb(parent_tab, [](lv_event_t *e) { UITabSettingsJog::hideKeyboard(); }, LV_EVENT_CLICKED, nullptr);
        }
    }
    
    bool is_step_list = (ta == ta_xy_steps || ta == ta_z_steps || ta == ta_a_steps);
    if (is_step_list) {
        lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_SPECIAL);
    } else {
        lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_NUMBER);
    }
    
    if (parent_tab) {
        lv_obj_add_flag(parent_tab, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_pad_bottom(parent_tab, JOG_SET_KB_PAD_B, 0);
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
        
        lv_coord_t visible_height = SCREEN_HEIGHT - STATUS_BAR_HEIGHT - JOG_SET_KB_H;
        lv_coord_t ta_height = lv_obj_get_height(ta);
        lv_coord_t target_position = visible_height - ta_height - 10;
        
        lv_coord_t scroll_y = ta_y - target_position;
        if (scroll_y < 0) scroll_y = 0;
        
        lv_obj_scroll_to_y(parent_tab, scroll_y, LV_ANIM_ON);
    }
}

// Hide keyboard
void UITabSettingsJog::hideKeyboard() {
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
static void btn_save_jog_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        const char *xy_step_text = lv_textarea_get_text(ta_xy_step);
        const char *z_step_text = lv_textarea_get_text(ta_z_step);
        const char *a_step_text = ta_a_step ? lv_textarea_get_text(ta_a_step) : "1";
        const char *xy_feed_text = lv_textarea_get_text(ta_xy_feed);
        const char *z_feed_text = lv_textarea_get_text(ta_z_feed);
        const char *a_feed_text = ta_a_feed ? lv_textarea_get_text(ta_a_feed) : "1000";
        const char *max_xy_feed_text = lv_textarea_get_text(ta_max_xy_feed);
        const char *max_z_feed_text = lv_textarea_get_text(ta_max_z_feed);
        const char *max_a_feed_text = ta_max_a_feed ? lv_textarea_get_text(ta_max_a_feed) : "3000";
        const char *xy_steps_text = lv_textarea_get_text(ta_xy_steps);
        const char *z_steps_text = lv_textarea_get_text(ta_z_steps);
        const char *a_steps_text = ta_a_steps ? lv_textarea_get_text(ta_a_steps) : "1,10,50";

        float xy_step_val = atof(xy_step_text);
        float z_step_val = atof(z_step_text);
        float a_step_val = atof(a_step_text);
        int xy_feed_val = atoi(xy_feed_text);
        int z_feed_val = atoi(z_feed_text);
        int a_feed_val = atoi(a_feed_text);
        int max_xy_feed_val = atoi(max_xy_feed_text);
        int max_z_feed_val = atoi(max_z_feed_text);
        int max_a_feed_val = atoi(max_a_feed_text);

        if (xy_step_val < 0.1f) xy_step_val = 0.1f;
        if (xy_step_val > 500.0f) xy_step_val = 500.0f;
        if (z_step_val < 0.1f) z_step_val = 0.1f;
        if (z_step_val > 100.0f) z_step_val = 100.0f;
        if (a_step_val < 0.1f) a_step_val = 0.1f;
        if (a_step_val > 100.0f) a_step_val = 100.0f;
        if (xy_feed_val < 100) xy_feed_val = 100;
        if (xy_feed_val > 10000) xy_feed_val = 10000;
        if (z_feed_val < 50) z_feed_val = 50;
        if (z_feed_val > 5000) z_feed_val = 5000;
        if (a_feed_val < 50) a_feed_val = 50;
        if (a_feed_val > 5000) a_feed_val = 5000;
        if (max_xy_feed_val < 100) max_xy_feed_val = 100;
        if (max_xy_feed_val > 15000) max_xy_feed_val = 15000;
        if (max_z_feed_val < 50) max_z_feed_val = 50;
        if (max_z_feed_val > 10000) max_z_feed_val = 10000;
        if (max_a_feed_val < 50) max_a_feed_val = 50;
        if (max_a_feed_val > 10000) max_a_feed_val = 10000;

        char error_msg[64];
        if (!validateStepList(xy_steps_text, error_msg, sizeof(error_msg))) {
            if (status_label != nullptr) {
                char full_msg[80];
                snprintf(full_msg, sizeof(full_msg), "XY Steps: %s", error_msg);
                lv_label_set_text(status_label, full_msg);
                lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
            }
            Serial.printf("XY step list validation failed: %s\n", error_msg);
            return;
        }
        
        if (!validateStepList(z_steps_text, error_msg, sizeof(error_msg))) {
            if (status_label != nullptr) {
                char full_msg[80];
                snprintf(full_msg, sizeof(full_msg), "Z Steps: %s", error_msg);
                lv_label_set_text(status_label, full_msg);
                lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
            }
            Serial.printf("Z step list validation failed: %s\n", error_msg);
            return;
        }
        
        if (UICommon::isAAxisEnabled() && !validateStepList(a_steps_text, error_msg, sizeof(error_msg))) {
            if (status_label != nullptr) {
                char full_msg[80];
                snprintf(full_msg, sizeof(full_msg), "A Steps: %s", error_msg);
                lv_label_set_text(status_label, full_msg);
                lv_obj_set_style_text_color(status_label, UITheme::UI_WARNING, 0);
            }
            Serial.printf("A step list validation failed: %s\n", error_msg);
            return;
        }

        UITabSettingsJog::setDefaultXYStep(xy_step_val);
        UITabSettingsJog::setDefaultZStep(z_step_val);
        UITabSettingsJog::setDefaultAStep(a_step_val);
        UITabSettingsJog::setDefaultXYFeed(xy_feed_val);
        UITabSettingsJog::setDefaultZFeed(z_feed_val);
        UITabSettingsJog::setDefaultAFeed(a_feed_val);
        UITabSettingsJog::setMaxXYFeed(max_xy_feed_val);
        UITabSettingsJog::setMaxZFeed(max_z_feed_val);
        UITabSettingsJog::setMaxAFeed(max_a_feed_val);
        UITabSettingsJog::setXYSteps(xy_steps_text);
        UITabSettingsJog::setZSteps(z_steps_text);
        UITabSettingsJog::setASteps(a_steps_text);
        
        UITabSettingsJog::savePreferences();
        
        if (status_label != nullptr) {
            lv_label_set_text(status_label, "Settings saved! Restart to apply.");
            lv_obj_set_style_text_color(status_label, UITheme::UI_SUCCESS, 0);
        }
        Serial.println("Jog settings saved");
    }
}

// Reset to defaults button event handler
static void btn_reset_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        lv_textarea_set_text(ta_xy_step, "10.0");
        lv_textarea_set_text(ta_z_step, "1.0");
        if (ta_a_step) lv_textarea_set_text(ta_a_step, "1.0");
        lv_textarea_set_text(ta_xy_feed, "3000");
        lv_textarea_set_text(ta_z_feed, "1000");
        if (ta_a_feed) lv_textarea_set_text(ta_a_feed, "1000");
        lv_textarea_set_text(ta_max_xy_feed, "8000");
        lv_textarea_set_text(ta_max_z_feed, "3000");
        if (ta_max_a_feed) lv_textarea_set_text(ta_max_a_feed, "3000");
        
        if (status_label != nullptr) {
            lv_label_set_text(status_label, "Reset to defaults (not saved)");
            lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
        }
        Serial.println("Jog settings reset to defaults");
    }
}