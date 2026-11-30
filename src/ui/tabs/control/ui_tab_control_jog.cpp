#include "ui/tabs/control/ui_tab_control_jog.h"
#include "ui/tabs/settings/ui_tab_settings_jog.h"
#include "ui/ui_theme.h"
#include "ui/ui_common.h"
#include "network/fluidnc_client.h"
#include "config.h"
#include <Arduino.h>

// Static member initialization
lv_obj_t *UITabControlJog::xy_step_display_label = nullptr;
lv_obj_t *UITabControlJog::z_step_display_label = nullptr;
lv_obj_t *UITabControlJog::xy_step_buttons[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
lv_obj_t *UITabControlJog::z_step_buttons[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
lv_obj_t *UITabControlJog::xy_feedrate_label = nullptr;
lv_obj_t *UITabControlJog::z_feedrate_label = nullptr;
float UITabControlJog::xy_current_step = 10.0f;     // Will be loaded from settings
float UITabControlJog::z_current_step = 1.0f;       // Will be loaded from settings
int UITabControlJog::xy_current_step_index = 2;     // Will be recalculated
int UITabControlJog::z_current_step_index = 1;      // Will be recalculated
int UITabControlJog::xy_current_feed = 3000;        // Will be loaded from settings
int UITabControlJog::z_current_feed = 1000;         // Will be loaded from settings

// Z/A Toggle members
lv_obj_t *UITabControlJog::btn_z_mode = nullptr;
lv_obj_t *UITabControlJog::btn_a_mode = nullptr;
lv_obj_t *UITabControlJog::za_header = nullptr;
bool UITabControlJog::is_z_mode = true;  // Default to Z mode

// A-axis UI references
lv_obj_t *UITabControlJog::a_step_label = nullptr;
lv_obj_t *UITabControlJog::a_step_display_label = nullptr;
lv_obj_t *UITabControlJog::a_step_buttons[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
lv_obj_t *UITabControlJog::a_feedrate_label = nullptr;
lv_obj_t *UITabControlJog::btn_a_up = nullptr;
lv_obj_t *UITabControlJog::btn_a_down = nullptr;
lv_obj_t *UITabControlJog::a_step_display_bg = nullptr;
lv_obj_t *UITabControlJog::a_feed_label = nullptr;
lv_obj_t *UITabControlJog::a_feed_unit = nullptr;
lv_obj_t *UITabControlJog::a_feed_minus1000_btn = nullptr;
lv_obj_t *UITabControlJog::a_feed_minus100_btn = nullptr;
lv_obj_t *UITabControlJog::a_feed_plus100_btn = nullptr;
lv_obj_t *UITabControlJog::a_feed_plus1000_btn = nullptr;

// A-axis state
float UITabControlJog::a_current_step = 1.0f;
int UITabControlJog::a_current_step_index = 1;
int UITabControlJog::a_current_feed = 1000;

// Step value arrays (parsed from settings) - max 5 values per axis
float UITabControlJog::xy_step_values[5] = {};
float UITabControlJog::z_step_values[5] = {};
float UITabControlJog::a_step_values[5] = {};
int UITabControlJog::xy_step_count = 0;
int UITabControlJog::z_step_count = 0;
int UITabControlJog::a_step_count = 0;

// Z control references (for visibility toggle)
lv_obj_t *UITabControlJog::z_step_label = nullptr;
lv_obj_t *UITabControlJog::z_feed_label = nullptr;
lv_obj_t *UITabControlJog::z_feed_unit = nullptr;
lv_obj_t *UITabControlJog::btn_z_up = nullptr;
lv_obj_t *UITabControlJog::btn_z_down = nullptr;
lv_obj_t *UITabControlJog::z_step_display_bg = nullptr;
lv_obj_t *UITabControlJog::btn_z_minus1000 = nullptr;
lv_obj_t *UITabControlJog::btn_z_minus100 = nullptr;
lv_obj_t *UITabControlJog::btn_z_plus100 = nullptr;
lv_obj_t *UITabControlJog::btn_z_plus1000 = nullptr;

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const JOG_FONT_HEADER = &lv_font_montserrat_22;
static const lv_font_t *const JOG_FONT_LABEL  = &lv_font_montserrat_18;
static const lv_font_t *const JOG_FONT_BTN    = &lv_font_montserrat_18;
static const lv_font_t *const JOG_FONT_ARROW  = &lv_font_montserrat_40;
static const lv_font_t *const JOG_FONT_STOP   = &lv_font_montserrat_24;
static const lv_font_t *const JOG_FONT_MODE   = &lv_font_montserrat_20;

static constexpr int XY_HDR_X        = 210;
static constexpr int HDR_Y           = 6;
static constexpr int XY_STEP_LBL_X   = 10;
static constexpr int STEP_LBL_Y      = 10;
static constexpr int XY_STEP_X       = 10;
static constexpr int STEP_START_Y    = 42;
static constexpr int STEP_BTN_W      = 64;
static constexpr int STEP_BTN_H      = 58;
static constexpr int STEP_PITCH_Y    = 66;

static constexpr int XY_PAD_X        = 96;
static constexpr int PAD_START_Y     = 42;
static constexpr int PAD_BTN_SIZE    = 92;
static constexpr int PAD_PITCH       = 104;

static constexpr int FEED_LBL_Y      = 362;
static constexpr int XY_FEED_VAL_X   = 186;
static constexpr int XY_FEED_UNIT_X  = 250;
static constexpr int FEED_BTN_Y      = 390;
static constexpr int FEED_BTN_W      = 72;
static constexpr int FEED_BTN_H      = 52;
static constexpr int FEED_BTN_PITCH  = 80;

static constexpr int Z_STEP_X        = 448;
static constexpr int Z_PAD_X         = 534;
static constexpr int Z_HDR_X         = 546;
static constexpr int Z_MODE_X        = 646;
static constexpr int A_MODE_X        = 708;
static constexpr int MODE_BTN_W      = 54;
static constexpr int MODE_BTN_H      = 42;
static constexpr int MODE_BTN_Y      = 2;
static constexpr int Z_FEED_VAL_X    = 530;
static constexpr int Z_FEED_UNIT_X   = 594;

static constexpr int STOP_X          = 664;
static constexpr int STOP_Y          = 144;
static constexpr int STOP_SIZE       = 96;
#else
// Layout constants for 800x480 display
static const lv_font_t *const JOG_FONT_HEADER = &lv_font_montserrat_18;
static const lv_font_t *const JOG_FONT_LABEL  = &lv_font_montserrat_14;
static const lv_font_t *const JOG_FONT_BTN    = &lv_font_montserrat_14;
static const lv_font_t *const JOG_FONT_ARROW  = &lv_font_montserrat_32;
static const lv_font_t *const JOG_FONT_STOP   = &lv_font_montserrat_18;
static const lv_font_t *const JOG_FONT_MODE   = &lv_font_montserrat_18;

static constexpr int XY_HDR_X        = 167;
static constexpr int HDR_Y           = 5;
static constexpr int XY_STEP_LBL_X   = 5;
static constexpr int STEP_LBL_Y      = 9;
static constexpr int XY_STEP_X       = 10;
static constexpr int STEP_START_Y    = 30;
static constexpr int STEP_BTN_W      = 45;
static constexpr int STEP_BTN_H      = 45;
static constexpr int STEP_PITCH_Y    = 50;

static constexpr int XY_PAD_X        = 85;
static constexpr int PAD_START_Y     = 30;
static constexpr int PAD_BTN_SIZE    = 70;
static constexpr int PAD_PITCH       = 80;

static constexpr int FEED_LBL_Y      = 280;
static constexpr int XY_FEED_VAL_X   = 155;
static constexpr int XY_FEED_UNIT_X  = 205;
static constexpr int FEED_BTN_Y      = 300;
static constexpr int FEED_BTN_W      = 55;
static constexpr int FEED_BTN_H      = 45;
static constexpr int FEED_BTN_PITCH  = 60;

static constexpr int Z_STEP_X        = 395;
static constexpr int Z_PAD_X         = 460;
static constexpr int Z_HDR_X         = 467;
static constexpr int Z_MODE_X        = 540;
static constexpr int A_MODE_X        = 590;
static constexpr int MODE_BTN_W      = 45;
static constexpr int MODE_BTN_H      = 45;
static constexpr int MODE_BTN_Y      = 5;
static constexpr int Z_FEED_VAL_X    = 460;
static constexpr int Z_FEED_UNIT_X   = 505;

static constexpr int STOP_X          = 560;
static constexpr int STOP_Y          = 110;
static constexpr int STOP_SIZE       = 70;
#endif

void UITabControlJog::create(lv_obj_t *tab) {
    // Load default values from settings
    UITabSettingsJog::loadPreferences();
    
    // Parse step values from comma-separated strings
    parseStepValues();
    
    xy_current_step = UITabSettingsJog::getDefaultXYStep();
    z_current_step = UITabSettingsJog::getDefaultZStep();
    xy_current_feed = UITabSettingsJog::getDefaultXYFeed();
    z_current_feed = UITabSettingsJog::getDefaultZFeed();
    
    // Find closest step indices
    xy_current_step_index = findClosestStepIndex(xy_step_values, xy_step_count, xy_current_step);
    z_current_step_index = findClosestStepIndex(z_step_values, z_step_count, z_current_step);

    // Load A-axis defaults if enabled
    if (UICommon::isAAxisEnabled()) {
        a_current_step = UITabSettingsJog::getDefaultAStep();
        a_current_feed = UITabSettingsJog::getDefaultAFeed();
        a_current_step_index = findClosestStepIndex(a_step_values, a_step_count, a_current_step);
    }

    // ========== XY Section (Left side) ==========
    bool xy_x_enabled = UICommon::isXAxisEnabled();
    bool xy_y_enabled = UICommon::isYAxisEnabled();
    const char *xy_header_text = (xy_x_enabled && xy_y_enabled) ? "XY JOG" :
                                 xy_x_enabled ? "X JOG" :
                                 xy_y_enabled ? "Y JOG" : "";
    lv_color_t xy_header_color = (xy_x_enabled && xy_y_enabled) ? UITheme::AXIS_XY :
                                 xy_x_enabled ? UITheme::AXIS_X :
                                 xy_y_enabled ? UITheme::AXIS_Y : UITheme::TEXT_DISABLED;
    const char *xy_step_text = (xy_x_enabled && !xy_y_enabled) ? "X Step" :
                               (!xy_x_enabled && xy_y_enabled) ? "Y Step" : "XY Step";
    const char *xy_feed_text = (xy_x_enabled && !xy_y_enabled) ? "X Feed:" :
                               (!xy_x_enabled && xy_y_enabled) ? "Y Feed:" : "XY Feed:";

    lv_obj_t *xy_jog_header = lv_label_create(tab);
    lv_label_set_text(xy_jog_header, xy_header_text);
    lv_obj_set_style_text_font(xy_jog_header, JOG_FONT_HEADER, 0);
    lv_obj_set_style_text_color(xy_jog_header, xy_header_color, 0);
    lv_obj_set_pos(xy_jog_header, XY_HDR_X, HDR_Y);
    
    // XY Step size selection - VERTICAL buttons on left
    lv_obj_t *xy_step_label = lv_label_create(tab);
    lv_label_set_text(xy_step_label, xy_step_text);
    lv_obj_set_style_text_font(xy_step_label, JOG_FONT_LABEL, 0);
    lv_obj_set_pos(xy_step_label, XY_STEP_LBL_X, STEP_LBL_Y);
    
    for (int i = 0; i < xy_step_count; i++) {
        lv_obj_t *btn_step = lv_button_create(tab);
        lv_obj_set_size(btn_step, STEP_BTN_W, STEP_BTN_H);
        lv_obj_set_pos(btn_step, XY_STEP_X, STEP_START_Y + i * STEP_PITCH_Y);
        lv_obj_add_event_cb(btn_step, xy_step_button_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        
        xy_step_buttons[i] = btn_step;
        
        lv_obj_t *lbl = lv_label_create(btn_step);
        char label_buf[12];
        formatStepValue(xy_step_values[i], label_buf, sizeof(label_buf));
        lv_label_set_text(lbl, label_buf);
        lv_obj_set_style_text_font(lbl, JOG_FONT_BTN, 0);
        lv_obj_center(lbl);
    }
    update_xy_step_button_styles();
    
    // XY Jog pad (3x3 button grid)
    static const char *xy_labels[] = {
        LV_SYMBOL_UP,       // NW
        LV_SYMBOL_UP,       // N
        LV_SYMBOL_UP,       // NE
        LV_SYMBOL_LEFT,     // W
        "",                 // Center
        LV_SYMBOL_RIGHT,    // E
        LV_SYMBOL_DOWN,     // SW
        LV_SYMBOL_DOWN,     // S
        LV_SYMBOL_DOWN      // SE
    };
    
    static const int16_t xy_rotations[] = {
        -450, 0, 450,
        0, 0, 0,
        450, 0, -450
    };
    
    static const lv_color_t xy_axis_colors[] = {
        UITheme::AXIS_XY,
        UITheme::AXIS_Y,
        UITheme::AXIS_XY,
        UITheme::AXIS_X,
        UITheme::BG_DARKER,
        UITheme::AXIS_X,
        UITheme::AXIS_XY,
        UITheme::AXIS_Y,
        UITheme::AXIS_XY
    };
    
    for (int i = 0; i < 9; i++) {
        bool keep_cell;
        if (xy_x_enabled && xy_y_enabled) {
            keep_cell = true;
        } else if (xy_x_enabled) {
            keep_cell = (i == 3 || i == 4 || i == 5);
        } else if (xy_y_enabled) {
            keep_cell = (i == 1 || i == 4 || i == 7);
        } else {
            keep_cell = false;
        }
        if (!keep_cell) {
            continue;
        }
        
        lv_obj_t *btn_xy = lv_button_create(tab);
        lv_obj_set_size(btn_xy, PAD_BTN_SIZE, PAD_BTN_SIZE);
        if (xy_x_enabled && !xy_y_enabled) {
            lv_obj_set_pos(btn_xy, XY_PAD_X + (i % 3) * PAD_PITCH, PAD_START_Y + PAD_PITCH);
        } else {
            lv_obj_set_pos(btn_xy, XY_PAD_X + (i % 3) * PAD_PITCH, PAD_START_Y + (i / 3) * PAD_PITCH);
        }
        
        lv_obj_set_style_bg_color(btn_xy, xy_axis_colors[i], 0);
        
        if (i == 4) {
            lv_obj_clear_flag(btn_xy, LV_OBJ_FLAG_CLICKABLE);
        } else {
            lv_obj_add_event_cb(btn_xy, xy_jog_button_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        }
        
        lv_obj_t *lbl = lv_label_create(btn_xy);
        lv_label_set_text(lbl, xy_labels[i]);
        
        if (i == 4) {
            xy_step_display_label = lbl;
            lv_obj_set_style_text_font(lbl, JOG_FONT_LABEL, 0);
            lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
        } else {
            lv_obj_set_style_text_font(lbl, JOG_FONT_ARROW, 0);
        }
        
        if (xy_rotations[i] != 0) {
            lv_obj_set_style_transform_angle(lbl, xy_rotations[i], 0);
            lv_obj_set_style_transform_pivot_x(lbl, lv_pct(50), 0);
            lv_obj_set_style_transform_pivot_y(lbl, lv_pct(50), 0);
        }
        
        lv_obj_center(lbl);
    }
    
    // XY Feed rate control
    lv_obj_t *xy_feed_label = lv_label_create(tab);
    lv_label_set_text(xy_feed_label, xy_feed_text);
    lv_obj_set_style_text_font(xy_feed_label, JOG_FONT_LABEL, 0);
    lv_obj_set_pos(xy_feed_label, XY_PAD_X, FEED_LBL_Y);
    
    xy_feedrate_label = lv_label_create(tab);
    char xy_feed_buf[16];
    snprintf(xy_feed_buf, sizeof(xy_feed_buf), "%d", xy_current_feed);
    lv_label_set_text(xy_feedrate_label, xy_feed_buf);
    lv_obj_set_style_text_font(xy_feedrate_label, JOG_FONT_LABEL, 0);
    lv_obj_set_pos(xy_feedrate_label, XY_FEED_VAL_X, FEED_LBL_Y);
    
    update_xy_step_display();
    
    lv_obj_t *xy_feed_unit = lv_label_create(tab);
    lv_label_set_text(xy_feed_unit, "mm/min");
    lv_obj_set_style_text_font(xy_feed_unit, JOG_FONT_LABEL, 0);
    lv_obj_set_pos(xy_feed_unit, XY_FEED_UNIT_X, FEED_LBL_Y);
    
    // XY Feedrate adjustment buttons: -1000, -100, +100, +1000
    const char *feed_labels[] = {"-1000", "-100", "+100", "+1000"};
    const int feed_deltas[] = {-1000, -100, 100, 1000};
    for (int i = 0; i < 4; i++) {
        lv_obj_t *btn = lv_button_create(tab);
        lv_obj_set_size(btn, FEED_BTN_W, FEED_BTN_H);
        lv_obj_set_pos(btn, XY_PAD_X + i * FEED_BTN_PITCH, FEED_BTN_Y);
        lv_obj_add_event_cb(btn, xy_feedrate_adj_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)feed_deltas[i]);
        lv_obj_t *lbl = lv_label_create(btn);
        lv_label_set_text(lbl, feed_labels[i]);
        lv_obj_set_style_text_font(lbl, JOG_FONT_BTN, 0);
        lv_obj_center(lbl);
    }
    
    // ========== Z Section (Right side) ==========
    if (UICommon::isZAxisEnabled()) {
        za_header = lv_label_create(tab);
        lv_label_set_text(za_header, "Z JOG");
        lv_obj_set_style_text_font(za_header, JOG_FONT_HEADER, 0);
        lv_obj_set_style_text_color(za_header, UITheme::AXIS_Z, 0);
        lv_obj_set_pos(za_header, Z_HDR_X, HDR_Y);

        if (UICommon::isAAxisEnabled()) {
            btn_z_mode = lv_button_create(tab);
            lv_obj_set_size(btn_z_mode, MODE_BTN_W, MODE_BTN_H);
            lv_obj_set_pos(btn_z_mode, Z_MODE_X, MODE_BTN_Y);
            lv_obj_add_event_cb(btn_z_mode, za_toggle_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)1);
            lv_obj_set_style_bg_color(btn_z_mode, UITheme::ACCENT_PRIMARY, 0);
            lv_obj_t *lbl_z = lv_label_create(btn_z_mode);
            lv_label_set_text(lbl_z, "Z");
            lv_obj_set_style_text_font(lbl_z, JOG_FONT_MODE, 0);
            lv_obj_center(lbl_z);

            btn_a_mode = lv_button_create(tab);
            lv_obj_set_size(btn_a_mode, MODE_BTN_W, MODE_BTN_H);
            lv_obj_set_pos(btn_a_mode, A_MODE_X, MODE_BTN_Y);
            lv_obj_add_event_cb(btn_a_mode, za_toggle_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)0);
            lv_obj_set_style_bg_color(btn_a_mode, UITheme::BG_BUTTON, 0);
            lv_obj_t *lbl_a = lv_label_create(btn_a_mode);
            lv_label_set_text(lbl_a, "A");
            lv_obj_set_style_text_font(lbl_a, JOG_FONT_MODE, 0);
            lv_obj_center(lbl_a);
        }

        z_step_label = lv_label_create(tab);
        lv_label_set_text(z_step_label, "Z Step");
        lv_obj_set_style_text_font(z_step_label, JOG_FONT_LABEL, 0);
        lv_obj_set_pos(z_step_label, Z_STEP_X, STEP_LBL_Y);
        
        for (int i = 0; i < z_step_count; i++) {
            lv_obj_t *btn_step = lv_button_create(tab);
            lv_obj_set_size(btn_step, STEP_BTN_W, STEP_BTN_H);
            lv_obj_set_pos(btn_step, Z_STEP_X, STEP_START_Y + i * STEP_PITCH_Y);
            lv_obj_add_event_cb(btn_step, z_step_button_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
            
            z_step_buttons[i] = btn_step;
            
            lv_obj_t *lbl = lv_label_create(btn_step);
            char label_buf[12];
            formatStepValue(z_step_values[i], label_buf, sizeof(label_buf));
            lv_label_set_text(lbl, label_buf);
            lv_obj_set_style_text_font(lbl, JOG_FONT_BTN, 0);
            lv_obj_center(lbl);
        }
        update_z_step_button_styles();

        btn_z_up = lv_button_create(tab);
        lv_obj_set_size(btn_z_up, PAD_BTN_SIZE, PAD_BTN_SIZE);
        lv_obj_set_pos(btn_z_up, Z_PAD_X, PAD_START_Y);
        lv_obj_set_style_bg_color(btn_z_up, UITheme::AXIS_Z, 0);
        lv_obj_add_event_cb(btn_z_up, z_jog_button_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)1);
        lv_obj_t *lbl_z_up = lv_label_create(btn_z_up);
        lv_label_set_text(lbl_z_up, LV_SYMBOL_UP);
        lv_obj_set_style_text_font(lbl_z_up, JOG_FONT_ARROW, 0);
        lv_obj_center(lbl_z_up);

        z_step_display_bg = lv_obj_create(tab);
        lv_obj_set_size(z_step_display_bg, PAD_BTN_SIZE, PAD_BTN_SIZE);
        lv_obj_set_pos(z_step_display_bg, Z_PAD_X, PAD_START_Y + PAD_PITCH);
        lv_obj_set_style_bg_color(z_step_display_bg, UITheme::BG_DARKER, 0);
        lv_obj_set_style_border_width(z_step_display_bg, 0, 0);
        lv_obj_clear_flag(z_step_display_bg, LV_OBJ_FLAG_SCROLLABLE);

        z_step_display_label = lv_label_create(z_step_display_bg);
        lv_obj_set_style_text_font(z_step_display_label, JOG_FONT_LABEL, 0);
        lv_obj_set_style_text_align(z_step_display_label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(z_step_display_label);

        btn_z_down = lv_button_create(tab);
        lv_obj_set_size(btn_z_down, PAD_BTN_SIZE, PAD_BTN_SIZE);
        lv_obj_set_pos(btn_z_down, Z_PAD_X, PAD_START_Y + (PAD_PITCH * 2));
        lv_obj_set_style_bg_color(btn_z_down, UITheme::AXIS_Z, 0);
        lv_obj_add_event_cb(btn_z_down, z_jog_button_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)-1);
        lv_obj_t *lbl_z_down = lv_label_create(btn_z_down);
        lv_label_set_text(lbl_z_down, LV_SYMBOL_DOWN);
        lv_obj_set_style_text_font(lbl_z_down, JOG_FONT_ARROW, 0);
        lv_obj_center(lbl_z_down);

        z_feed_label = lv_label_create(tab);
        lv_label_set_text(z_feed_label, "Z Feed:");
        lv_obj_set_style_text_font(z_feed_label, JOG_FONT_LABEL, 0);
        lv_obj_set_pos(z_feed_label, Z_STEP_X, FEED_LBL_Y);
        
        z_feedrate_label = lv_label_create(tab);
        char z_feed_buf[16];
        snprintf(z_feed_buf, sizeof(z_feed_buf), "%d", z_current_feed);
        lv_label_set_text(z_feedrate_label, z_feed_buf);
        lv_obj_set_style_text_font(z_feedrate_label, JOG_FONT_LABEL, 0);
        lv_obj_set_pos(z_feedrate_label, Z_FEED_VAL_X, FEED_LBL_Y);
        
        update_z_step_display();

        z_feed_unit = lv_label_create(tab);
        lv_label_set_text(z_feed_unit, "mm/min");
        lv_obj_set_style_text_font(z_feed_unit, JOG_FONT_LABEL, 0);
        lv_obj_set_pos(z_feed_unit, Z_FEED_UNIT_X, FEED_LBL_Y);

        btn_z_minus1000 = lv_button_create(tab);
        lv_obj_set_size(btn_z_minus1000, FEED_BTN_W, FEED_BTN_H);
        lv_obj_set_pos(btn_z_minus1000, Z_STEP_X, FEED_BTN_Y);
        lv_obj_add_event_cb(btn_z_minus1000, z_feedrate_adj_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)-1000);
        lv_obj_t *lbl_z_minus1000 = lv_label_create(btn_z_minus1000);
        lv_label_set_text(lbl_z_minus1000, "-1000");
        lv_obj_set_style_text_font(lbl_z_minus1000, JOG_FONT_BTN, 0);
        lv_obj_center(lbl_z_minus1000);

        btn_z_minus100 = lv_button_create(tab);
        lv_obj_set_size(btn_z_minus100, FEED_BTN_W, FEED_BTN_H);
        lv_obj_set_pos(btn_z_minus100, Z_STEP_X + FEED_BTN_PITCH, FEED_BTN_Y);
        lv_obj_add_event_cb(btn_z_minus100, z_feedrate_adj_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)-100);
        lv_obj_t *lbl_z_minus100 = lv_label_create(btn_z_minus100);
        lv_label_set_text(lbl_z_minus100, "-100");
        lv_obj_set_style_text_font(lbl_z_minus100, JOG_FONT_BTN, 0);
        lv_obj_center(lbl_z_minus100);

        btn_z_plus100 = lv_button_create(tab);
        lv_obj_set_size(btn_z_plus100, FEED_BTN_W, FEED_BTN_H);
        lv_obj_set_pos(btn_z_plus100, Z_STEP_X + (FEED_BTN_PITCH * 2), FEED_BTN_Y);
        lv_obj_add_event_cb(btn_z_plus100, z_feedrate_adj_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)100);
        lv_obj_t *lbl_z_plus100 = lv_label_create(btn_z_plus100);
        lv_label_set_text(lbl_z_plus100, "+100");
        lv_obj_set_style_text_font(lbl_z_plus100, JOG_FONT_BTN, 0);
        lv_obj_center(lbl_z_plus100);

        btn_z_plus1000 = lv_button_create(tab);
        lv_obj_set_size(btn_z_plus1000, FEED_BTN_W, FEED_BTN_H);
        lv_obj_set_pos(btn_z_plus1000, Z_STEP_X + (FEED_BTN_PITCH * 3), FEED_BTN_Y);
        lv_obj_add_event_cb(btn_z_plus1000, z_feedrate_adj_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)1000);
        lv_obj_t *lbl_z_plus1000 = lv_label_create(btn_z_plus1000);
        lv_label_set_text(lbl_z_plus1000, "+1000");
        lv_obj_set_style_text_font(lbl_z_plus1000, JOG_FONT_BTN, 0);
        lv_obj_center(lbl_z_plus1000);
    }
    
    // ========== Cancel Jog Button (Octagon STOP) ==========
    lv_obj_t *btn_cancel = lv_obj_create(tab);
    lv_obj_set_size(btn_cancel, STOP_SIZE, STOP_SIZE);
    lv_obj_set_pos(btn_cancel, STOP_X, STOP_Y);
    lv_obj_clear_flag(btn_cancel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(btn_cancel, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_cancel, 0, 0);
    lv_obj_set_style_pad_all(btn_cancel, 0, 0);
    
    lv_obj_add_event_cb(btn_cancel, draw_octagon_event_cb, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(btn_cancel, cancel_jog_event_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_flag(btn_cancel, LV_OBJ_FLAG_CLICKABLE);
    
    lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
    lv_label_set_text(lbl_cancel, "STOP");
    lv_obj_set_style_text_font(lbl_cancel, JOG_FONT_STOP, 0);
    lv_obj_set_style_text_color(lbl_cancel, lv_color_white(), 0);
    lv_obj_center(lbl_cancel);

    // ========== A-Axis Section (Conditional, same positions as Z) ==========
    if (UICommon::isAAxisEnabled()) {
        a_step_label = lv_label_create(tab);
        lv_label_set_text(a_step_label, "A Step");
        lv_obj_set_style_text_font(a_step_label, JOG_FONT_LABEL, 0);
        lv_obj_set_pos(a_step_label, Z_STEP_X, STEP_LBL_Y);
        lv_obj_add_flag(a_step_label, LV_OBJ_FLAG_HIDDEN);

        for (int i = 0; i < a_step_count; i++) {
            lv_obj_t *btn_step = lv_button_create(tab);
            lv_obj_set_size(btn_step, STEP_BTN_W, STEP_BTN_H);
            lv_obj_set_pos(btn_step, Z_STEP_X, STEP_START_Y + i * STEP_PITCH_Y);
            lv_obj_add_event_cb(btn_step, a_step_button_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
            lv_obj_add_flag(btn_step, LV_OBJ_FLAG_HIDDEN);

            a_step_buttons[i] = btn_step;

            lv_obj_t *lbl = lv_label_create(btn_step);
            char label_buf[12];
            formatStepValue(a_step_values[i], label_buf, sizeof(label_buf));
            lv_label_set_text(lbl, label_buf);
            lv_obj_set_style_text_font(lbl, JOG_FONT_BTN, 0);
            lv_obj_center(lbl);
        }

        btn_a_up = lv_button_create(tab);
        lv_obj_set_size(btn_a_up, PAD_BTN_SIZE, PAD_BTN_SIZE);
        lv_obj_set_pos(btn_a_up, Z_PAD_X, PAD_START_Y);
        lv_obj_set_style_bg_color(btn_a_up, UITheme::AXIS_A, 0);
        lv_obj_add_event_cb(btn_a_up, a_jog_button_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)1);
        lv_obj_add_flag(btn_a_up, LV_OBJ_FLAG_HIDDEN);
        lv_obj_t *lbl_a_up = lv_label_create(btn_a_up);
        lv_label_set_text(lbl_a_up, LV_SYMBOL_UP);
        lv_obj_set_style_text_font(lbl_a_up, JOG_FONT_ARROW, 0);
        lv_obj_center(lbl_a_up);

        a_step_display_bg = lv_obj_create(tab);
        lv_obj_set_size(a_step_display_bg, PAD_BTN_SIZE, PAD_BTN_SIZE);
        lv_obj_set_pos(a_step_display_bg, Z_PAD_X, PAD_START_Y + PAD_PITCH);
        lv_obj_set_style_bg_color(a_step_display_bg, UITheme::BG_DARKER, 0);
        lv_obj_set_style_border_width(a_step_display_bg, 0, 0);
        lv_obj_clear_flag(a_step_display_bg, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(a_step_display_bg, LV_OBJ_FLAG_HIDDEN);

        a_step_display_label = lv_label_create(a_step_display_bg);
        lv_obj_set_style_text_font(a_step_display_label, JOG_FONT_LABEL, 0);
        lv_obj_set_style_text_align(a_step_display_label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(a_step_display_label);

        btn_a_down = lv_button_create(tab);
        lv_obj_set_size(btn_a_down, PAD_BTN_SIZE, PAD_BTN_SIZE);
        lv_obj_set_pos(btn_a_down, Z_PAD_X, PAD_START_Y + (PAD_PITCH * 2));
        lv_obj_set_style_bg_color(btn_a_down, UITheme::AXIS_A, 0);
        lv_obj_add_event_cb(btn_a_down, a_jog_button_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)-1);
        lv_obj_add_flag(btn_a_down, LV_OBJ_FLAG_HIDDEN);
        lv_obj_t *lbl_a_down = lv_label_create(btn_a_down);
        lv_label_set_text(lbl_a_down, LV_SYMBOL_DOWN);
        lv_obj_set_style_text_font(lbl_a_down, JOG_FONT_ARROW, 0);
        lv_obj_center(lbl_a_down);

        a_feed_label = lv_label_create(tab);
        lv_label_set_text(a_feed_label, "A Feed:");
        lv_obj_set_style_text_font(a_feed_label, JOG_FONT_LABEL, 0);
        lv_obj_set_pos(a_feed_label, Z_STEP_X, FEED_LBL_Y);
        lv_obj_add_flag(a_feed_label, LV_OBJ_FLAG_HIDDEN);

        a_feedrate_label = lv_label_create(tab);
        char a_feed_buf[16];
        snprintf(a_feed_buf, sizeof(a_feed_buf), "%d", a_current_feed);
        lv_label_set_text(a_feedrate_label, a_feed_buf);
        lv_obj_set_style_text_font(a_feedrate_label, JOG_FONT_LABEL, 0);
        lv_obj_set_pos(a_feedrate_label, Z_FEED_VAL_X, FEED_LBL_Y);
        lv_obj_add_flag(a_feedrate_label, LV_OBJ_FLAG_HIDDEN);

        update_a_step_display();

        a_feed_unit = lv_label_create(tab);
        lv_label_set_text(a_feed_unit, "mm/min");
        lv_obj_set_style_text_font(a_feed_unit, JOG_FONT_LABEL, 0);
        lv_obj_set_pos(a_feed_unit, Z_FEED_UNIT_X, FEED_LBL_Y);
        lv_obj_add_flag(a_feed_unit, LV_OBJ_FLAG_HIDDEN);

        a_feed_minus1000_btn = lv_button_create(tab);
        lv_obj_set_size(a_feed_minus1000_btn, FEED_BTN_W, FEED_BTN_H);
        lv_obj_set_pos(a_feed_minus1000_btn, Z_STEP_X, FEED_BTN_Y);
        lv_obj_add_event_cb(a_feed_minus1000_btn, a_feedrate_adj_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)-1000);
        lv_obj_add_flag(a_feed_minus1000_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_t *lbl_a_minus1000 = lv_label_create(a_feed_minus1000_btn);
        lv_label_set_text(lbl_a_minus1000, "-1000");
        lv_obj_set_style_text_font(lbl_a_minus1000, JOG_FONT_BTN, 0);
        lv_obj_center(lbl_a_minus1000);

        a_feed_minus100_btn = lv_button_create(tab);
        lv_obj_set_size(a_feed_minus100_btn, FEED_BTN_W, FEED_BTN_H);
        lv_obj_set_pos(a_feed_minus100_btn, Z_STEP_X + FEED_BTN_PITCH, FEED_BTN_Y);
        lv_obj_add_event_cb(a_feed_minus100_btn, a_feedrate_adj_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)-100);
        lv_obj_add_flag(a_feed_minus100_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_t *lbl_a_minus100 = lv_label_create(a_feed_minus100_btn);
        lv_label_set_text(lbl_a_minus100, "-100");
        lv_obj_set_style_text_font(lbl_a_minus100, JOG_FONT_BTN, 0);
        lv_obj_center(lbl_a_minus100);

        a_feed_plus100_btn = lv_button_create(tab);
        lv_obj_set_size(a_feed_plus100_btn, FEED_BTN_W, FEED_BTN_H);
        lv_obj_set_pos(a_feed_plus100_btn, Z_STEP_X + (FEED_BTN_PITCH * 2), FEED_BTN_Y);
        lv_obj_add_event_cb(a_feed_plus100_btn, a_feedrate_adj_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)100);
        lv_obj_add_flag(a_feed_plus100_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_t *lbl_a_plus100 = lv_label_create(a_feed_plus100_btn);
        lv_label_set_text(lbl_a_plus100, "+100");
        lv_obj_set_style_text_font(lbl_a_plus100, JOG_FONT_BTN, 0);
        lv_obj_center(lbl_a_plus100);

        a_feed_plus1000_btn = lv_button_create(tab);
        lv_obj_set_size(a_feed_plus1000_btn, FEED_BTN_W, FEED_BTN_H);
        lv_obj_set_pos(a_feed_plus1000_btn, Z_STEP_X + (FEED_BTN_PITCH * 3), FEED_BTN_Y);
        lv_obj_add_event_cb(a_feed_plus1000_btn, a_feedrate_adj_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)1000);
        lv_obj_add_flag(a_feed_plus1000_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_t *lbl_a_plus1000 = lv_label_create(a_feed_plus1000_btn);
        lv_label_set_text(lbl_a_plus1000, "+1000");
        lv_obj_set_style_text_font(lbl_a_plus1000, JOG_FONT_BTN, 0);
        lv_obj_center(lbl_a_plus1000);

        update_a_step_button_styles();
    }
}

// XY Step button event handler
void UITabControlJog::xy_step_button_event_cb(lv_event_t *e) {
    int index = (int)(intptr_t)lv_event_get_user_data(e);
    
    xy_current_step_index = index;
    xy_current_step = xy_step_values[index];
    update_xy_step_display();
    update_xy_step_button_styles();
    
    Serial.printf("XY Step size changed to: %.1f\n", xy_current_step);
}

// Z Step button event handler
void UITabControlJog::z_step_button_event_cb(lv_event_t *e) {
    int index = (int)(intptr_t)lv_event_get_user_data(e);
    
    z_current_step_index = index;
    z_current_step = z_step_values[index];
    update_z_step_display();
    update_z_step_button_styles();
    
    Serial.printf("Z Step size changed to: %.1f\n", z_current_step);
}

// Update the XY step display in the center button
void UITabControlJog::update_xy_step_display() {
    if (xy_step_display_label != nullptr && xy_feedrate_label != nullptr) {
        const char *feedrate_text = lv_label_get_text(xy_feedrate_label);
        char buf[32];
        if (xy_current_step < 1.0f) {
            snprintf(buf, sizeof(buf), "S:%.1f\nF:%s", xy_current_step, feedrate_text);
        } else {
            snprintf(buf, sizeof(buf), "S:%.0f\nF:%s", xy_current_step, feedrate_text);
        }
        lv_label_set_text(xy_step_display_label, buf);
    }
}

// Update the Z step display between up/down buttons
void UITabControlJog::update_z_step_display() {
    if (z_step_display_label != nullptr && z_feedrate_label != nullptr) {
        const char *feedrate_text = lv_label_get_text(z_feedrate_label);
        char buf[32];
        if (z_current_step < 1.0f) {
            snprintf(buf, sizeof(buf), "S:%.1f\nF:%s", z_current_step, feedrate_text);
        } else {
            snprintf(buf, sizeof(buf), "S:%.0f\nF:%s", z_current_step, feedrate_text);
        }
        lv_label_set_text(z_step_display_label, buf);
    }
}

// Update XY button styles to highlight the selected step
void UITabControlJog::update_xy_step_button_styles() {
    const lv_style_selector_t sel_default =
        static_cast<lv_style_selector_t>(LV_PART_MAIN) |
        static_cast<lv_style_selector_t>(LV_STATE_DEFAULT);
    const lv_style_selector_t sel_pressed =
        static_cast<lv_style_selector_t>(LV_PART_MAIN) |
        static_cast<lv_style_selector_t>(LV_STATE_PRESSED);

    for (int i = 0; i < xy_step_count; i++) {
        if (xy_step_buttons[i] != nullptr) {
            if (i == xy_current_step_index) {
                lv_obj_set_style_bg_color(xy_step_buttons[i], UITheme::ACCENT_PRIMARY, sel_default);
                lv_obj_set_style_bg_color(xy_step_buttons[i], UITheme::ACCENT_PRIMARY_PRESSED, sel_pressed);
            } else {
                lv_obj_set_style_bg_color(xy_step_buttons[i], UITheme::BG_BUTTON, sel_default);
                lv_obj_set_style_bg_color(xy_step_buttons[i], UITheme::BORDER_LIGHT, sel_pressed);
            }
        }
    }
}

// Update Z button styles to highlight the selected step
void UITabControlJog::update_z_step_button_styles() {
    const lv_style_selector_t sel_default =
        static_cast<lv_style_selector_t>(LV_PART_MAIN) |
        static_cast<lv_style_selector_t>(LV_STATE_DEFAULT);
    const lv_style_selector_t sel_pressed =
        static_cast<lv_style_selector_t>(LV_PART_MAIN) |
        static_cast<lv_style_selector_t>(LV_STATE_PRESSED);

    for (int i = 0; i < z_step_count; i++) {
        if (z_step_buttons[i] != nullptr) {
            if (i == z_current_step_index) {
                lv_obj_set_style_bg_color(z_step_buttons[i], UITheme::ACCENT_PRIMARY, sel_default);
                lv_obj_set_style_bg_color(z_step_buttons[i], UITheme::ACCENT_PRIMARY_PRESSED, sel_pressed);
            } else {
                lv_obj_set_style_bg_color(z_step_buttons[i], UITheme::BG_BUTTON, sel_default);
                lv_obj_set_style_bg_color(z_step_buttons[i], UITheme::BORDER_LIGHT, sel_pressed);
            }
        }
    }
}

// XY Feedrate adjustment button event handler
void UITabControlJog::xy_feedrate_adj_event_cb(lv_event_t *e) {
    int adjustment = (int)(intptr_t)lv_event_get_user_data(e);
    
    if (xy_feedrate_label != nullptr) {
        const char *current_text = lv_label_get_text(xy_feedrate_label);
        int current_value = atoi(current_text);
        int new_value = current_value + adjustment;
        
        if (new_value < 100) new_value = 100;
        if (new_value > 10000) new_value = 10000;
        
        char buf[16];
        snprintf(buf, sizeof(buf), "%d", new_value);
        lv_label_set_text(xy_feedrate_label, buf);
        
        update_xy_step_display();
        
        Serial.printf("XY Feedrate adjusted by %d to: %d mm/min\n", adjustment, new_value);
    }
}

// Z Feedrate adjustment button event handler
void UITabControlJog::z_feedrate_adj_event_cb(lv_event_t *e) {
    int adjustment = (int)(intptr_t)lv_event_get_user_data(e);
    
    if (z_feedrate_label != nullptr) {
        const char *current_text = lv_label_get_text(z_feedrate_label);
        int current_value = atoi(current_text);
        int new_value = current_value + adjustment;
        
        if (new_value < 50) new_value = 50;
        if (new_value > 5000) new_value = 5000;
        
        char buf[16];
        snprintf(buf, sizeof(buf), "%d", new_value);
        lv_label_set_text(z_feedrate_label, buf);
        
        update_z_step_display();
        
        Serial.printf("Z Feedrate adjusted by %d to: %d mm/min\n", adjustment, new_value);
    }
}

// XY Jog button event handler
void UITabControlJog::xy_jog_button_event_cb(lv_event_t *e) {
    if (!FluidNCClient::isConnected()) {
        Serial.println("[Jog] Not connected to FluidNC");
        return;
    }
    
    int button_index = (int)(intptr_t)lv_event_get_user_data(e);
    
    const char *feedrate_text = lv_label_get_text(xy_feedrate_label);
    int feedrate = atoi(feedrate_text);
    
    float x_move = 0, y_move = 0;
    
    switch (button_index) {
        case 0:  // NW (-X, +Y)
            x_move = -xy_current_step;
            y_move = xy_current_step;
            break;
        case 1:  // N (+Y)
            y_move = xy_current_step;
            break;
        case 2:  // NE (+X, +Y)
            x_move = xy_current_step;
            y_move = xy_current_step;
            break;
        case 3:  // W (-X)
            x_move = -xy_current_step;
            break;
        case 5:  // E (+X)
            x_move = xy_current_step;
            break;
        case 6:  // SW (-X, -Y)
            x_move = -xy_current_step;
            y_move = -xy_current_step;
            break;
        case 7:  // S (-Y)
            y_move = -xy_current_step;
            break;
        case 8:  // SE (+X, -Y)
            x_move = xy_current_step;
            y_move = -xy_current_step;
            break;
    }
    
    char jog_cmd[64];
    if (x_move != 0 && y_move != 0) {
        snprintf(jog_cmd, sizeof(jog_cmd), "$J=G91 X%.3f Y%.3f F%d\n", x_move, y_move, feedrate);
    } else if (x_move != 0) {
        snprintf(jog_cmd, sizeof(jog_cmd), "$J=G91 X%.3f F%d\n", x_move, feedrate);
    } else if (y_move != 0) {
        snprintf(jog_cmd, sizeof(jog_cmd), "$J=G91 Y%.3f F%d\n", y_move, feedrate);
    }
    
    Serial.printf("[Jog] XY Jog: %s", jog_cmd);
    FluidNCClient::sendCommand(jog_cmd);
}

// Z Jog button event handler
void UITabControlJog::z_jog_button_event_cb(lv_event_t *e) {
    if (!FluidNCClient::isConnected()) {
        Serial.println("[Jog] Not connected to FluidNC");
        return;
    }
    
    int direction = (int)(intptr_t)lv_event_get_user_data(e);
    
    const char *feedrate_text = lv_label_get_text(z_feedrate_label);
    int feedrate = atoi(feedrate_text);
    
    float z_move = z_current_step * direction;
    
    char jog_cmd[64];
    snprintf(jog_cmd, sizeof(jog_cmd), "$J=G91 Z%.3f F%d\n", z_move, feedrate);
    
    Serial.printf("[Jog] Z Jog: %s", jog_cmd);
    FluidNCClient::sendCommand(jog_cmd);
}

// Draw octagon shape for stop button (scales automatically to STOP_SIZE)
void UITabControlJog::draw_octagon_event_cb(lv_event_t *e) {
    lv_obj_t *obj = (lv_obj_t*)lv_event_get_target(e);
    lv_layer_t *layer = lv_event_get_layer(e);
    
    lv_area_t coords;
    lv_obj_get_coords(obj, &coords);
    
    int size = STOP_SIZE;
    int border_width = 3;
    int cut_outer = (size * 29) / 100;  // ~28 for 96px, ~20 for 70px
    
    lv_draw_line_dsc_t white_line_dsc;
    lv_draw_line_dsc_init(&white_line_dsc);
    white_line_dsc.color = lv_color_white();
    white_line_dsc.width = 1;
    white_line_dsc.opa = LV_OPA_COVER;
    
    for (int y = 0; y < size; y++) {
        int x_start = -1, x_end = -1;
        
        if (y < cut_outer) {
            x_start = cut_outer - y;
            x_end = size - cut_outer + y;
        } else if (y < size - cut_outer) {
            x_start = 0;
            x_end = size;
        } else {
            x_start = y - (size - cut_outer);
            x_end = size - (y - (size - cut_outer));
        }
        
        if (x_start >= 0 && x_end >= 0) {
            white_line_dsc.p1.x = coords.x1 + x_start;
            white_line_dsc.p1.y = coords.y1 + y;
            white_line_dsc.p2.x = coords.x1 + x_end - 1;
            white_line_dsc.p2.y = coords.y1 + y;
            lv_draw_line(layer, &white_line_dsc);
        }
    }
    
    int cut_inner = cut_outer - border_width;
    int offset = border_width;
    int inner_size = size - (border_width * 2);
    
    lv_draw_line_dsc_t red_line_dsc;
    lv_draw_line_dsc_init(&red_line_dsc);
    red_line_dsc.color = lv_color_hex(0xCC0000);
    red_line_dsc.width = 1;
    red_line_dsc.opa = LV_OPA_COVER;
    
    for (int y = 0; y < inner_size; y++) {
        int x_start = -1, x_end = -1;
        
        if (y < cut_inner) {
            x_start = cut_inner - y;
            x_end = inner_size - cut_inner + y;
        } else if (y < inner_size - cut_inner) {
            x_start = 0;
            x_end = inner_size;
        } else {
            x_start = y - (inner_size - cut_inner);
            x_end = inner_size - (y - (inner_size - cut_inner));
        }
        
        if (x_start >= 0 && x_end >= 0) {
            red_line_dsc.p1.x = coords.x1 + offset + x_start;
            red_line_dsc.p1.y = coords.y1 + offset + y;
            red_line_dsc.p2.x = coords.x1 + offset + x_end - 1;
            red_line_dsc.p2.y = coords.y1 + offset + y;
            lv_draw_line(layer, &red_line_dsc);
        }
    }
}

// Cancel Jog event handler
void UITabControlJog::cancel_jog_event_cb(lv_event_t *e) {
    if (!FluidNCClient::isConnected()) {
        Serial.println("[Jog] Not connected to FluidNC");
        return;
    }

    FluidNCClient::sendCommand("\x85");
    Serial.println("[Jog] Cancel jog command sent");
}

// Z/A Toggle event handler
void UITabControlJog::za_toggle_event_cb(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    int mode = (int)(intptr_t)lv_event_get_user_data(e);
    bool new_is_z_mode = (mode == 1);

    if (new_is_z_mode == is_z_mode) {
        return;
    }

    is_z_mode = new_is_z_mode;

    if (btn_z_mode != nullptr && btn_a_mode != nullptr) {
        if (is_z_mode) {
            lv_obj_set_style_bg_color(btn_z_mode, UITheme::ACCENT_PRIMARY, 0);
            lv_obj_set_style_bg_color(btn_a_mode, UITheme::BG_BUTTON, 0);
        } else {
            lv_obj_set_style_bg_color(btn_z_mode, UITheme::BG_BUTTON, 0);
            lv_obj_set_style_bg_color(btn_a_mode, UITheme::ACCENT_PRIMARY, 0);
        }
    }

    if (is_z_mode) {
        lv_label_set_text(za_header, "Z JOG");
        lv_obj_set_style_text_color(za_header, UITheme::AXIS_Z, 0);

        lv_obj_clear_flag(z_step_label, LV_OBJ_FLAG_HIDDEN);
        for (int i = 0; i < z_step_count; i++) {
            lv_obj_clear_flag(z_step_buttons[i], LV_OBJ_FLAG_HIDDEN);
        }
        lv_obj_clear_flag(btn_z_up, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(z_step_display_bg, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(btn_z_down, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(z_feed_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(z_feedrate_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(z_feed_unit, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(btn_z_minus1000, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(btn_z_minus100, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(btn_z_plus100, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(btn_z_plus1000, LV_OBJ_FLAG_HIDDEN);

        if (a_step_label != nullptr) lv_obj_add_flag(a_step_label, LV_OBJ_FLAG_HIDDEN);
        for (int i = 0; i < a_step_count; i++) {
            if (a_step_buttons[i] != nullptr) {
                lv_obj_add_flag(a_step_buttons[i], LV_OBJ_FLAG_HIDDEN);
            }
        }
        if (btn_a_up != nullptr) lv_obj_add_flag(btn_a_up, LV_OBJ_FLAG_HIDDEN);
        if (a_step_display_bg != nullptr) lv_obj_add_flag(a_step_display_bg, LV_OBJ_FLAG_HIDDEN);
        if (btn_a_down != nullptr) lv_obj_add_flag(btn_a_down, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_label != nullptr) lv_obj_add_flag(a_feed_label, LV_OBJ_FLAG_HIDDEN);
        if (a_feedrate_label != nullptr) lv_obj_add_flag(a_feedrate_label, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_unit != nullptr) lv_obj_add_flag(a_feed_unit, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_minus1000_btn != nullptr) lv_obj_add_flag(a_feed_minus1000_btn, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_minus100_btn != nullptr) lv_obj_add_flag(a_feed_minus100_btn, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_plus100_btn != nullptr) lv_obj_add_flag(a_feed_plus100_btn, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_plus1000_btn != nullptr) lv_obj_add_flag(a_feed_plus1000_btn, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_label_set_text(za_header, "A JOG");
        lv_obj_set_style_text_color(za_header, UITheme::AXIS_A, 0);

        lv_obj_add_flag(z_step_label, LV_OBJ_FLAG_HIDDEN);
        for (int i = 0; i < z_step_count; i++) {
            lv_obj_add_flag(z_step_buttons[i], LV_OBJ_FLAG_HIDDEN);
        }
        lv_obj_add_flag(btn_z_up, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(z_step_display_bg, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_z_down, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(z_feed_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(z_feedrate_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(z_feed_unit, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_z_minus1000, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_z_minus100, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_z_plus100, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_z_plus1000, LV_OBJ_FLAG_HIDDEN);

        if (a_step_label != nullptr) lv_obj_clear_flag(a_step_label, LV_OBJ_FLAG_HIDDEN);
        for (int i = 0; i < a_step_count; i++) {
            if (a_step_buttons[i] != nullptr) {
                lv_obj_clear_flag(a_step_buttons[i], LV_OBJ_FLAG_HIDDEN);
            }
        }
        if (btn_a_up != nullptr) lv_obj_clear_flag(btn_a_up, LV_OBJ_FLAG_HIDDEN);
        if (a_step_display_bg != nullptr) lv_obj_clear_flag(a_step_display_bg, LV_OBJ_FLAG_HIDDEN);
        if (btn_a_down != nullptr) lv_obj_clear_flag(btn_a_down, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_label != nullptr) lv_obj_clear_flag(a_feed_label, LV_OBJ_FLAG_HIDDEN);
        if (a_feedrate_label != nullptr) lv_obj_clear_flag(a_feedrate_label, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_unit != nullptr) lv_obj_clear_flag(a_feed_unit, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_minus1000_btn != nullptr) lv_obj_clear_flag(a_feed_minus1000_btn, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_minus100_btn != nullptr) lv_obj_clear_flag(a_feed_minus100_btn, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_plus100_btn != nullptr) lv_obj_clear_flag(a_feed_plus100_btn, LV_OBJ_FLAG_HIDDEN);
        if (a_feed_plus1000_btn != nullptr) lv_obj_clear_flag(a_feed_plus1000_btn, LV_OBJ_FLAG_HIDDEN);

        update_a_step_display();
        update_a_step_button_styles();
    }

    Serial.printf("[Jog] Switched to %s mode\n", is_z_mode ? "Z" : "A");
}

// A-axis step selection
void UITabControlJog::a_step_button_event_cb(lv_event_t *e) {
    int index = (int)(intptr_t)lv_event_get_user_data(e);

    a_current_step_index = index;
    a_current_step = a_step_values[index];

    update_a_step_display();
    update_a_step_button_styles();

    Serial.printf("A Step size changed to: %.1f\n", a_current_step);
}

// A-axis jog command
void UITabControlJog::a_jog_button_event_cb(lv_event_t *e) {
    if (!FluidNCClient::isConnected()) {
        Serial.println("[Jog] Not connected - ignoring A jog");
        return;
    }

    int direction = (int)(intptr_t)lv_event_get_user_data(e);
    float a_move = a_current_step * direction;

    if (a_feedrate_label == nullptr) return;
    const char *feedrate_text = lv_label_get_text(a_feedrate_label);
    int feedrate = atoi(feedrate_text);

    char cmd[64];
    snprintf(cmd, sizeof(cmd), "$J=G91 A%.3f F%d\n", a_move, feedrate);

    Serial.printf("[Jog] A-axis: %s", cmd);
    FluidNCClient::sendCommand(cmd);
}

// A-axis feedrate adjustment
void UITabControlJog::a_feedrate_adj_event_cb(lv_event_t *e) {
    int adjustment = (int)(intptr_t)lv_event_get_user_data(e);

    if (a_feedrate_label == nullptr) return;

    const char *current_text = lv_label_get_text(a_feedrate_label);
    int current_value = atoi(current_text);

    int new_value = current_value + adjustment;
    if (new_value < 50) new_value = 50;
    if (new_value > 5000) new_value = 5000;

    a_current_feed = new_value;

    char buf[16];
    snprintf(buf, sizeof(buf), "%d", new_value);
    lv_label_set_text(a_feedrate_label, buf);

    update_a_step_display();

    Serial.printf("A Feedrate adjusted by %d to: %d mm/min\n", adjustment, new_value);
}

// A-axis update functions
void UITabControlJog::update_a_step_button_styles() {
    const lv_style_selector_t sel_default =
        static_cast<lv_style_selector_t>(LV_PART_MAIN) |
        static_cast<lv_style_selector_t>(LV_STATE_DEFAULT);
    const lv_style_selector_t sel_pressed =
        static_cast<lv_style_selector_t>(LV_PART_MAIN) |
        static_cast<lv_style_selector_t>(LV_STATE_PRESSED);

    for (int i = 0; i < a_step_count; i++) {
        if (a_step_buttons[i] != nullptr) {
            if (i == a_current_step_index) {
                lv_obj_set_style_bg_color(a_step_buttons[i], UITheme::ACCENT_PRIMARY, sel_default);
                lv_obj_set_style_bg_color(a_step_buttons[i], UITheme::ACCENT_PRIMARY_PRESSED, sel_pressed);
            } else {
                lv_obj_set_style_bg_color(a_step_buttons[i], UITheme::BG_BUTTON, sel_default);
                lv_obj_set_style_bg_color(a_step_buttons[i], UITheme::BORDER_LIGHT, sel_pressed);
            }
        }
    }
}

void UITabControlJog::update_a_step_display() {
    if (a_step_display_label == nullptr) return;
    if (a_feedrate_label == nullptr) return;

    const char *feedrate_text = lv_label_get_text(a_feedrate_label);

    char buf[32];
    if (a_current_step < 1.0f) {
        snprintf(buf, sizeof(buf), "S:%.1f\nF:%s", a_current_step, feedrate_text);
    } else {
        snprintf(buf, sizeof(buf), "S:%.0f\nF:%s", a_current_step, feedrate_text);
    }

    lv_label_set_text(a_step_display_label, buf);
}

// Parse comma-separated step values from settings
void UITabControlJog::parseStepValues() {
    const char* xy_steps_str = UITabSettingsJog::getXYSteps();
    xy_step_count = 0;
    char xy_buffer[64];
    strncpy(xy_buffer, xy_steps_str, sizeof(xy_buffer) - 1);
    xy_buffer[sizeof(xy_buffer) - 1] = '\0';
    
    char* token = strtok(xy_buffer, ",");
    while (token != nullptr && xy_step_count < 5) {
        xy_step_values[xy_step_count++] = atof(token);
        token = strtok(nullptr, ",");
    }
    
    const char* z_steps_str = UITabSettingsJog::getZSteps();
    z_step_count = 0;
    char z_buffer[64];
    strncpy(z_buffer, z_steps_str, sizeof(z_buffer) - 1);
    z_buffer[sizeof(z_buffer) - 1] = '\0';
    
    token = strtok(z_buffer, ",");
    while (token != nullptr && z_step_count < 5) {
        z_step_values[z_step_count++] = atof(token);
        token = strtok(nullptr, ",");
    }
    
    if (UICommon::isAAxisEnabled()) {
        const char* a_steps_str = UITabSettingsJog::getASteps();
        a_step_count = 0;
        char a_buffer[64];
        strncpy(a_buffer, a_steps_str, sizeof(a_buffer) - 1);
        a_buffer[sizeof(a_buffer) - 1] = '\0';
        
        token = strtok(a_buffer, ",");
        while (token != nullptr && a_step_count < 5) {
            a_step_values[a_step_count++] = atof(token);
            token = strtok(nullptr, ",");
        }
    }
    
    Serial.printf("Parsed step values:\n");
    Serial.printf("  XY (%d): ", xy_step_count);
    for (int i = 0; i < xy_step_count; i++) Serial.printf("%g ", xy_step_values[i]);
    Serial.printf("\n  Z (%d): ", z_step_count);
    for (int i = 0; i < z_step_count; i++) Serial.printf("%g ", z_step_values[i]);
    if (UICommon::isAAxisEnabled()) {
        Serial.printf("\n  A (%d): ", a_step_count);
        for (int i = 0; i < a_step_count; i++) Serial.printf("%g ", a_step_values[i]);
    }
    Serial.printf("\n");
}

int UITabControlJog::findClosestStepIndex(const float* step_values, int step_count, float target_value) {
    if (step_count == 0) return 0;
    
    int closest_index = 0;
    float min_diff = fabs(step_values[0] - target_value);
    
    for (int i = 1; i < step_count; i++) {
        float diff = fabs(step_values[i] - target_value);
        if (diff < min_diff) {
            min_diff = diff;
            closest_index = i;
        }
    }
    
    return closest_index;
}

void UITabControlJog::formatStepValue(float value, char* buffer, size_t buffer_size) {
    if (fmod(value, 1.0f) == 0.0f) {
        snprintf(buffer, buffer_size, "%.0f", value);
    } else {
        snprintf(buffer, buffer_size, "%g", value);
    }
}