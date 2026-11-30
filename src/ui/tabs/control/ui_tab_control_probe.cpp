#include "ui/tabs/control/ui_tab_control_probe.h"
#include "ui/tabs/settings/ui_tab_settings_probe.h"
#include "ui/ui_theme.h"
#include "ui/ui_common.h"
#include "ui/wcs_config.h"
#include "network/fluidnc_client.h"
#include "config.h"
#include <lvgl.h>

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const PROBE_FONT_HEADER = &lv_font_montserrat_20;
static const lv_font_t *const PROBE_FONT_BTN    = &lv_font_montserrat_24;
static const lv_font_t *const PROBE_FONT_PARAM  = &lv_font_montserrat_22;
static const lv_font_t *const PROBE_FONT_UNIT   = &lv_font_montserrat_20;
static const lv_font_t *const PROBE_FONT_RESULT = &lv_font_montserrat_20;
static const lv_font_t *const PROBE_FONT_KB     = &lv_font_montserrat_24;

static constexpr int AXIS_X_START     = 12;
static constexpr int AXIS_BTN_W       = 135;
static constexpr int AXIS_BTN_H       = 68;
static constexpr int AXIS_BTN_GAP     = 16;
static constexpr int AXIS_BTN_Y_OFF   = 36;
static constexpr int AXIS_SECTION_STEP = 142;

static constexpr int PARAMS_X         = 335;
static constexpr int INPUT_X          = 550;
static constexpr int INPUT_W          = 145;
static constexpr int INPUT_H          = 52;
static constexpr int UNIT_X           = 710;
static constexpr int PARAM_START_Y    = 50;
static constexpr int PARAM_ROW_STEP   = 64;
static constexpr int PARAM_LBL_Y_OFF  = 13;

static constexpr int RESULT_HDR_Y     = 315;
static constexpr int IND_SIZE         = 16;
static constexpr int IND_RADIUS       = 8;
static constexpr int RESULT_BOX_Y     = 350;
static constexpr int RESULT_BOX_W     = 455;
static constexpr int RESULT_BOX_H     = 82;
static constexpr int RESULT_BOX_PAD   = 8;

static constexpr int KB_HEIGHT        = 260;
static constexpr int KB_PAD_BOTTOM    = 280;
#else
// Layout constants for 800x480 display
static const lv_font_t *const PROBE_FONT_HEADER = &lv_font_montserrat_18;
static const lv_font_t *const PROBE_FONT_BTN    = &lv_font_montserrat_20;
static const lv_font_t *const PROBE_FONT_PARAM  = &lv_font_montserrat_18;
static const lv_font_t *const PROBE_FONT_UNIT   = &lv_font_montserrat_18;
static const lv_font_t *const PROBE_FONT_RESULT = &lv_font_montserrat_16;
static const lv_font_t *const PROBE_FONT_KB     = &lv_font_montserrat_20;

static constexpr int AXIS_X_START     = 10;
static constexpr int AXIS_BTN_W       = 100;
static constexpr int AXIS_BTN_H       = 50;
static constexpr int AXIS_BTN_GAP     = 10;
static constexpr int AXIS_BTN_Y_OFF   = 35;
static constexpr int AXIS_SECTION_STEP = 105;

static constexpr int PARAMS_X         = 260;
static constexpr int INPUT_X          = 420;
static constexpr int INPUT_W          = 120;
static constexpr int INPUT_H          = 45;
static constexpr int UNIT_X           = 550;
static constexpr int PARAM_START_Y    = 45;
static constexpr int PARAM_ROW_STEP   = 55;
static constexpr int PARAM_LBL_Y_OFF  = 11;

static constexpr int RESULT_HDR_Y     = 260;
static constexpr int IND_SIZE         = 14;
static constexpr int IND_RADIUS       = 7;
static constexpr int RESULT_BOX_Y     = 295;
static constexpr int RESULT_BOX_W     = 370;
static constexpr int RESULT_BOX_H     = 50;
static constexpr int RESULT_BOX_PAD   = 3;

static constexpr int KB_HEIGHT        = 220;
static constexpr int KB_PAD_BOTTOM    = 240;
#endif

// Static member for results display
lv_obj_t* UITabControlProbe::results_text = nullptr;
lv_obj_t* UITabControlProbe::probe_indicator = nullptr;

// Keyboard support
lv_obj_t* UITabControlProbe::keyboard = nullptr;
lv_obj_t* UITabControlProbe::parent_tab = nullptr;

// Track which axis was last probed
char UITabControlProbe::last_probed_axis = '\0';

// Temporary storage for pending probe operation (when WCS is locked)
static char pending_axis = '\0';
static char pending_direction = '\0';

// Static pointers to input fields for reading values
static lv_obj_t* feed_input_ptr = nullptr;
static lv_obj_t* dist_input_ptr = nullptr;
static lv_obj_t* retract_input_ptr = nullptr;
static lv_obj_t* thickness_input_ptr = nullptr;

// Forward declaration for event handler
static void textarea_focused_event_handler(lv_event_t *e);

void UITabControlProbe::create(lv_obj_t *parent) {
    parent_tab = parent;
    
    UITabSettingsProbe::loadPreferences();
    lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLLABLE);
    
    const int btn_plus_x = AXIS_X_START + AXIS_BTN_W + AXIS_BTN_GAP;

    // === X-AXIS SECTION (skipped when X-axis disabled) ===
    int section_y = 10;
    if (UICommon::isXAxisEnabled()) {
        lv_obj_t* x_header = lv_label_create(parent);
        lv_label_set_text(x_header, "X-AXIS");
        lv_obj_set_style_text_font(x_header, PROBE_FONT_HEADER, 0);
        lv_obj_set_style_text_color(x_header, UITheme::TEXT_DISABLED, 0);
        lv_obj_set_pos(x_header, AXIS_X_START, section_y);
        
        lv_obj_t* x_minus_btn = lv_button_create(parent);
        lv_obj_set_size(x_minus_btn, AXIS_BTN_W, AXIS_BTN_H);
        lv_obj_set_pos(x_minus_btn, AXIS_X_START, section_y + AXIS_BTN_Y_OFF);
        lv_obj_set_style_bg_color(x_minus_btn, UITheme::AXIS_X, 0);
        lv_obj_add_event_cb(x_minus_btn, probe_x_minus_handler, LV_EVENT_CLICKED, NULL);
        lv_obj_t* x_minus_lbl = lv_label_create(x_minus_btn);
        lv_label_set_text(x_minus_lbl, "X-");
        lv_obj_set_style_text_font(x_minus_lbl, PROBE_FONT_BTN, 0);
        lv_obj_center(x_minus_lbl);
        
        lv_obj_t* x_plus_btn = lv_button_create(parent);
        lv_obj_set_size(x_plus_btn, AXIS_BTN_W, AXIS_BTN_H);
        lv_obj_set_pos(x_plus_btn, btn_plus_x, section_y + AXIS_BTN_Y_OFF);
        lv_obj_set_style_bg_color(x_plus_btn, UITheme::AXIS_X, 0);
        lv_obj_add_event_cb(x_plus_btn, probe_x_plus_handler, LV_EVENT_CLICKED, NULL);
        lv_obj_t* x_plus_lbl = lv_label_create(x_plus_btn);
        lv_label_set_text(x_plus_lbl, "X+");
        lv_obj_set_style_text_font(x_plus_lbl, PROBE_FONT_BTN, 0);
        lv_obj_center(x_plus_lbl);

        section_y += AXIS_SECTION_STEP;
    }
    
    // === Y-AXIS SECTION (skipped when Y-axis disabled) ===
    if (UICommon::isYAxisEnabled()) {
        lv_obj_t* y_header = lv_label_create(parent);
        lv_label_set_text(y_header, "Y-AXIS");
        lv_obj_set_style_text_font(y_header, PROBE_FONT_HEADER, 0);
        lv_obj_set_style_text_color(y_header, UITheme::TEXT_DISABLED, 0);
        lv_obj_set_pos(y_header, AXIS_X_START, section_y);
        
        lv_obj_t* y_minus_btn = lv_button_create(parent);
        lv_obj_set_size(y_minus_btn, AXIS_BTN_W, AXIS_BTN_H);
        lv_obj_set_pos(y_minus_btn, AXIS_X_START, section_y + AXIS_BTN_Y_OFF);
        lv_obj_set_style_bg_color(y_minus_btn, UITheme::AXIS_Y, 0);
        lv_obj_add_event_cb(y_minus_btn, probe_y_minus_handler, LV_EVENT_CLICKED, NULL);
        lv_obj_t* y_minus_lbl = lv_label_create(y_minus_btn);
        lv_label_set_text(y_minus_lbl, "Y-");
        lv_obj_set_style_text_font(y_minus_lbl, PROBE_FONT_BTN, 0);
        lv_obj_center(y_minus_lbl);
        
        lv_obj_t* y_plus_btn = lv_button_create(parent);
        lv_obj_set_size(y_plus_btn, AXIS_BTN_W, AXIS_BTN_H);
        lv_obj_set_pos(y_plus_btn, btn_plus_x, section_y + AXIS_BTN_Y_OFF);
        lv_obj_set_style_bg_color(y_plus_btn, UITheme::AXIS_Y, 0);
        lv_obj_add_event_cb(y_plus_btn, probe_y_plus_handler, LV_EVENT_CLICKED, NULL);
        lv_obj_t* y_plus_lbl = lv_label_create(y_plus_btn);
        lv_label_set_text(y_plus_lbl, "Y+");
        lv_obj_set_style_text_font(y_plus_lbl, PROBE_FONT_BTN, 0);
        lv_obj_center(y_plus_lbl);

        section_y += AXIS_SECTION_STEP;
    }
    
    // === Z-AXIS SECTION (skipped when Z-axis disabled) ===
    if (UICommon::isZAxisEnabled()) {
        lv_obj_t* z_header = lv_label_create(parent);
        lv_label_set_text(z_header, "Z-AXIS");
        lv_obj_set_style_text_font(z_header, PROBE_FONT_HEADER, 0);
        lv_obj_set_style_text_color(z_header, UITheme::TEXT_DISABLED, 0);
        lv_obj_set_pos(z_header, AXIS_X_START, section_y);
        
        lv_obj_t* z_minus_btn = lv_button_create(parent);
        lv_obj_set_size(z_minus_btn, AXIS_BTN_W, AXIS_BTN_H);
        lv_obj_set_pos(z_minus_btn, AXIS_X_START, section_y + AXIS_BTN_Y_OFF);
        lv_obj_set_style_bg_color(z_minus_btn, UITheme::AXIS_Z, 0);
        lv_obj_add_event_cb(z_minus_btn, probe_z_minus_handler, LV_EVENT_CLICKED, NULL);
        lv_obj_t* z_minus_lbl = lv_label_create(z_minus_btn);
        lv_label_set_text(z_minus_lbl, "Z-");
        lv_obj_set_style_text_font(z_minus_lbl, PROBE_FONT_BTN, 0);
        lv_obj_center(z_minus_lbl);

        section_y += AXIS_SECTION_STEP;
    }
    
    // === PARAMETERS SECTION (Right Side) ===
    lv_obj_t* params_header = lv_label_create(parent);
    lv_label_set_text(params_header, "PARAMETERS");
    lv_obj_set_style_text_font(params_header, PROBE_FONT_HEADER, 0);
    lv_obj_set_style_text_color(params_header, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(params_header, PARAMS_X, 10);

    char buf[16];
    int row_y = PARAM_START_Y;

    // Feed Rate
    lv_obj_t* feed_label = lv_label_create(parent);
    lv_label_set_text(feed_label, "Feed Rate:");
    lv_obj_set_style_text_font(feed_label, PROBE_FONT_PARAM, 0);
    lv_obj_set_style_text_color(feed_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(feed_label, PARAMS_X, row_y + PARAM_LBL_Y_OFF);
    
    feed_input_ptr = lv_textarea_create(parent);
    lv_textarea_set_one_line(feed_input_ptr, true);
    lv_obj_set_style_text_font(feed_input_ptr, PROBE_FONT_PARAM, 0);
    snprintf(buf, sizeof(buf), "%d", UITabSettingsProbe::getDefaultFeedRate());
    lv_textarea_set_text(feed_input_ptr, buf);
    lv_textarea_set_accepted_chars(feed_input_ptr, "0123456789");
    lv_obj_set_size(feed_input_ptr, INPUT_W, INPUT_H);
    lv_obj_set_pos(feed_input_ptr, INPUT_X, row_y);
    lv_obj_clear_flag(feed_input_ptr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(feed_input_ptr, textarea_focused_event_handler, LV_EVENT_FOCUSED, nullptr);
    
    lv_obj_t* feed_unit = lv_label_create(parent);
    lv_label_set_text(feed_unit, "mm/min");
    lv_obj_set_style_text_font(feed_unit, PROBE_FONT_UNIT, 0);
    lv_obj_set_style_text_color(feed_unit, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(feed_unit, UNIT_X, row_y + PARAM_LBL_Y_OFF);
    
    // Max Distance
    row_y += PARAM_ROW_STEP;
    lv_obj_t* dist_label = lv_label_create(parent);
    lv_label_set_text(dist_label, "Max Distance:");
    lv_obj_set_style_text_font(dist_label, PROBE_FONT_PARAM, 0);
    lv_obj_set_style_text_color(dist_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(dist_label, PARAMS_X, row_y + PARAM_LBL_Y_OFF);
    
    dist_input_ptr = lv_textarea_create(parent);
    lv_textarea_set_one_line(dist_input_ptr, true);
    lv_obj_set_style_text_font(dist_input_ptr, PROBE_FONT_PARAM, 0);
    snprintf(buf, sizeof(buf), "%d", UITabSettingsProbe::getDefaultMaxDistance());
    lv_textarea_set_text(dist_input_ptr, buf);
    lv_textarea_set_accepted_chars(dist_input_ptr, "0123456789");
    lv_obj_set_size(dist_input_ptr, INPUT_W, INPUT_H);
    lv_obj_set_pos(dist_input_ptr, INPUT_X, row_y);
    lv_obj_clear_flag(dist_input_ptr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(dist_input_ptr, textarea_focused_event_handler, LV_EVENT_FOCUSED, nullptr);
    
    lv_obj_t* dist_unit = lv_label_create(parent);
    lv_label_set_text(dist_unit, "mm");
    lv_obj_set_style_text_font(dist_unit, PROBE_FONT_UNIT, 0);
    lv_obj_set_style_text_color(dist_unit, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(dist_unit, UNIT_X, row_y + PARAM_LBL_Y_OFF);
    
    // Retract Distance
    row_y += PARAM_ROW_STEP;
    lv_obj_t* retract_label = lv_label_create(parent);
    lv_label_set_text(retract_label, "Retract:");
    lv_obj_set_style_text_font(retract_label, PROBE_FONT_PARAM, 0);
    lv_obj_set_style_text_color(retract_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(retract_label, PARAMS_X, row_y + PARAM_LBL_Y_OFF);
    
    retract_input_ptr = lv_textarea_create(parent);
    lv_textarea_set_one_line(retract_input_ptr, true);
    lv_obj_set_style_text_font(retract_input_ptr, PROBE_FONT_PARAM, 0);
    snprintf(buf, sizeof(buf), "%d", UITabSettingsProbe::getDefaultRetract());
    lv_textarea_set_text(retract_input_ptr, buf);
    lv_textarea_set_accepted_chars(retract_input_ptr, "0123456789");
    lv_obj_set_size(retract_input_ptr, INPUT_W, INPUT_H);
    lv_obj_set_pos(retract_input_ptr, INPUT_X, row_y);
    lv_obj_clear_flag(retract_input_ptr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(retract_input_ptr, textarea_focused_event_handler, LV_EVENT_FOCUSED, nullptr);
    
    lv_obj_t* retract_unit = lv_label_create(parent);
    lv_label_set_text(retract_unit, "mm");
    lv_obj_set_style_text_font(retract_unit, PROBE_FONT_UNIT, 0);
    lv_obj_set_style_text_color(retract_unit, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(retract_unit, UNIT_X, row_y + PARAM_LBL_Y_OFF);
    
    // Probe Thickness (P parameter)
    row_y += PARAM_ROW_STEP;
    lv_obj_t* thickness_label = lv_label_create(parent);
    lv_label_set_text(thickness_label, "Probe Thickness:");
    lv_obj_set_style_text_font(thickness_label, PROBE_FONT_PARAM, 0);
    lv_obj_set_style_text_color(thickness_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(thickness_label, PARAMS_X, row_y + PARAM_LBL_Y_OFF);
    
    thickness_input_ptr = lv_textarea_create(parent);
    lv_textarea_set_one_line(thickness_input_ptr, true);
    lv_obj_set_style_text_font(thickness_input_ptr, PROBE_FONT_PARAM, 0);
    snprintf(buf, sizeof(buf), "%.1f", UITabSettingsProbe::getDefaultThickness());
    lv_textarea_set_text(thickness_input_ptr, buf);
    lv_textarea_set_accepted_chars(thickness_input_ptr, "0123456789.");
    lv_obj_set_size(thickness_input_ptr, INPUT_W, INPUT_H);
    lv_obj_set_pos(thickness_input_ptr, INPUT_X, row_y);
    lv_obj_clear_flag(thickness_input_ptr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(thickness_input_ptr, textarea_focused_event_handler, LV_EVENT_FOCUSED, nullptr);
    
    lv_obj_t* thickness_unit = lv_label_create(parent);
    lv_label_set_text(thickness_unit, "mm");
    lv_obj_set_style_text_font(thickness_unit, PROBE_FONT_UNIT, 0);
    lv_obj_set_style_text_color(thickness_unit, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(thickness_unit, UNIT_X, row_y + PARAM_LBL_Y_OFF);
    
    // === RESULTS SECTION ===
    lv_obj_t* results_header = lv_label_create(parent);
    lv_label_set_text(results_header, "PROBE RESULT");
    lv_obj_set_style_text_font(results_header, PROBE_FONT_HEADER, 0);
    lv_obj_set_style_text_color(results_header, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(results_header, PARAMS_X + IND_SIZE + 8, RESULT_HDR_Y);

    probe_indicator = lv_obj_create(parent);
    lv_obj_set_size(probe_indicator, IND_SIZE, IND_SIZE);
    lv_obj_set_pos(probe_indicator, PARAMS_X, RESULT_HDR_Y + 4);
    lv_obj_set_style_radius(probe_indicator, IND_RADIUS, 0);
    lv_obj_set_style_bg_color(probe_indicator, UITheme::BG_BUTTON, 0);
    lv_obj_set_style_border_width(probe_indicator, 1, 0);
    lv_obj_set_style_border_color(probe_indicator, UITheme::BORDER_MEDIUM, 0);
    lv_obj_clear_flag(probe_indicator, LV_OBJ_FLAG_SCROLLABLE);
    
    results_text = lv_textarea_create(parent);
    lv_textarea_set_text(results_text, "No probe data");
    lv_obj_set_size(results_text, RESULT_BOX_W, RESULT_BOX_H);
    lv_obj_set_pos(results_text, PARAMS_X, RESULT_BOX_Y);
    lv_obj_set_style_text_font(results_text, PROBE_FONT_RESULT, 0);
    lv_obj_set_style_pad_all(results_text, RESULT_BOX_PAD, 0);
    lv_obj_clear_flag(results_text, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(results_text, LV_OBJ_FLAG_SCROLLABLE);
}

// Event handlers
void UITabControlProbe::updateProbe(bool triggered) {
    if (!probe_indicator) return;
    lv_obj_set_style_bg_color(probe_indicator, triggered ? UITheme::BTN_PLAY : UITheme::BG_BUTTON, 0);
}

void UITabControlProbe::probe_x_minus_handler(lv_event_t* e) {
    executeProbe('X', '-');
}

void UITabControlProbe::probe_x_plus_handler(lv_event_t* e) {
    executeProbe('X', '+');
}

void UITabControlProbe::probe_y_minus_handler(lv_event_t* e) {
    executeProbe('Y', '-');
}

void UITabControlProbe::probe_y_plus_handler(lv_event_t* e) {
    executeProbe('Y', '+');
}

void UITabControlProbe::probe_z_minus_handler(lv_event_t* e) {
    executeProbe('Z', '-');
}

void UITabControlProbe::executeProbe(char axis, char direction, bool checkWcsLock) {
    if (!FluidNCClient::isConnected()) {
        if (results_text) {
            lv_textarea_set_text(results_text, "Error: Not connected to FluidNC");
        }
        return;
    }
    
    // Check if current WCS is locked (if requested)
    if (checkWcsLock && WCSConfig::isCurrentWCSLocked()) {
        const FluidNCStatus& status = FluidNCClient::getStatus();
        char wcs_name[32];
        WCSConfig::getCurrentWCSName(wcs_name, sizeof(wcs_name));
        
        Serial.printf("[Probe] WCS %s is locked, showing confirmation\n", status.modal_wcs);
        
        pending_axis = axis;
        pending_direction = direction;
        
        UICommon::showWCSLockDialog(status.modal_wcs, wcs_name, [](lv_event_t *e) {
            Serial.println("[Probe] Confirmed probe on locked WCS - executing probe");
            UITabControlProbe::executeProbe(pending_axis, pending_direction, false);
        });
        return;
    }
    
    last_probed_axis = axis;
    
    const char* feed_text = lv_textarea_get_text(feed_input_ptr);
    const char* dist_text = lv_textarea_get_text(dist_input_ptr);
    const char* retract_text = lv_textarea_get_text(retract_input_ptr);
    const char* thickness_text = lv_textarea_get_text(thickness_input_ptr);
    
    float feed_rate = atof(feed_text);
    float max_dist = atof(dist_text);
    float retract = atof(retract_text);
    float thickness = atof(thickness_text);
    
    if (feed_rate <= 0 || max_dist <= 0) {
        if (results_text) {
            lv_textarea_set_text(results_text, "Error: Invalid feed rate or distance");
        }
        return;
    }
    
    if (results_text) {
        char status[64];
        snprintf(status, sizeof(status), "Probing %c%c...", axis, direction);
        lv_textarea_set_text(results_text, status);
    }
    
    const char* saved_distance_mode = FluidNCClient::getStatus().modal_distance;
    FluidNCClient::sendCommand("G91\n");
    
    char command[128];
    if (thickness > 0.001) {
        snprintf(command, sizeof(command), "G38.2 %c%.1f F%.0f P%.2f\n", 
                 axis, (direction == '-' ? -max_dist : max_dist), feed_rate, thickness);
    } else {
        snprintf(command, sizeof(command), "G38.2 %c%.1f F%.0f\n", 
                 axis, (direction == '-' ? -max_dist : max_dist), feed_rate);
    }
    
    Serial.printf("Probe: Sending command: %s\n", command);
    FluidNCClient::sendCommand(command);
    
    if (retract > 0.001) {
        char retract_sign = (direction == '-') ? ' ' : '-';
        char retract_command[64];
        snprintf(retract_command, sizeof(retract_command), "G0 %c%c%.2f\n", 
                 axis, retract_sign, retract);
        Serial.printf("Probe: Sending retract: %s", retract_command);
        FluidNCClient::sendCommand(retract_command);
    }
    
    char restore_cmd[8];
    snprintf(restore_cmd, sizeof(restore_cmd), "%s\n", saved_distance_mode);
    FluidNCClient::sendCommand(restore_cmd);
}

void UITabControlProbe::updateResult(const char* message) {
    if (results_text && message) {
        lv_textarea_set_text(results_text, message);
    }
}

void UITabControlProbe::updateResult(float x, float y, float z, bool success) {
    if (!results_text) return;
    
    char result[256];
    if (success) {
        const char* axis_name = "";
        float axis_value = 0.0f;
        
        switch (last_probed_axis) {
            case 'X':
                axis_name = "X";
                axis_value = x;
                break;
            case 'Y':
                axis_name = "Y";
                axis_value = y;
                break;
            case 'Z':
                axis_name = "Z";
                axis_value = z;
                break;
            default:
                snprintf(result, sizeof(result), 
                        "SUCCESS\nX:%.3f Y:%.3f Z:%.3f", 
                        x, y, z);
                lv_textarea_set_text(results_text, result);
                return;
        }
        
        snprintf(result, sizeof(result), 
                "SUCCESS\n%s: %.3f mm", 
                axis_name, axis_value);
    } else {
        snprintf(result, sizeof(result), 
                "FAILED\nNo contact detected");
    }
    
    lv_textarea_set_text(results_text, result);
}

// Textarea focused event handler - show keyboard
static void textarea_focused_event_handler(lv_event_t *e) {
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_target(e);
    UITabControlProbe::showKeyboard(ta);
}

// Show keyboard
void UITabControlProbe::showKeyboard(lv_obj_t *ta) {
    if (!keyboard) {
        keyboard = lv_keyboard_create(lv_scr_act());
        lv_obj_set_size(keyboard, SCREEN_WIDTH, KB_HEIGHT);
        lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_set_style_text_font(keyboard, PROBE_FONT_KB, 0);
        lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_NUMBER);
        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) { UITabControlProbe::hideKeyboard(); }, LV_EVENT_READY, nullptr);
        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) { UITabControlProbe::hideKeyboard(); }, LV_EVENT_CANCEL, nullptr);
        if (parent_tab) {
            lv_obj_add_event_cb(parent_tab, [](lv_event_t *e) { UITabControlProbe::hideKeyboard(); }, LV_EVENT_CLICKED, nullptr);
        }
    }
    
    if (parent_tab) {
        lv_obj_add_flag(parent_tab, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_pad_bottom(parent_tab, KB_PAD_BOTTOM, 0);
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
        
        lv_coord_t visible_height = SCREEN_HEIGHT - STATUS_BAR_HEIGHT - KB_HEIGHT;
        lv_coord_t ta_height = lv_obj_get_height(ta);
        lv_coord_t target_position = visible_height - ta_height - 10;
        
        lv_coord_t scroll_y = ta_y - target_position;
        if (scroll_y < 0) scroll_y = 0;
        
        lv_obj_scroll_to_y(parent_tab, scroll_y, LV_ANIM_ON);
    }
}

// Hide keyboard
void UITabControlProbe::hideKeyboard() {
    if (keyboard) {
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
        
        if (parent_tab) {
            lv_obj_clear_flag(parent_tab, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_pad_bottom(parent_tab, 10, 0);
            lv_obj_scroll_to_y(parent_tab, 0, LV_ANIM_ON);
        }
    }
}