#include "ui/tabs/ui_tab_status.h"
#include "ui/tabs/settings/ui_tab_settings_jog.h"
#include "ui/ui_theme.h"
#include "ui/ui_common.h"
#include "ui/machine_config.h"
#include "ui/wcs_config.h"
#include "ui/fonts/fontawesome_icons_20.h"
#include "network/fluidnc_client.h"
#include <Arduino.h>
#include <Preferences.h>
#include <cstring>
#include <stdio.h>

// Static member initialization
lv_obj_t *UITabStatus::lbl_message = nullptr;
lv_obj_t *UITabStatus::lbl_state = nullptr;
lv_obj_t *UITabStatus::btn_pause = nullptr;
lv_obj_t *UITabStatus::lbl_pause = nullptr;
lv_obj_t *UITabStatus::btn_stop = nullptr;
lv_obj_t *UITabStatus::btn_cancel_jog = nullptr;
lv_obj_t *UITabStatus::lbl_wpos_x = nullptr;
lv_obj_t *UITabStatus::lbl_wpos_y = nullptr;
lv_obj_t *UITabStatus::lbl_wpos_z = nullptr;
lv_obj_t *UITabStatus::lbl_wpos_a = nullptr;
lv_obj_t *UITabStatus::ind_limit_x = nullptr;
lv_obj_t *UITabStatus::ind_limit_y = nullptr;
lv_obj_t *UITabStatus::ind_limit_z = nullptr;
lv_obj_t *UITabStatus::ind_limit_a = nullptr;
lv_obj_t *UITabStatus::ind_probe = nullptr;
uint32_t UITabStatus::last_limit_trigger_x_ms = 0;
uint32_t UITabStatus::last_limit_trigger_y_ms = 0;
uint32_t UITabStatus::last_limit_trigger_z_ms = 0;
uint32_t UITabStatus::last_limit_trigger_a_ms = 0;
lv_obj_t *UITabStatus::lbl_mpos_x = nullptr;
lv_obj_t *UITabStatus::lbl_mpos_y = nullptr;
lv_obj_t *UITabStatus::lbl_mpos_z = nullptr;
lv_obj_t *UITabStatus::lbl_mpos_a = nullptr;
lv_obj_t *UITabStatus::keyboard = nullptr;
lv_obj_t *UITabStatus::active_textarea = nullptr;
char UITabStatus::original_value[32] = "";
lv_obj_t *UITabStatus::lbl_feed_value = nullptr;
lv_obj_t *UITabStatus::lbl_feed_override = nullptr;
lv_obj_t *UITabStatus::lbl_feed_units = nullptr;
lv_obj_t *UITabStatus::lbl_rapid_override = nullptr;
lv_obj_t *UITabStatus::lbl_spindle_value = nullptr;
lv_obj_t *UITabStatus::lbl_spindle_override = nullptr;
lv_obj_t *UITabStatus::lbl_spindle_units = nullptr;
lv_obj_t *UITabStatus::btn_modal_wcs = nullptr;
lv_obj_t *UITabStatus::lbl_modal_wcs_value = nullptr;
lv_obj_t *UITabStatus::lbl_modal_plane = nullptr;
lv_obj_t *UITabStatus::lbl_modal_dist = nullptr;
lv_obj_t *UITabStatus::lbl_modal_units = nullptr;
lv_obj_t *UITabStatus::lbl_modal_motion = nullptr;
lv_obj_t *UITabStatus::lbl_modal_feedrate = nullptr;
lv_obj_t *UITabStatus::lbl_modal_spindle = nullptr;
lv_obj_t *UITabStatus::lbl_modal_coolant = nullptr;
int UITabStatus::coolant_base_y = 0;
lv_obj_t *UITabStatus::lbl_modal_tool = nullptr;

// Cached values initialization (for delta checking)
float UITabStatus::last_wpos_x = -9999.0f;
float UITabStatus::last_wpos_y = -9999.0f;
float UITabStatus::last_wpos_z = -9999.0f;
float UITabStatus::last_wpos_a = -9999.0f;
float UITabStatus::last_mpos_x = -9999.0f;
float UITabStatus::last_mpos_y = -9999.0f;
float UITabStatus::last_mpos_z = -9999.0f;
float UITabStatus::last_mpos_a = -9999.0f;
float UITabStatus::last_feed_rate = -1.0f;
float UITabStatus::last_feed_override = -1.0f;
float UITabStatus::last_rapid_override = -1.0f;
float UITabStatus::last_spindle_speed = -1.0f;
float UITabStatus::last_spindle_override = -1.0f;
char UITabStatus::last_state[16] = "";
char UITabStatus::last_modal_wcs[8] = "";
char UITabStatus::last_modal_plane[8] = "";
char UITabStatus::last_modal_dist[8] = "";
char UITabStatus::last_modal_units[8] = "";
char UITabStatus::last_modal_motion[8] = "";
char UITabStatus::last_modal_feedrate[8] = "";
char UITabStatus::last_modal_spindle[8] = "";
char UITabStatus::last_modal_coolant[8] = "";
char UITabStatus::last_modal_tool[8] = "";

// WCS popup static members
lv_obj_t *UITabStatus::wcs_popup = nullptr;
lv_obj_t *UITabStatus::wcs_popup_content = nullptr;
lv_obj_t *UITabStatus::wcs_btn_set = nullptr;
lv_obj_t *UITabStatus::wcs_btn_cancel = nullptr;
lv_obj_t *UITabStatus::wcs_buttons[6] = {nullptr};  // Store button references
int UITabStatus::selected_wcs_index = -1;  // -1 = none selected
int UITabStatus::current_wcs_index = -1;  // -1 = none is current
char UITabStatus::wcs_offsets[10][64] = {{0}};  // G54-G59, G28, G30, G92, TLO

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const FONT_HEADER = &lv_font_montserrat_18;
static const lv_font_t *const FONT_BIG    = &lv_font_montserrat_40;
static const lv_font_t *const FONT_MODAL  = &lv_font_montserrat_24;
static const lv_font_t *const FONT_MSG    = &lv_font_montserrat_24;
static const lv_font_t *const FONT_BTN    = &lv_font_montserrat_22;
static constexpr int PAD_ALL              = 12;
static constexpr int LINE_W               = 996;
static constexpr int LINE_Y               = 74;
static constexpr int STATE_Y              = 22;
static constexpr int BTN_PAUSE_X          = 280;
static constexpr int BTN_PAUSE_W          = 210;
static constexpr int BTN_STOP_X           = 505;
static constexpr int BTN_STOP_W           = 210;
static constexpr int BTN_CANCEL_W         = 435;
static constexpr int BTN_CTRL_H           = 58;
static constexpr int BTN_CTRL_Y           = 6;
static constexpr int WCS_HDR_X            = 785;
static constexpr int WCS_BTN_X            = 850;
static constexpr int WCS_BTN_W            = 145;
static constexpr int WCS_BTN_H            = 58;
static constexpr int HDR_ROW_Y            = 86;
static constexpr int IND_SIZE             = 16;
static constexpr int IND_RADIUS           = 8;
static constexpr int AXIS_LBL_X           = 24;
static constexpr int WPOS_X               = 80;
static constexpr int MPOS_X               = 330;
static constexpr int POS_FIELD_W          = 230;
static constexpr int POS_FIELD_H          = 50;
static constexpr int POS_START_Y          = 116;
static constexpr int POS_ROW_STEP         = 56;
static constexpr int AXIS_LBL_Y_OFF       = 4;
static constexpr int IND_LIMIT_Y_OFF      = 18;
static constexpr int FEED_X               = 580;
static constexpr int FEED_OVR_X           = 705;
static constexpr int FEED_VAL_Y           = 116;
static constexpr int FEED_UNIT_Y          = 160;
static constexpr int RAPID_Y              = 190;
static constexpr int SPINDLE_HDR_Y        = 218;
static constexpr int SPINDLE_VAL_Y        = 244;
static constexpr int SPINDLE_UNIT_Y       = 288;
static constexpr int MODAL_LBL_X          = 785;
static constexpr int MODAL_VAL_X          = 925;
static constexpr int MODAL_START_Y        = 118;
static constexpr int MODAL_STEP_Y         = 41;
static constexpr int MSG_BOTTOM_Y         = 445;
static constexpr int MSG_WIDTH_FULL       = 765;
static constexpr int MSG_WIDTH_NARROW     = 560;
#else
// Layout constants for 800x480 display
static const lv_font_t *const FONT_HEADER = &lv_font_montserrat_16;
static const lv_font_t *const FONT_BIG    = &lv_font_montserrat_32;
static const lv_font_t *const FONT_MODAL  = &lv_font_montserrat_20;
static const lv_font_t *const FONT_MSG    = &lv_font_montserrat_20;
static const lv_font_t *const FONT_BTN    = &lv_font_montserrat_18;
static constexpr int PAD_ALL              = 10;
static constexpr int LINE_W               = 780;
static constexpr int LINE_Y               = 60;
static constexpr int STATE_Y              = 20;
static constexpr int BTN_PAUSE_X          = 230;
static constexpr int BTN_PAUSE_W          = 180;
static constexpr int BTN_STOP_X           = 420;
static constexpr int BTN_STOP_W           = 180;
static constexpr int BTN_CANCEL_W         = 370;
static constexpr int BTN_CTRL_H           = 50;
static constexpr int BTN_CTRL_Y           = 0;
static constexpr int WCS_HDR_X            = 615;
static constexpr int WCS_BTN_X            = 665;
static constexpr int WCS_BTN_W            = 115;
static constexpr int WCS_BTN_H            = 50;
static constexpr int HDR_ROW_Y            = 70;
static constexpr int IND_SIZE             = 14;
static constexpr int IND_RADIUS           = 7;
static constexpr int AXIS_LBL_X           = 22;
static constexpr int WPOS_X               = 70;
static constexpr int MPOS_X               = 260;
static constexpr int POS_FIELD_W          = 180;
static constexpr int POS_FIELD_H          = 40;
static constexpr int POS_START_Y          = 95;
static constexpr int POS_ROW_STEP         = 45;
static constexpr int AXIS_LBL_Y_OFF       = 1;
static constexpr int IND_LIMIT_Y_OFF      = 13;
static constexpr int FEED_X               = 455;
static constexpr int FEED_OVR_X           = 555;
static constexpr int FEED_VAL_Y           = 95;
static constexpr int FEED_UNIT_Y          = 129;
static constexpr int RAPID_Y              = 147;
static constexpr int SPINDLE_HDR_Y        = 164;
static constexpr int SPINDLE_VAL_Y        = 185;
static constexpr int SPINDLE_UNIT_Y       = 222;
static constexpr int MODAL_LBL_X          = 615;
static constexpr int MODAL_VAL_X          = 735;
static constexpr int MODAL_START_Y        = 99;
static constexpr int MODAL_STEP_Y         = 31;
static constexpr int MSG_BOTTOM_Y         = 340;
static constexpr int MSG_WIDTH_FULL       = 600;
static constexpr int MSG_WIDTH_NARROW     = 440;
#endif

void UITabStatus::create(lv_obj_t *tab) {
    lv_obj_set_style_pad_all(tab, PAD_ALL, 0);
    lv_obj_set_style_bg_color(tab, UITheme::BG_BLACK, LV_PART_MAIN);
    
    // MACHINE STATE - Industrial header
    lv_obj_t *state_label = lv_label_create(tab);
    lv_label_set_text(state_label, "STATE");
    lv_obj_set_style_text_font(state_label, FONT_HEADER, 0);
    lv_obj_set_style_text_color(state_label, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(state_label, 0, 0);

    lbl_state = lv_label_create(tab);
    lv_label_set_text(lbl_state, "OFFLINE");
    lv_obj_set_style_text_font(lbl_state, FONT_BIG, 0);
    lv_obj_set_style_text_color(lbl_state, UITheme::STATE_ALARM, 0);
    lv_obj_set_pos(lbl_state, 0, STATE_Y);

    // CONTROL BUTTONS - Appears in place of job progress (shown during job run or jog)
    btn_pause = lv_button_create(tab);
    lv_obj_set_size(btn_pause, BTN_PAUSE_W, BTN_CTRL_H);
    lv_obj_set_pos(btn_pause, BTN_PAUSE_X, BTN_CTRL_Y);
    lv_obj_set_style_bg_color(btn_pause, UITheme::STATE_HOLD, LV_PART_MAIN);
    lbl_pause = lv_label_create(btn_pause);
    lv_label_set_text(lbl_pause, LV_SYMBOL_PAUSE " Pause");
    lv_obj_set_style_text_font(lbl_pause, FONT_BTN, 0);
    lv_obj_center(lbl_pause);
    lv_obj_add_event_cb(btn_pause, onPauseResumeClicked, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_flag(btn_pause, LV_OBJ_FLAG_HIDDEN);
    
    btn_stop = lv_button_create(tab);
    lv_obj_set_size(btn_stop, BTN_STOP_W, BTN_CTRL_H);
    lv_obj_set_pos(btn_stop, BTN_STOP_X, BTN_CTRL_Y);
    lv_obj_set_style_bg_color(btn_stop, UITheme::BTN_ESTOP, LV_PART_MAIN);
    lv_obj_t *lbl_stop = lv_label_create(btn_stop);
    lv_label_set_text(lbl_stop, LV_SYMBOL_STOP " STOP");
    lv_obj_set_style_text_font(lbl_stop, FONT_BTN, 0);
    lv_obj_center(lbl_stop);
    lv_obj_add_event_cb(btn_stop, onStopClicked, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_flag(btn_stop, LV_OBJ_FLAG_HIDDEN);
    
    btn_cancel_jog = lv_button_create(tab);
    lv_obj_set_size(btn_cancel_jog, BTN_CANCEL_W, BTN_CTRL_H);
    lv_obj_set_pos(btn_cancel_jog, BTN_PAUSE_X, BTN_CTRL_Y);
    lv_obj_set_style_bg_color(btn_cancel_jog, UITheme::UI_WARNING, LV_PART_MAIN);
    lv_obj_t *lbl_cancel_jog = lv_label_create(btn_cancel_jog);
    lv_label_set_text(lbl_cancel_jog, LV_SYMBOL_STOP " Cancel Jog");
    lv_obj_set_style_text_font(lbl_cancel_jog, FONT_MODAL, 0);
    lv_obj_center(lbl_cancel_jog);
    lv_obj_add_event_cb(btn_cancel_jog, onCancelJogClicked, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_flag(btn_cancel_jog, LV_OBJ_FLAG_HIDDEN);

    // Separator line
    lv_obj_t *line1 = lv_obj_create(tab);
    lv_obj_set_size(line1, LINE_W, 2);
    lv_obj_set_pos(line1, 0, LINE_Y);
    lv_obj_set_style_bg_color(line1, UITheme::BG_BUTTON, 0);
    lv_obj_set_style_border_width(line1, 0, 0);

    // WCS BUTTON - Top right corner
    lv_obj_t *wcs_header = lv_label_create(tab);
    lv_label_set_text(wcs_header, "WCS");
    lv_obj_set_style_text_font(wcs_header, FONT_HEADER, 0);
    lv_obj_set_style_text_color(wcs_header, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(wcs_header, WCS_HDR_X, 0);
    
    btn_modal_wcs = lv_button_create(tab);
    lv_obj_set_size(btn_modal_wcs, WCS_BTN_W, WCS_BTN_H);
    lv_obj_set_pos(btn_modal_wcs, WCS_BTN_X, BTN_CTRL_Y);
    lv_obj_set_style_bg_color(btn_modal_wcs, UITheme::BG_BLACK, LV_PART_MAIN);
    
    lbl_modal_wcs_value = lv_label_create(btn_modal_wcs);
    lv_label_set_text(lbl_modal_wcs_value, "---");
    lv_obj_set_style_text_font(lbl_modal_wcs_value, FONT_BIG, 0);
    lv_obj_set_style_text_color(lbl_modal_wcs_value, UITheme::POS_MODAL, 0);
    lv_obj_center(lbl_modal_wcs_value);
    
    lv_obj_add_event_cb(btn_modal_wcs, onWCSButtonClicked, LV_EVENT_CLICKED, nullptr);

    // PRB label + probe indicator
    lv_obj_t *prb_label = lv_label_create(tab);
    lv_label_set_text(prb_label, "PRB");
    lv_obj_set_style_text_font(prb_label, FONT_HEADER, 0);
    lv_obj_set_style_text_color(prb_label, UITheme::ACCENT_SECONDARY, 0);
    lv_obj_set_pos(prb_label, AXIS_LBL_X, HDR_ROW_Y);

    ind_probe = lv_obj_create(tab);
    lv_obj_set_size(ind_probe, IND_SIZE, IND_SIZE);
    lv_obj_set_pos(ind_probe, 0, HDR_ROW_Y + 2);
    lv_obj_set_style_radius(ind_probe, IND_RADIUS, 0);
    lv_obj_set_style_bg_color(ind_probe, UITheme::BG_BUTTON, 0);
    lv_obj_set_style_border_width(ind_probe, 1, 0);
    lv_obj_set_style_border_color(ind_probe, UITheme::BORDER_MEDIUM, 0);
    lv_obj_clear_flag(ind_probe, LV_OBJ_FLAG_SCROLLABLE);

    // WORK POSITION - Left column
    lv_obj_t *wpos_header = lv_label_create(tab);
    lv_label_set_text(wpos_header, "WORK POSITION");
    lv_obj_set_style_text_font(wpos_header, FONT_HEADER, 0);
    lv_obj_set_style_text_color(wpos_header, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(wpos_header, WPOS_X, HDR_ROW_Y);

    // Helper lambda to style position textareas consistently
    auto createPosField = [&](int x, int y, lv_color_t color, const char *user_data) -> lv_obj_t* {
        lv_obj_t *ta = lv_textarea_create(tab);
        lv_textarea_set_text(ta, "----.---");
        lv_textarea_set_one_line(ta, true);
        lv_textarea_set_max_length(ta, 10);
        lv_obj_set_size(ta, POS_FIELD_W, POS_FIELD_H);
        lv_obj_set_pos(ta, x, y);
        lv_obj_clear_flag(ta, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_text_font(ta, FONT_BIG, 0);
        lv_obj_set_style_pad_top(ta, 2, 0);
        lv_obj_set_style_pad_bottom(ta, 0, 0);
        lv_obj_set_style_pad_left(ta, 4, 0);
        lv_obj_set_style_text_align(ta, LV_TEXT_ALIGN_LEFT, 0);
        lv_obj_set_style_text_color(ta, color, 0);
        lv_obj_set_style_bg_color(ta, UITheme::BG_BLACK, 0);
        lv_obj_set_style_border_width(ta, 2, 0);
        lv_obj_set_style_border_color(ta, UITheme::BG_BLACK, 0);
        lv_obj_set_style_border_width(ta, 2, LV_STATE_FOCUSED);
        lv_obj_set_style_border_color(ta, color, LV_STATE_FOCUSED);
        lv_obj_set_user_data(ta, (void*)user_data);
        lv_obj_add_event_cb(ta, position_field_event_handler, LV_EVENT_FOCUSED, NULL);
        lv_obj_add_event_cb(ta, position_field_event_handler, LV_EVENT_DEFOCUSED, NULL);
        return ta;
    };

    auto createLimitInd = [&](int y) -> lv_obj_t* {
        lv_obj_t *ind = lv_obj_create(tab);
        lv_obj_set_size(ind, IND_SIZE, IND_SIZE);
        lv_obj_set_pos(ind, 0, y + IND_LIMIT_Y_OFF);
        lv_obj_set_style_radius(ind, IND_RADIUS, 0);
        lv_obj_set_style_bg_color(ind, UITheme::BG_BUTTON, 0);
        lv_obj_set_style_border_width(ind, 1, 0);
        lv_obj_set_style_border_color(ind, UITheme::BORDER_MEDIUM, 0);
        lv_obj_clear_flag(ind, LV_OBJ_FLAG_SCROLLABLE);
        return ind;
    };

    // Row 0: X
    int row0_y = POS_START_Y;
    lv_obj_t *wpos_x_label = lv_label_create(tab);
    lv_label_set_text(wpos_x_label, "X");
    lv_obj_set_style_text_font(wpos_x_label, FONT_BIG, 0);
    lv_obj_set_style_text_color(wpos_x_label, UITheme::AXIS_X, 0);
    lv_obj_set_pos(wpos_x_label, AXIS_LBL_X, row0_y + AXIS_LBL_Y_OFF);
    ind_limit_x = createLimitInd(row0_y);
    lbl_wpos_x = createPosField(WPOS_X, row0_y, UITheme::AXIS_X, "WX");

    // Row 1: Y
    int row1_y = POS_START_Y + POS_ROW_STEP;
    lv_obj_t *wpos_y_label = lv_label_create(tab);
    lv_label_set_text(wpos_y_label, "Y");
    lv_obj_set_style_text_font(wpos_y_label, FONT_BIG, 0);
    lv_obj_set_style_text_color(wpos_y_label, UITheme::AXIS_Y, 0);
    lv_obj_set_pos(wpos_y_label, AXIS_LBL_X, row1_y + AXIS_LBL_Y_OFF);
    ind_limit_y = createLimitInd(row1_y);
    lbl_wpos_y = createPosField(WPOS_X, row1_y, UITheme::AXIS_Y, "WY");

    // Row 2: Z
    int row2_y = POS_START_Y + (POS_ROW_STEP * 2);
    lv_obj_t *wpos_z_label = lv_label_create(tab);
    lv_label_set_text(wpos_z_label, "Z");
    lv_obj_set_style_text_font(wpos_z_label, FONT_BIG, 0);
    lv_obj_set_style_text_color(wpos_z_label, UITheme::AXIS_Z, 0);
    lv_obj_set_pos(wpos_z_label, AXIS_LBL_X, row2_y + AXIS_LBL_Y_OFF);
    ind_limit_z = createLimitInd(row2_y);
    lbl_wpos_z = createPosField(WPOS_X, row2_y, UITheme::AXIS_Z, "WZ");

    // MACHINE POSITION - Center column
    lv_obj_t *mpos_header = lv_label_create(tab);
    lv_label_set_text(mpos_header, "MACHINE POSITION");
    lv_obj_set_style_text_font(mpos_header, FONT_HEADER, 0);
    lv_obj_set_style_text_color(mpos_header, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(mpos_header, MPOS_X, HDR_ROW_Y);

    lbl_mpos_x = createPosField(MPOS_X, row0_y, UITheme::AXIS_X, "MX");
    lbl_mpos_y = createPosField(MPOS_X, row1_y, UITheme::AXIS_Y, "MY");
    lbl_mpos_z = createPosField(MPOS_X, row2_y, UITheme::AXIS_Z, "MZ");

    // Row 3: A-AXIS POSITIONS (Conditional, only if A-axis enabled)
    lv_obj_t *wpos_a_label = nullptr;
    if (UICommon::isAAxisEnabled()) {
        int row3_y = POS_START_Y + (POS_ROW_STEP * 3);
        wpos_a_label = lv_label_create(tab);
        lv_label_set_text(wpos_a_label, "A");
        lv_obj_set_style_text_font(wpos_a_label, FONT_BIG, 0);
        lv_obj_set_style_text_color(wpos_a_label, UITheme::AXIS_A, 0);
        lv_obj_set_pos(wpos_a_label, AXIS_LBL_X, row3_y + AXIS_LBL_Y_OFF);
        ind_limit_a = createLimitInd(row3_y);
        lbl_wpos_a = createPosField(WPOS_X, row3_y, UITheme::AXIS_A, "WA");
        lbl_mpos_a = createPosField(MPOS_X, row3_y, UITheme::AXIS_A, "MA");
    }

    // REDUCED-AXIS MACHINES - hide disabled rows and shift remaining rows up
    struct AxisRow {
        bool enabled;
        lv_obj_t *objs[4];  // axis label, limit indicator, work pos, machine pos
    };
    AxisRow axis_rows[] = {
        {UICommon::isXAxisEnabled(), {wpos_x_label, ind_limit_x, lbl_wpos_x, lbl_mpos_x}},
        {UICommon::isYAxisEnabled(), {wpos_y_label, ind_limit_y, lbl_wpos_y, lbl_mpos_y}},
        {UICommon::isZAxisEnabled(), {wpos_z_label, ind_limit_z, lbl_wpos_z, lbl_mpos_z}},
        {UICommon::isAAxisEnabled(), {wpos_a_label, ind_limit_a, lbl_wpos_a, lbl_mpos_a}},
    };
    int visible_axis_rows = 0;
    for (int row = 0; row < 4; row++) {
        if (!axis_rows[row].enabled) {
            for (lv_obj_t *obj : axis_rows[row].objs) {
                if (obj) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
            }
            continue;
        }
        int shift = (visible_axis_rows - row) * POS_ROW_STEP;
        if (shift != 0) {
            for (lv_obj_t *obj : axis_rows[row].objs) {
                if (obj) lv_obj_set_y(obj, lv_obj_get_style_y(obj, LV_PART_MAIN) + shift);
            }
        }
        visible_axis_rows++;
    }

    // MODAL STATES - Right column
    lv_obj_t *modal_header = lv_label_create(tab);
    lv_label_set_text(modal_header, "MODAL");
    lv_obj_set_style_text_font(modal_header, FONT_HEADER, 0);
    lv_obj_set_style_text_color(modal_header, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(modal_header, MODAL_LBL_X, HDR_ROW_Y);

    int modalPosition = 0;
    auto addModalRow = [&](const char *title, lv_color_t val_color, lv_obj_t **out_lbl) {
        int y = MODAL_START_Y + (MODAL_STEP_Y * modalPosition);
        lv_obj_t *lbl = lv_label_create(tab);
        lv_label_set_text(lbl, title);
        lv_obj_set_style_text_font(lbl, FONT_MODAL, 0);
        lv_obj_set_style_text_color(lbl, UITheme::ACCENT_SECONDARY, 0);
        lv_obj_set_pos(lbl, MODAL_LBL_X, y);

        *out_lbl = lv_label_create(tab);
        lv_label_set_text(*out_lbl, "---");
        lv_obj_set_style_text_font(*out_lbl, FONT_MODAL, 0);
        lv_obj_set_style_text_color(*out_lbl, val_color, 0);
        lv_obj_set_pos(*out_lbl, MODAL_VAL_X, y);
        modalPosition++;
    };

    addModalRow("PLANE",   UITheme::UI_SECONDARY, &lbl_modal_plane);
    addModalRow("DIST",    UITheme::UI_SECONDARY, &lbl_modal_dist);
    addModalRow("UNITS",   UITheme::POS_WORK,     &lbl_modal_units);
    addModalRow("MOTION",  UITheme::UI_INFO,      &lbl_modal_motion);
    addModalRow("FEED",    UITheme::UI_INFO,      &lbl_modal_feedrate);
    addModalRow("SPINDLE", UITheme::UI_INFO,      &lbl_modal_spindle);
    coolant_base_y = MODAL_START_Y + (MODAL_STEP_Y * modalPosition);
    addModalRow("COOLANT", UITheme::UI_INFO,      &lbl_modal_coolant);
    addModalRow("TOOL",    UITheme::UI_WARNING,   &lbl_modal_tool);

    // FEED RATE & SPINDLE - Third column
    lv_obj_t *status_feed_header = lv_label_create(tab);
    lv_label_set_text(status_feed_header, "FEED RATE");
    lv_obj_set_style_text_font(status_feed_header, FONT_HEADER, 0);
    lv_obj_set_style_text_color(status_feed_header, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(status_feed_header, FEED_X, HDR_ROW_Y);

    lbl_feed_value = lv_label_create(tab);
    lv_label_set_text(lbl_feed_value, "---");
    lv_obj_set_style_text_font(lbl_feed_value, FONT_BIG, 0);
    lv_obj_set_style_text_color(lbl_feed_value, lv_color_white(), 0);
    lv_obj_set_pos(lbl_feed_value, FEED_X, FEED_VAL_Y);
    
    lbl_feed_override = lv_label_create(tab);
    lv_label_set_text(lbl_feed_override, "---%");
    lv_obj_set_style_text_font(lbl_feed_override, FONT_HEADER, 0);
    lv_obj_set_style_text_color(lbl_feed_override, UITheme::UI_INFO, 0);
    lv_obj_set_pos(lbl_feed_override, FEED_OVR_X, HDR_ROW_Y);
    
    lbl_feed_units = lv_label_create(tab);
    lv_label_set_text(lbl_feed_units, "mm/min");
    lv_obj_set_style_text_font(lbl_feed_units, FONT_HEADER, 0);
    lv_obj_set_style_text_color(lbl_feed_units, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(lbl_feed_units, FEED_X, FEED_UNIT_Y);

    // RAPID OVERRIDE
    lv_obj_t *status_rapid_label = lv_label_create(tab);
    lv_label_set_text(status_rapid_label, "RAPID");
    lv_obj_set_style_text_font(status_rapid_label, FONT_HEADER, 0);
    lv_obj_set_style_text_color(status_rapid_label, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(status_rapid_label, FEED_X, RAPID_Y);
    
    lbl_rapid_override = lv_label_create(tab);
    lv_label_set_text(lbl_rapid_override, "---%");
    lv_obj_set_style_text_font(lbl_rapid_override, FONT_HEADER, 0);
    lv_obj_set_style_text_color(lbl_rapid_override, UITheme::UI_INFO, 0);
    lv_obj_set_pos(lbl_rapid_override, FEED_OVR_X, RAPID_Y);

    // SPINDLE
    lv_obj_t *status_speed_header = lv_label_create(tab);
    lv_label_set_text(status_speed_header, "SPINDLE");
    lv_obj_set_style_text_font(status_speed_header, FONT_HEADER, 0);
    lv_obj_set_style_text_color(status_speed_header, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(status_speed_header, FEED_X, SPINDLE_HDR_Y);

    lbl_spindle_value = lv_label_create(tab);
    lv_label_set_text(lbl_spindle_value, "---");
    lv_obj_set_style_text_font(lbl_spindle_value, FONT_BIG, 0);
    lv_obj_set_style_text_color(lbl_spindle_value, lv_color_white(), 0);
    lv_obj_set_pos(lbl_spindle_value, FEED_X, SPINDLE_VAL_Y);
    
    lbl_spindle_override = lv_label_create(tab);
    lv_label_set_text(lbl_spindle_override, "---%");
    lv_obj_set_style_text_font(lbl_spindle_override, FONT_HEADER, 0);
    lv_obj_set_style_text_color(lbl_spindle_override, UITheme::UI_INFO, 0);
    lv_obj_set_pos(lbl_spindle_override, FEED_OVR_X, SPINDLE_HDR_Y);
    
    lbl_spindle_units = lv_label_create(tab);
    lv_label_set_text(lbl_spindle_units, "RPM");
    lv_obj_set_style_text_font(lbl_spindle_units, FONT_HEADER, 0);
    lv_obj_set_style_text_color(lbl_spindle_units, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(lbl_spindle_units, FEED_X, SPINDLE_UNIT_Y);

    // MESSAGE - Bottom section spanning columns 1-3
    bool four_axis_rows = visible_axis_rows >= 4;
#ifdef HARDWARE_WAVESHARE_P4_7B
    int message_label_y = four_axis_rows ? 344 : 316;
    int message_y = message_label_y + 26;
    int message_height = MSG_BOTTOM_Y - message_y;
    int message_width = visible_axis_rows < 3 ? MSG_WIDTH_NARROW : MSG_WIDTH_FULL;
#else
    int message_label_y = four_axis_rows ? 255 : POS_START_Y + visible_axis_rows * POS_ROW_STEP + 5;
    int message_y = four_axis_rows ? 280 : message_label_y + 25;
    int message_height = four_axis_rows ? 60 : MSG_BOTTOM_Y - message_y;
    int message_width = visible_axis_rows < 3 ? MSG_WIDTH_NARROW : MSG_WIDTH_FULL;
#endif

    lv_obj_t *message_header = lv_label_create(tab);
    lv_label_set_text(message_header, "MESSAGE");
    lv_obj_set_style_text_font(message_header, FONT_HEADER, 0);
    lv_obj_set_style_text_color(message_header, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(message_header, 0, message_label_y);

#ifndef HARDWARE_WAVESHARE_P4_7B
    if (four_axis_rows) {
        lv_obj_add_flag(message_header, LV_OBJ_FLAG_HIDDEN);
    }
#endif

    lbl_message = lv_label_create(tab);
    lv_label_set_text(lbl_message, "No messages.");
    lv_obj_set_size(lbl_message, message_width, message_height);
    lv_label_set_long_mode(lbl_message, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lbl_message, FONT_MSG, 0);
    lv_obj_set_style_text_color(lbl_message, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_style_bg_color(lbl_message, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_bg_opa(lbl_message, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(lbl_message, 1, 0);
    lv_obj_set_style_border_color(lbl_message, UITheme::BORDER_MEDIUM, 0);
    lv_obj_set_style_radius(lbl_message, 6, 0);
    lv_obj_set_style_pad_all(lbl_message, 8, 0);
    lv_obj_set_pos(lbl_message, 0, message_y);
}

void UITabStatus::updateMessage(const char *message) {
    if (lbl_message) {
        lv_label_set_text(lbl_message, message);
        
        if (strncmp(message, "ERROR", 5) == 0 || strstr(message, "error") != nullptr) {
            lv_obj_set_style_text_color(lbl_message, UITheme::STATE_ALARM, 0);
        } else if (strncmp(message, "WARN", 4) == 0 || strstr(message, "warning") != nullptr) {
            lv_obj_set_style_text_color(lbl_message, UITheme::UI_WARNING, 0);
        } else if (strncmp(message, "OK", 2) == 0 || strstr(message, "success") != nullptr) {
            lv_obj_set_style_text_color(lbl_message, UITheme::UI_SUCCESS, 0);
        } else {
            lv_obj_set_style_text_color(lbl_message, UITheme::UI_INFO, 0);
        }
    }
}

void UITabStatus::updateState(const char *state) {
    if (!lbl_state) return;
    
    if (strcmp(state, last_state) == 0) {
        return;
    }
    
    lv_label_set_text(lbl_state, state);
    strncpy(last_state, state, sizeof(last_state) - 1);
    last_state[sizeof(last_state) - 1] = '\0';
    
    if (strcmp(state, "IDLE") == 0) {
        lv_obj_set_style_text_color(lbl_state, UITheme::STATE_IDLE, 0);
    } else if (strcmp(state, "RUN") == 0 || strcmp(state, "JOG") == 0) {
        lv_obj_set_style_text_color(lbl_state, UITheme::STATE_RUN, 0);
    } else if (strcmp(state, "ALARM") == 0 || strcmp(state, "OFFLINE") == 0) {
        lv_obj_set_style_text_color(lbl_state, UITheme::STATE_ALARM, 0);
    } else {
        lv_obj_set_style_text_color(lbl_state, UITheme::UI_WARNING, 0);
    }
}

void UITabStatus::updateWorkPosition(float x, float y, float z, float a) {
    if (x == last_wpos_x && y == last_wpos_y && z == last_wpos_z && a == last_wpos_a) {
        return;
    }

    char buf[20];

    if (lbl_wpos_x && x != last_wpos_x) {
        if (x <= -9999.0f) {
            lv_textarea_set_text(lbl_wpos_x, "----.---");
        } else {
            snprintf(buf, sizeof(buf), "%.3f", x);
            lv_textarea_set_text(lbl_wpos_x, buf);
        }
        last_wpos_x = x;
    }

    if (lbl_wpos_y && y != last_wpos_y) {
        if (y <= -9999.0f) {
            lv_textarea_set_text(lbl_wpos_y, "----.---");
        } else {
            snprintf(buf, sizeof(buf), "%.3f", y);
            lv_textarea_set_text(lbl_wpos_y, buf);
        }
        last_wpos_y = y;
    }

    if (lbl_wpos_z && z != last_wpos_z) {
        if (z <= -9999.0f) {
            lv_textarea_set_text(lbl_wpos_z, "----.---");
        } else {
            snprintf(buf, sizeof(buf), "%.3f", z);
            lv_textarea_set_text(lbl_wpos_z, buf);
        }
        last_wpos_z = z;
    }

    if (lbl_wpos_a && a != last_wpos_a && a > -9999.0f) {
        if (a <= -9998.0f) {
            lv_textarea_set_text(lbl_wpos_a, "----.---");
        } else {
            snprintf(buf, sizeof(buf), "%.3f", a);
            lv_textarea_set_text(lbl_wpos_a, buf);
        }
        last_wpos_a = a;
    }
}

void UITabStatus::updateMachinePosition(float x, float y, float z, float a) {
    if (x == last_mpos_x && y == last_mpos_y && z == last_mpos_z && a == last_mpos_a) {
        return;
    }

    char buf[20];

    if (lbl_mpos_x && x != last_mpos_x) {
        if (x <= -9999.0f) {
            lv_textarea_set_text(lbl_mpos_x, "----.---");
        } else {
            snprintf(buf, sizeof(buf), "%.3f", x);
            lv_textarea_set_text(lbl_mpos_x, buf);
        }
        last_mpos_x = x;
    }

    if (lbl_mpos_y && y != last_mpos_y) {
        if (y <= -9999.0f) {
            lv_textarea_set_text(lbl_mpos_y, "----.---");
        } else {
            snprintf(buf, sizeof(buf), "%.3f", y);
            lv_textarea_set_text(lbl_mpos_y, buf);
        }
        last_mpos_y = y;
    }

    if (lbl_mpos_z && z != last_mpos_z) {
        if (z <= -9999.0f) {
            lv_textarea_set_text(lbl_mpos_z, "----.---");
        } else {
            snprintf(buf, sizeof(buf), "%.3f", z);
            lv_textarea_set_text(lbl_mpos_z, buf);
        }
        last_mpos_z = z;
    }

    if (lbl_mpos_a && a != last_mpos_a && a > -9999.0f) {
        if (a <= -9998.0f) {
            lv_textarea_set_text(lbl_mpos_a, "----.---");
        } else {
            snprintf(buf, sizeof(buf), "%.3f", a);
            lv_textarea_set_text(lbl_mpos_a, buf);
        }
        last_mpos_a = a;
    }
}

void UITabStatus::updateFeedRate(float rate, float override_pct) {
    if (rate == last_feed_rate && override_pct == last_feed_override) {
        return;
    }
    
    char buf[32];
    
    if (lbl_feed_value && rate != last_feed_rate) {
        if (rate <= -9999.0f) {
            lv_label_set_text(lbl_feed_value, "---");
        } else {
            snprintf(buf, sizeof(buf), "%.0f", rate);
            lv_label_set_text(lbl_feed_value, buf);
        }
        last_feed_rate = rate;
    }
    
    if (lbl_feed_override && override_pct != last_feed_override) {
        if (override_pct <= -9999.0f) {
            lv_label_set_text(lbl_feed_override, "---%");
        } else {
            snprintf(buf, sizeof(buf), "%.0f%%", override_pct);
            lv_label_set_text(lbl_feed_override, buf);
        }
        last_feed_override = override_pct;
    }
}

void UITabStatus::updateRapidOverride(float override_pct) {
    if (override_pct == last_rapid_override) {
        return;
    }
    
    if (lbl_rapid_override) {
        char buf[32];
        if (override_pct <= -9999.0f) {
            lv_label_set_text(lbl_rapid_override, "---%");
        } else {
            snprintf(buf, sizeof(buf), "%.0f%%", override_pct);
            lv_label_set_text(lbl_rapid_override, buf);
        }
        last_rapid_override = override_pct;
    }
}

void UITabStatus::updateSpindle(float speed, float override_pct) {
    if (speed == last_spindle_speed && override_pct == last_spindle_override) {
        return;
    }
    
    char buf[32];
    
    if (lbl_spindle_value && speed != last_spindle_speed) {
        if (speed <= -9999.0f) {
            lv_label_set_text(lbl_spindle_value, "---");
        } else {
            snprintf(buf, sizeof(buf), "%.0f", speed);
            lv_label_set_text(lbl_spindle_value, buf);
        }
        last_spindle_speed = speed;
    }
    
    if (lbl_spindle_override && override_pct != last_spindle_override) {
        if (override_pct <= -9999.0f) {
            lv_label_set_text(lbl_spindle_override, "---%");
        } else {
            snprintf(buf, sizeof(buf), "%.0f%%", override_pct);
            lv_label_set_text(lbl_spindle_override, buf);
        }
        last_spindle_override = override_pct;
    }
}

void UITabStatus::updateModalStates(const char *wcs, const char *plane, const char *dist, 
                                    const char *units, const char *motion, const char *feedrate,
                                    const char *spindle, const char *coolant, const char *tool) {
    if (lbl_modal_wcs_value && strcmp(wcs, last_modal_wcs) != 0) {
        lv_label_set_text(lbl_modal_wcs_value, wcs);
        strncpy(last_modal_wcs, wcs, sizeof(last_modal_wcs) - 1);
        last_modal_wcs[sizeof(last_modal_wcs) - 1] = '\0';
    }
    
    if (lbl_modal_plane && strcmp(plane, last_modal_plane) != 0) {
        lv_label_set_text(lbl_modal_plane, plane);
        strncpy(last_modal_plane, plane, sizeof(last_modal_plane) - 1);
        last_modal_plane[sizeof(last_modal_plane) - 1] = '\0';
    }
    
    if (lbl_modal_dist && strcmp(dist, last_modal_dist) != 0) {
        lv_label_set_text(lbl_modal_dist, dist);
        strncpy(last_modal_dist, dist, sizeof(last_modal_dist) - 1);
        last_modal_dist[sizeof(last_modal_dist) - 1] = '\0';
    }
    
    if (lbl_modal_units && strcmp(units, last_modal_units) != 0) {
        lv_label_set_text(lbl_modal_units, units);
        strncpy(last_modal_units, units, sizeof(last_modal_units) - 1);
        last_modal_units[sizeof(last_modal_units) - 1] = '\0';
    }
    
    if (lbl_modal_motion && strcmp(motion, last_modal_motion) != 0) {
        lv_label_set_text(lbl_modal_motion, motion);
        strncpy(last_modal_motion, motion, sizeof(last_modal_motion) - 1);
        last_modal_motion[sizeof(last_modal_motion) - 1] = '\0';
    }
    
    if (lbl_modal_feedrate && strcmp(feedrate, last_modal_feedrate) != 0) {
        lv_label_set_text(lbl_modal_feedrate, feedrate);
        strncpy(last_modal_feedrate, feedrate, sizeof(last_modal_feedrate) - 1);
        last_modal_feedrate[sizeof(last_modal_feedrate) - 1] = '\0';
    }
    
    if (lbl_modal_spindle && strcmp(spindle, last_modal_spindle) != 0) {
        lv_label_set_text(lbl_modal_spindle, spindle);
        strncpy(last_modal_spindle, spindle, sizeof(last_modal_spindle) - 1);
        last_modal_spindle[sizeof(last_modal_spindle) - 1] = '\0';
    }
    
    if (lbl_modal_coolant && strcmp(coolant, last_modal_coolant) != 0) {
        bool bothActive = (strcmp(coolant, "M7 M8") == 0);
        lv_label_set_text(lbl_modal_coolant, coolant);
#ifdef HARDWARE_WAVESHARE_P4_7B
        lv_obj_set_style_text_font(lbl_modal_coolant,
            bothActive ? &lv_font_montserrat_20 : FONT_MODAL, 0);
#else
        lv_obj_set_style_text_font(lbl_modal_coolant,
            bothActive ? &lv_font_montserrat_16 : FONT_MODAL, 0);
#endif
        lv_obj_set_y(lbl_modal_coolant, coolant_base_y + (bothActive ? 2 : 0));
        strncpy(last_modal_coolant, coolant, sizeof(last_modal_coolant) - 1);
        last_modal_coolant[sizeof(last_modal_coolant) - 1] = '\0';
    }
    
    if (lbl_modal_tool && strcmp(tool, last_modal_tool) != 0) {
        lv_label_set_text(lbl_modal_tool, tool);
        strncpy(last_modal_tool, tool, sizeof(last_modal_tool) - 1);
        last_modal_tool[sizeof(last_modal_tool) - 1] = '\0';
    }
}

void UITabStatus::updateControlButtons(int machine_state) {
    if (!btn_pause || !btn_stop || !btn_cancel_jog) return;
    
    if (machine_state == STATE_JOG) {
        lv_obj_clear_flag(btn_cancel_jog, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_pause, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_stop, LV_OBJ_FLAG_HIDDEN);
    } else if (machine_state == STATE_RUN) {
        lv_obj_clear_flag(btn_pause, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(btn_stop, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_cancel_jog, LV_OBJ_FLAG_HIDDEN);
        
        if (lbl_pause) {
            lv_obj_set_style_bg_color(btn_pause, UITheme::STATE_HOLD, LV_PART_MAIN);
            lv_label_set_text(lbl_pause, LV_SYMBOL_PAUSE " Pause");
        }
    } else if (machine_state == STATE_HOLD || machine_state == STATE_DOOR) {
        lv_obj_clear_flag(btn_pause, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(btn_stop, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_cancel_jog, LV_OBJ_FLAG_HIDDEN);
        
        if (lbl_pause) {
            lv_obj_set_style_bg_color(btn_pause, UITheme::BTN_PLAY, LV_PART_MAIN);
            lv_label_set_text(lbl_pause, LV_SYMBOL_PLAY " Resume");
        }
    } else {
        lv_obj_add_flag(btn_pause, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_stop, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(btn_cancel_jog, LV_OBJ_FLAG_HIDDEN);
    }
}

void UITabStatus::updateLimitSwitches(bool x, bool y, bool z, bool a) {
    uint32_t now = millis();

    if (x) last_limit_trigger_x_ms = now;
    if (y) last_limit_trigger_y_ms = now;
    if (z) last_limit_trigger_z_ms = now;
    if (a) last_limit_trigger_a_ms = now;

    bool vis_x = x || (now - last_limit_trigger_x_ms < LIMIT_SWITCH_HOLD_MS);
    bool vis_y = y || (now - last_limit_trigger_y_ms < LIMIT_SWITCH_HOLD_MS);
    bool vis_z = z || (now - last_limit_trigger_z_ms < LIMIT_SWITCH_HOLD_MS);
    bool vis_a = a || (now - last_limit_trigger_a_ms < LIMIT_SWITCH_HOLD_MS);

    auto setIndicator = [](lv_obj_t *ind, bool triggered) {
        if (!ind) return;
        lv_obj_set_style_bg_color(ind, triggered ? UITheme::BTN_PLAY : UITheme::BG_BUTTON, 0);
    };
    setIndicator(ind_limit_x, vis_x);
    setIndicator(ind_limit_y, vis_y);
    setIndicator(ind_limit_z, vis_z);
    setIndicator(ind_limit_a, vis_a);
}

void UITabStatus::updateProbe(bool triggered) {
    if (!ind_probe) return;
    lv_obj_set_style_bg_color(ind_probe, triggered ? UITheme::BTN_PLAY : UITheme::BG_BUTTON, 0);
}

void UITabStatus::onPauseResumeClicked(lv_event_t *e) {
    if (!FluidNCClient::isConnected()) return;
    
    FluidNCStatus status = FluidNCClient::getStatus();
    
    if (status.state == STATE_HOLD || status.state == STATE_DOOR) {
        Serial.println("[Status Tab] Sending Resume command (~)");
        FluidNCClient::sendCommand("~");
    } else {
        Serial.println("[Status Tab] Sending Pause command (!)");
        FluidNCClient::sendCommand("!");
    }
}

void UITabStatus::onStopClicked(lv_event_t *e) {
    if (!FluidNCClient::isConnected()) return;
    
    Serial.println("[Status Tab] STOP - Sending Door Hold (0x84)");
    char door_hold_cmd[2] = {0x84, 0x00};
    FluidNCClient::sendCommand(door_hold_cmd);
}

void UITabStatus::onCancelJogClicked(lv_event_t *e) {
    if (!FluidNCClient::isConnected()) return;
    
    Serial.println("[Status Tab] Cancelling jog (0x85)");
    char cancel_cmd[2] = {0x85, 0x00};
    FluidNCClient::sendCommand(cancel_cmd);
}

// Event handler for position field focus (show keyboard)
void UITabStatus::position_field_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *textarea = (lv_obj_t*)lv_event_get_target(e);
    
    if (code == LV_EVENT_FOCUSED) {
        const FluidNCStatus& status = FluidNCClient::getStatus();
        if (!status.isIdle()) {
            lv_obj_clear_state(textarea, LV_STATE_FOCUSED);
            return;
        }
        
        active_textarea = textarea;
        
        strncpy(original_value, lv_textarea_get_text(textarea), sizeof(original_value) - 1);
        original_value[sizeof(original_value) - 1] = '\0';
        
        if (!keyboard) {
            keyboard = lv_obj_create(lv_scr_act());
#ifdef HARDWARE_WAVESHARE_P4_7B
            lv_obj_set_size(keyboard, 380, 410);
            lv_obj_set_pos(keyboard, 620, 90);
            int btn_width = 114;
            int btn_height = 58;
            int gap = 7;
#else
            lv_obj_set_size(keyboard, 325, 340);
            lv_obj_set_pos(keyboard, 465, 70);
            int btn_width = 97;
            int btn_height = 48;
            int gap = 5;
#endif
            lv_obj_set_style_bg_color(keyboard, UITheme::BG_DARK, 0);
            lv_obj_set_style_border_color(keyboard, UITheme::BORDER_MEDIUM, 0);
            lv_obj_set_style_border_width(keyboard, 2, 0);
            lv_obj_set_style_pad_all(keyboard, 10, 0);
            lv_obj_clear_flag(keyboard, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_clear_flag(keyboard, LV_OBJ_FLAG_CLICK_FOCUSABLE);
            
            const char* num_labels[] = {"7", "8", "9", "4", "5", "6", "1", "2", "3", ".", "0", "-"};
            
            for (int i = 0; i < 12; i++) {
                int row = i / 3;
                int col = i % 3;
                
                lv_obj_t *btn = lv_button_create(keyboard);
                lv_obj_set_size(btn, btn_width, btn_height);
                lv_obj_set_pos(btn, col * (btn_width + gap), row * (btn_height + gap));
                lv_obj_set_style_bg_color(btn, UITheme::BG_MEDIUM, 0);
                lv_obj_clear_flag(btn, LV_OBJ_FLAG_CLICK_FOCUSABLE);
                
                lv_obj_t *label = lv_label_create(btn);
                lv_label_set_text(label, num_labels[i]);
                lv_obj_set_style_text_font(label, &lv_font_montserrat_24, 0);
                lv_obj_center(label);
                
                lv_obj_set_user_data(btn, (void*)num_labels[i]);
                lv_obj_add_event_cb(btn, [](lv_event_t *e) {
                    if (lv_event_get_code(e) == LV_EVENT_CLICKED && active_textarea) {
                        lv_obj_t *target = (lv_obj_t*)lv_event_get_target(e);
                        const char* ch = (const char*)lv_obj_get_user_data(target);
                        lv_textarea_add_text(active_textarea, ch);
                    }
                }, LV_EVENT_CLICKED, NULL);
            }
            
            lv_obj_t *btn_clear = lv_button_create(keyboard);
            lv_obj_set_size(btn_clear, (btn_width * 2) + gap, btn_height);
            lv_obj_set_pos(btn_clear, 0, (btn_height * 4) + (gap * 4));
            lv_obj_set_style_bg_color(btn_clear, lv_color_hex(0xFF6600), 0);
            lv_obj_clear_flag(btn_clear, LV_OBJ_FLAG_CLICK_FOCUSABLE);
            
            lv_obj_t *lbl_clear = lv_label_create(btn_clear);
            lv_label_set_text(lbl_clear, "CLEAR");
            lv_obj_set_style_text_font(lbl_clear, FONT_BTN, 0);
            lv_obj_center(lbl_clear);
            
            lv_obj_add_event_cb(btn_clear, [](lv_event_t *e) {
                if (lv_event_get_code(e) == LV_EVENT_CLICKED && active_textarea) {
                    lv_textarea_set_text(active_textarea, "");
                }
            }, LV_EVENT_CLICKED, NULL);
            
            lv_obj_t *btn_back = lv_button_create(keyboard);
            lv_obj_set_size(btn_back, btn_width, btn_height);
            lv_obj_set_pos(btn_back, (btn_width * 2) + (gap * 2), (btn_height * 4) + (gap * 4));
            lv_obj_set_style_bg_color(btn_back, UITheme::BG_MEDIUM, 0);
            lv_obj_clear_flag(btn_back, LV_OBJ_FLAG_CLICK_FOCUSABLE);
            
            lv_obj_t *lbl_back = lv_label_create(btn_back);
            lv_label_set_text(lbl_back, LV_SYMBOL_BACKSPACE);
            lv_obj_set_style_text_font(lbl_back, &lv_font_montserrat_24, 0);
            lv_obj_center(lbl_back);
            
            lv_obj_add_event_cb(btn_back, [](lv_event_t *e) {
                if (lv_event_get_code(e) == LV_EVENT_CLICKED && active_textarea) {
                    lv_textarea_delete_char(active_textarea);
                }
            }, LV_EVENT_CLICKED, NULL);
            
            lv_obj_t *btn_ok = lv_button_create(keyboard);
            lv_obj_set_size(btn_ok, (((btn_width * 3) + (gap * 2)) / 2) - 3, btn_height);
            lv_obj_set_pos(btn_ok, 0, (btn_height * 5) + (gap * 5));
            lv_obj_set_style_bg_color(btn_ok, UITheme::BTN_PLAY, 0);
            lv_obj_clear_flag(btn_ok, LV_OBJ_FLAG_CLICK_FOCUSABLE);
            
            lv_obj_t *lbl_ok = lv_label_create(btn_ok);
            lv_label_set_text(lbl_ok, "OK");
            lv_obj_set_style_text_font(lbl_ok, FONT_BTN, 0);
            lv_obj_center(lbl_ok);
            
            lv_obj_add_event_cb(btn_ok, keyboard_event_handler, LV_EVENT_CLICKED, NULL);
            lv_obj_set_user_data(btn_ok, (void*)"ok");
            
            lv_obj_t *btn_cancel = lv_button_create(keyboard);
            lv_obj_set_size(btn_cancel, (((btn_width * 3) + (gap * 2)) / 2) - 3, btn_height);
            lv_obj_set_pos(btn_cancel, (((btn_width * 3) + (gap * 2)) / 2) + 3, (btn_height * 5) + (gap * 5));
            lv_obj_set_style_bg_color(btn_cancel, lv_color_hex(0x555555), 0);
            lv_obj_clear_flag(btn_cancel, LV_OBJ_FLAG_CLICK_FOCUSABLE);
            
            lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
            lv_label_set_text(lbl_cancel, "CANCEL");
            lv_obj_set_style_text_font(lbl_cancel, FONT_BTN, 0);
            lv_obj_center(lbl_cancel);
            
            lv_obj_add_event_cb(btn_cancel, keyboard_event_handler, LV_EVENT_CLICKED, NULL);
            lv_obj_set_user_data(btn_cancel, (void*)"cancel");
        }
        
        lv_obj_clear_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
        
        Serial.printf("Position field focused: %s\n", (const char*)lv_obj_get_user_data(textarea));
    }
    
    if (code == LV_EVENT_DEFOCUSED) {
        if (keyboard && !lv_obj_has_flag(keyboard, LV_OBJ_FLAG_HIDDEN)) {
            bool switching_fields = (lv_obj_has_state(lbl_wpos_x, LV_STATE_FOCUSED) ||
                                    lv_obj_has_state(lbl_wpos_y, LV_STATE_FOCUSED) ||
                                    lv_obj_has_state(lbl_wpos_z, LV_STATE_FOCUSED) ||
                                    (lbl_wpos_a && lv_obj_has_state(lbl_wpos_a, LV_STATE_FOCUSED)) ||
                                    lv_obj_has_state(lbl_mpos_x, LV_STATE_FOCUSED) ||
                                    lv_obj_has_state(lbl_mpos_y, LV_STATE_FOCUSED) ||
                                    lv_obj_has_state(lbl_mpos_z, LV_STATE_FOCUSED) ||
                                    (lbl_mpos_a && lv_obj_has_state(lbl_mpos_a, LV_STATE_FOCUSED)));
            
            if (!switching_fields) {
                if (active_textarea) {
                    lv_textarea_set_text(active_textarea, original_value);
                }
                lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
                active_textarea = nullptr;
                Serial.println("Keyboard closed by defocus");
            }
        }
    }
}

// Show validation error dialog
void UITabStatus::showValidationError(const char* message) {
    lv_obj_t *dialog = lv_obj_create(lv_screen_active());
    lv_obj_set_size(dialog, 400, 200);
    lv_obj_center(dialog);
    lv_obj_set_style_bg_color(dialog, UITheme::BG_DARK, 0);
    lv_obj_set_style_border_color(dialog, UITheme::STATE_ALARM, 0);
    lv_obj_set_style_border_width(dialog, 3, 0);
    
    lv_obj_t *title = lv_label_create(dialog);
    lv_label_set_text(title, "VALIDATION ERROR");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(title, UITheme::STATE_ALARM, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    lv_obj_t *msg = lv_label_create(dialog);
    lv_label_set_text(msg, message);
    lv_obj_set_style_text_font(msg, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(msg, UITheme::TEXT_LIGHT, 0);
    lv_obj_align(msg, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *btn = lv_btn_create(dialog);
    lv_obj_set_size(btn, 120, 50);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(btn, UITheme::BTN_CONNECT, 0);
    
    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "OK");
    lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_18, 0);
    lv_obj_center(btn_label);
    
    lv_obj_add_event_cb(btn, [](lv_event_t *e) {
        lv_obj_t *dialog = (lv_obj_t*)lv_event_get_user_data(e);
        lv_obj_delete(dialog);
    }, LV_EVENT_CLICKED, dialog);
}

// Event handler for keyboard ready/cancel
void UITabStatus::keyboard_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *btn = (lv_obj_t*)lv_event_get_target(e);
    
    if (code == LV_EVENT_CLICKED) {
        const char* action = (const char*)lv_obj_get_user_data(btn);
        
        if (strcmp(action, "ok") == 0) {
            if (active_textarea) {
                const char *axis_id = (const char*)lv_obj_get_user_data(active_textarea);
                const char *value_str = lv_textarea_get_text(active_textarea);
                
                char *endptr;
                float value = strtof(value_str, &endptr);
                if (endptr == value_str || *endptr != '\0') {
                    showValidationError("Invalid number entered");
                    return;
                }
                
                char axis = axis_id[1];
                char command[64];

                int feed_rate;
                if (axis == 'Z') {
                    feed_rate = UITabSettingsJog::getDefaultZFeed();
                } else if (axis == 'A') {
                    feed_rate = UITabSettingsJog::getDefaultAFeed();
                } else {
                    feed_rate = UITabSettingsJog::getDefaultXYFeed();
                }
                
                if (axis_id[0] == 'W') {
                    snprintf(command, sizeof(command), "$J=%c%.3f F%d\n", axis, value, feed_rate);
                    Serial.printf("Jogging to work position: %s", command);
                } else if (axis_id[0] == 'M') {
                    snprintf(command, sizeof(command), "$J=G53 %c%.3f F%d\n", axis, value, feed_rate);
                    Serial.printf("Jogging to machine position: %s", command);
                }
                
                FluidNCClient::sendCommand(command);
            }
            
            if (keyboard) {
                lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
            }
            active_textarea = nullptr;
            
        } else if (strcmp(action, "cancel") == 0) {
            if (active_textarea) {
                lv_textarea_set_text(active_textarea, original_value);
                FluidNCClient::sendCommand("?");
                Serial.println("Position edit cancelled, restored original value and requested status update");
            }
            
            if (keyboard) {
                lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
            }
            active_textarea = nullptr;
        }
    }
}

// WCS Button Click Handler
void UITabStatus::onWCSButtonClicked(lv_event_t *e) {
    Serial.println("WCS button clicked, requesting coordinate offsets");
    
    FluidNCClient::setMessageCallback([](const char* message) {
        parseWCSOffsetsResponse(message);
    });
    
    FluidNCClient::sendCommand("$#\n");
}

// Parse WCS offsets response from $# command
void UITabStatus::parseWCSOffsetsResponse(const char* response) {
    const char* wcs_names[] = {"G54", "G55", "G56", "G57", "G58", "G59", "G28", "G30", "G92", "TLO"};
    
    if (response[0] != '[') return;
    
    for (int i = 0; i < 10; i++) {
        char search[8];
        snprintf(search, sizeof(search), "[%s:", wcs_names[i]);
        
        if (strncmp(response, search, strlen(search)) == 0) {
            const char* start = response + strlen(search);
            const char* end = strchr(start, ']');
            
            if (end) {
                int len = end - start;
                if (len < 64) {
                    strncpy(wcs_offsets[i], start, len);
                    wcs_offsets[i][len] = '\0';
                    Serial.printf("Parsed %s: %s\n", wcs_names[i], wcs_offsets[i]);
                    
                    if (i == 5) {
                        Serial.println("G59 parsed, showing WCS popup");
                        showWCSPopup();
                    }
                }
            }
            break;
        }
    }
}

// Show WCS Selection Popup
void UITabStatus::showWCSPopup() {
    if (wcs_popup) {
        lv_obj_del(wcs_popup);
    }
    
    wcs_popup = lv_obj_create(lv_screen_active());
#ifdef HARDWARE_WAVESHARE_P4_7B
    lv_obj_set_size(wcs_popup, 1024, 600);
#else
    lv_obj_set_size(wcs_popup, 800, 480);
#endif
    lv_obj_set_pos(wcs_popup, 0, 0);
    lv_obj_set_style_bg_color(wcs_popup, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(wcs_popup, LV_OPA_70, 0);
    lv_obj_set_style_border_width(wcs_popup, 0, 0);
    lv_obj_clear_flag(wcs_popup, LV_OBJ_FLAG_SCROLLABLE);
    
    wcs_popup_content = lv_obj_create(wcs_popup);
    lv_obj_set_size(wcs_popup_content, 700, 400);
    lv_obj_center(wcs_popup_content);
    lv_obj_set_style_bg_color(wcs_popup_content, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_color(wcs_popup_content, UITheme::ACCENT_SECONDARY, 0);
    lv_obj_set_style_border_width(wcs_popup_content, 3, 0);
    lv_obj_set_style_pad_all(wcs_popup_content, 15, 0);
    lv_obj_clear_flag(wcs_popup_content, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t *title = lv_label_create(wcs_popup_content);
    lv_label_set_text(title, "SELECT WORK COORDINATE SYSTEM");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(title, 0, 0);
    
    const char* wcs_names[] = {"G54", "G55", "G56", "G57", "G58", "G59"};
    current_wcs_index = -1;
    
    char wcs_custom_names[6][32] = {{0}};
    bool wcs_locked[6] = {false};
    
    int machine_index = MachineConfigManager::getSelectedMachineIndex();
    if (machine_index >= 0) {
        WCSConfig::loadWCSConfig(machine_index, wcs_custom_names, wcs_locked);
    }
    
    for (int i = 0; i < 6; i++) {
        int col = i / 3;
        int row = i % 3;
        int x = col * 335;
        int y = 40 + (row * 85);
        
        lv_obj_t *btn = lv_button_create(wcs_popup_content);
        lv_obj_set_size(btn, 325, 75);
        lv_obj_set_pos(btn, x, y);
        lv_obj_set_style_bg_color(btn, UITheme::BG_BUTTON, LV_PART_MAIN);
        lv_obj_set_style_pad_all(btn, 8, LV_PART_MAIN);
        
        lv_obj_set_style_border_width(btn, 2, LV_PART_MAIN);
        lv_obj_set_style_border_color(btn, UITheme::BG_BUTTON, LV_PART_MAIN);
        
        bool is_current = (strcmp(wcs_names[i], lv_label_get_text(lbl_modal_wcs_value)) == 0);
        if (is_current) {
            current_wcs_index = i;
            lv_obj_set_style_border_color(btn, UITheme::ACCENT_SECONDARY, LV_PART_MAIN);
        }
        
        lv_obj_t *lbl_wcs_code = lv_label_create(btn);
        lv_label_set_text(lbl_wcs_code, wcs_names[i]);
        lv_obj_set_style_text_font(lbl_wcs_code, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(lbl_wcs_code, UITheme::POS_MODAL, 0);
        lv_obj_align(lbl_wcs_code, LV_ALIGN_TOP_LEFT, 0, 0);
        
        if (wcs_custom_names[i][0] != '\0') {
            lv_obj_t *lbl_custom = lv_label_create(btn);
            lv_label_set_text(lbl_custom, wcs_custom_names[i]);
            lv_obj_set_style_text_font(lbl_custom, &lv_font_montserrat_20, 0);
            lv_obj_set_style_text_color(lbl_custom, UITheme::POS_WORK, 0);
            lv_label_set_long_mode(lbl_custom, LV_LABEL_LONG_DOT);
            lv_obj_set_width(lbl_custom, wcs_locked[i] ? 215 : 245);
            lv_obj_align(lbl_custom, LV_ALIGN_TOP_LEFT, 70, 3);
        }
        
        if (wcs_locked[i]) {
            lv_obj_t *lbl_lock = lv_label_create(btn);
            lv_label_set_text(lbl_lock, FA_ICON_LOCK);
            lv_obj_set_style_text_font(lbl_lock, &fontawesome_icons_20, 0);
            lv_obj_set_style_text_color(lbl_lock, UITheme::ACCENT_SECONDARY, 0);
            lv_obj_align(lbl_lock, LV_ALIGN_BOTTOM_RIGHT, 0, -18);
        }
        
        lv_obj_t *lbl_coords = lv_label_create(btn);
        char text[120];
        char* coords = wcs_offsets[i];
        
        float x_val = 0, y_val = 0, z_val = 0;
        sscanf(coords, "%f,%f,%f", &x_val, &y_val, &z_val);
        
        uint32_t x_color = lv_color_to_u32(UITheme::AXIS_X);
        uint32_t y_color = lv_color_to_u32(UITheme::AXIS_Y);
        uint32_t z_color = lv_color_to_u32(UITheme::AXIS_Z);
        
        snprintf(text, sizeof(text), 
                 "#%06X X: %.3f#  #%06X Y: %.3f#  #%06X Z: %.3f#",
                 x_color & 0xFFFFFF, x_val,
                 y_color & 0xFFFFFF, y_val,
                 z_color & 0xFFFFFF, z_val);
        
        lv_label_set_text(lbl_coords, text);
        lv_obj_set_style_text_font(lbl_coords, &lv_font_montserrat_16, 0);
        lv_label_set_recolor(lbl_coords, true);
        lv_obj_align(lbl_coords, LV_ALIGN_BOTTOM_LEFT, 0, 0);
        
        wcs_buttons[i] = btn;
        lv_obj_set_user_data(btn, (void*)(intptr_t)i);
        lv_obj_add_event_cb(btn, onWCSSelected, LV_EVENT_CLICKED, nullptr);
    }
    
    wcs_btn_set = lv_button_create(wcs_popup_content);
    lv_obj_set_size(wcs_btn_set, 150, 50);
    lv_obj_set_pos(wcs_btn_set, 175, 305);
    lv_obj_set_style_bg_color(wcs_btn_set, UITheme::BTN_PLAY, LV_PART_MAIN);
    lv_obj_add_flag(wcs_btn_set, LV_OBJ_FLAG_HIDDEN);
    
    lv_obj_t *lbl_set = lv_label_create(wcs_btn_set);
    lv_label_set_text(lbl_set, "Set");
    lv_obj_set_style_text_font(lbl_set, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_set);
    
    lv_obj_add_event_cb(wcs_btn_set, onWCSSetClicked, LV_EVENT_CLICKED, nullptr);
    
    wcs_btn_cancel = lv_button_create(wcs_popup_content);
    lv_obj_set_size(wcs_btn_cancel, 150, 50);
    lv_obj_set_pos(wcs_btn_cancel, 375, 305);
    lv_obj_set_style_bg_color(wcs_btn_cancel, UITheme::BG_BUTTON, LV_PART_MAIN);
    
    lv_obj_t *lbl_cancel = lv_label_create(wcs_btn_cancel);
    lv_label_set_text(lbl_cancel, "Cancel");
    lv_obj_set_style_text_font(lbl_cancel, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_cancel);
    
    lv_obj_add_event_cb(wcs_btn_cancel, onWCSCancelClicked, LV_EVENT_CLICKED, nullptr);
    
    selected_wcs_index = -1;
}

// Hide WCS Popup
void UITabStatus::hideWCSPopup() {
    if (wcs_popup) {
        lv_obj_del(wcs_popup);
        wcs_popup = nullptr;
        wcs_popup_content = nullptr;
        wcs_btn_set = nullptr;
        wcs_btn_cancel = nullptr;
        for (int i = 0; i < 6; i++) {
            wcs_buttons[i] = nullptr;
        }
        selected_wcs_index = -1;
        current_wcs_index = -1;
    }
    
    FluidNCClient::clearMessageCallback();
}

void UITabStatus::onWCSSelected(lv_event_t *e) {
    lv_obj_t *btn = (lv_obj_t*)lv_event_get_target(e);
    int index = (int)(intptr_t)lv_obj_get_user_data(btn);
    
    Serial.printf("WCS button clicked: index %d\n", index);
    
    if (selected_wcs_index >= 0 && selected_wcs_index < 6) {
        if (selected_wcs_index == current_wcs_index) {
            lv_obj_set_style_border_color(wcs_buttons[selected_wcs_index], UITheme::ACCENT_SECONDARY, LV_PART_MAIN);
            lv_obj_set_style_border_width(wcs_buttons[selected_wcs_index], 2, LV_PART_MAIN);
        } else {
            lv_obj_set_style_border_color(wcs_buttons[selected_wcs_index], UITheme::BG_BUTTON, LV_PART_MAIN);
            lv_obj_set_style_border_width(wcs_buttons[selected_wcs_index], 2, LV_PART_MAIN);
        }
    }
    
    selected_wcs_index = index;
    lv_obj_set_style_border_color(btn, UITheme::ACCENT_PRIMARY, LV_PART_MAIN);
    lv_obj_set_style_border_width(btn, 3, LV_PART_MAIN);
    
    if (wcs_btn_set) {
        lv_obj_clear_flag(wcs_btn_set, LV_OBJ_FLAG_HIDDEN);
    }
}

void UITabStatus::onWCSSetClicked(lv_event_t *e) {
    if (selected_wcs_index < 0 || selected_wcs_index >= 6) {
        Serial.println("No WCS selected");
        return;
    }
    
    const char* wcs_names[] = {"G54", "G55", "G56", "G57", "G58", "G59"};
    const char* wcs = wcs_names[selected_wcs_index];
    
    Serial.printf("Setting WCS to: %s\n", wcs);
    
    char command[8];
    snprintf(command, sizeof(command), "%s\n", wcs);
    FluidNCClient::sendCommand(command);
    
    hideWCSPopup();
}

void UITabStatus::onWCSCancelClicked(lv_event_t *e) {
    hideWCSPopup();
}