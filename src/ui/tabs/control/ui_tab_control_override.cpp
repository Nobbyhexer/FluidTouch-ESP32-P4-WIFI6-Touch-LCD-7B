#include "ui/tabs/control/ui_tab_control_override.h"
#include "ui/ui_theme.h"
#include "config.h"
#include "network/fluidnc_client.h"

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const OVR_FONT_HEADER = &lv_font_montserrat_22;
static const lv_font_t *const OVR_FONT_VALUE  = &lv_font_montserrat_40;
static const lv_font_t *const OVR_FONT_BTN    = &lv_font_montserrat_24;

static constexpr int OVR_COL_W       = 255;
static constexpr int OVR_BTN_W       = 215;
static constexpr int OVR_BTN_H       = 56;
static constexpr int OVR_ROW_GAP     = 10;
static constexpr int OVR_COL_GAP     = 12;
static constexpr int OVR_CONT_PAD    = 6;
#else
// Layout constants for 800x480 display
static const lv_font_t *const OVR_FONT_HEADER = &lv_font_montserrat_18;
static const lv_font_t *const OVR_FONT_VALUE  = &lv_font_montserrat_32;
static const lv_font_t *const OVR_FONT_BTN    = &lv_font_montserrat_20;

static constexpr int OVR_COL_W       = 255;
static constexpr int OVR_BTN_W       = 150;
static constexpr int OVR_BTN_H       = 45;
static constexpr int OVR_ROW_GAP     = 8;
static constexpr int OVR_COL_GAP     = 8;
static constexpr int OVR_CONT_PAD    = 5;
#endif

// Static label pointers
lv_obj_t* UITabControlOverride::lbl_feed_value = nullptr;
lv_obj_t* UITabControlOverride::lbl_rapid_value = nullptr;
lv_obj_t* UITabControlOverride::lbl_spindle_value = nullptr;

// Feed override event handlers
static void feed_coarse_plus_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x91, 0};  // FeedOvrCoarsePlus (+10%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Feed Override: +10%");
    }
}

static void feed_coarse_minus_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x92, 0};  // FeedOvrCoarseMinus (-10%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Feed Override: -10%");
    }
}

static void feed_fine_plus_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x93, 0};  // FeedOvrFinePlus (+1%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Feed Override: +1%");
    }
}

static void feed_fine_minus_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x94, 0};  // FeedOvrFineMinus (-1%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Feed Override: -1%");
    }
}

static void feed_reset_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x90, 0};  // FeedOvrReset (100%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Feed Override: Reset to 100%");
    }
}

// Rapid override event handlers
static void rapid_100_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x95, 0};  // RapidOvrReset (100%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Rapid Override: 100%");
    }
}

static void rapid_50_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x96, 0};  // RapidOvrMedium (50%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Rapid Override: 50%");
    }
}

static void rapid_25_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x97, 0};  // RapidOvrLow (25%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Rapid Override: 25%");
    }
}

// Spindle override event handlers
static void spindle_coarse_plus_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x9A, 0};  // SpindleOvrCoarsePlus (+10%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Spindle Override: +10%");
    }
}

static void spindle_coarse_minus_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x9B, 0};  // SpindleOvrCoarseMinus (-10%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Spindle Override: -10%");
    }
}

static void spindle_fine_plus_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x9C, 0};  // SpindleOvrFinePlus (+1%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Spindle Override: +1%");
    }
}

static void spindle_fine_minus_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x9D, 0};  // SpindleOvrFineMinus (-1%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Spindle Override: -1%");
    }
}

static void spindle_reset_handler(lv_event_t* e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        char cmd[2] = {0x99, 0};  // SpindleOvrReset (100%)
        FluidNCClient::sendCommand(cmd);
        Serial.println("Spindle Override: Reset to 100%");
    }
}

static lv_obj_t* create_override_column(lv_obj_t* parent, const char* title, lv_obj_t** out_value_lbl) {
    lv_obj_t* col = lv_obj_create(parent);
    lv_obj_set_size(col, OVR_COL_W, lv_pct(100));
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(col, OVR_CONT_PAD, 0);
    lv_obj_set_style_pad_row(col, OVR_ROW_GAP, 0);
    lv_obj_set_style_border_width(col, 0, 0);
    lv_obj_set_style_bg_opa(col, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(col, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* header = lv_label_create(col);
    lv_label_set_text(header, title);
    lv_obj_set_style_text_font(header, OVR_FONT_HEADER, 0);
    lv_obj_set_style_text_color(header, UITheme::TEXT_DISABLED, 0);

    *out_value_lbl = lv_label_create(col);
    lv_label_set_text(*out_value_lbl, "100%");
    lv_obj_set_style_text_font(*out_value_lbl, OVR_FONT_VALUE, 0);
    lv_obj_set_style_text_color(*out_value_lbl, UITheme::ACCENT_SECONDARY, 0);

    return col;
}

static void create_override_button(lv_obj_t* col, const char* text, lv_color_t bg_color, lv_event_cb_t cb) {
    lv_obj_t* btn = lv_button_create(col);
    lv_obj_set_size(btn, OVR_BTN_W, OVR_BTN_H);
    lv_obj_set_style_bg_color(btn, bg_color, 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t* lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, OVR_FONT_BTN, 0);
    lv_obj_center(lbl);
}

lv_obj_t* UITabControlOverride::create(lv_obj_t* parent) {
    // Create main container with 3 columns
    lv_obj_t* cont = lv_obj_create(parent);
    lv_obj_set_size(cont, lv_pct(100), lv_pct(100));
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(cont, OVR_CONT_PAD, 0);
    lv_obj_set_style_pad_column(cont, OVR_COL_GAP, 0);
    lv_obj_set_style_border_width(cont, 0, 0);
    lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(cont, LV_OBJ_FLAG_SCROLLABLE);

    // === COLUMN 1: FEED OVERRIDE ===
    lv_obj_t* feed_col = create_override_column(cont, "FEED", &lbl_feed_value);
    create_override_button(feed_col, "100%", UITheme::BTN_CONNECT, feed_reset_handler);
    create_override_button(feed_col, "+10%", UITheme::TEXT_DARK, feed_coarse_plus_handler);
    create_override_button(feed_col, "+1%",  UITheme::TEXT_DARK, feed_fine_plus_handler);
    create_override_button(feed_col, "-1%",  UITheme::TEXT_DARK, feed_fine_minus_handler);
    create_override_button(feed_col, "-10%", UITheme::TEXT_DARK, feed_coarse_minus_handler);

    // === COLUMN 2: RAPID OVERRIDE ===
    lv_obj_t* rapid_col = create_override_column(cont, "RAPID", &lbl_rapid_value);
    create_override_button(rapid_col, "100%", UITheme::BTN_CONNECT, rapid_100_handler);
    create_override_button(rapid_col, "50%",  UITheme::TEXT_DARK, rapid_50_handler);
    create_override_button(rapid_col, "25%",  UITheme::TEXT_DARK, rapid_25_handler);

    // === COLUMN 3: SPINDLE OVERRIDE ===
    lv_obj_t* spindle_col = create_override_column(cont, "SPINDLE", &lbl_spindle_value);
    create_override_button(spindle_col, "100%", UITheme::BTN_CONNECT, spindle_reset_handler);
    create_override_button(spindle_col, "+10%", UITheme::TEXT_DARK, spindle_coarse_plus_handler);
    create_override_button(spindle_col, "+1%",  UITheme::TEXT_DARK, spindle_fine_plus_handler);
    create_override_button(spindle_col, "-1%",  UITheme::TEXT_DARK, spindle_fine_minus_handler);
    create_override_button(spindle_col, "-10%", UITheme::TEXT_DARK, spindle_coarse_minus_handler);

    return cont;
}

void UITabControlOverride::updateValues(float feed_ovr, float rapid_ovr, float spindle_ovr) {
    char buf[16];
    
    if (lbl_feed_value) {
        snprintf(buf, sizeof(buf), "%.0f%%", feed_ovr);
        lv_label_set_text(lbl_feed_value, buf);
    }
    if (lbl_rapid_value) {
        snprintf(buf, sizeof(buf), "%.0f%%", rapid_ovr);
        lv_label_set_text(lbl_rapid_value, buf);
    }
    if (lbl_spindle_value) {
        snprintf(buf, sizeof(buf), "%.0f%%", spindle_ovr);
        lv_label_set_text(lbl_spindle_value, buf);
    }
}