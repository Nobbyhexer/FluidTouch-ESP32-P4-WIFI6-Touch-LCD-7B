#include "ui/tabs/settings/ui_tab_settings_wcs.h"
#include "ui/ui_theme.h"
#include "ui/wcs_config.h"
#include "ui/machine_config.h"
#include "ui/fonts/fontawesome_icons_20.h"
#include "config.h"
#include <Arduino.h>

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const WCS_FONT_TITLE  = &lv_font_montserrat_22;
static const lv_font_t *const WCS_FONT_LABEL  = &lv_font_montserrat_24;
static const lv_font_t *const WCS_FONT_INPUT  = &lv_font_montserrat_20;
static const lv_font_t *const WCS_FONT_BTN    = &lv_font_montserrat_20;
static const lv_font_t *const WCS_FONT_STATUS = &lv_font_montserrat_18;
static const lv_font_t *const WCS_FONT_KB     = &lv_font_montserrat_24;

static constexpr int WCS_TITLE_X       = 24;
static constexpr int WCS_TITLE_Y       = 16;
static constexpr int WCS_LEFT_X        = 24;
static constexpr int WCS_RIGHT_X       = 425;
static constexpr int WCS_Y_START       = 68;
static constexpr int WCS_FIELD_H       = 54;
static constexpr int WCS_ROW_STEP      = 72;
static constexpr int WCS_LBL_Y_OFF     = 14;
static constexpr int WCS_INPUT_X_OFF   = 62;
static constexpr int WCS_NAME_W        = 245;
static constexpr int WCS_LOCK_X_OFF    = 317;

static constexpr int WCS_BTN_W         = 220;
static constexpr int WCS_BTN_H         = 58;
static constexpr int WCS_BTN_Y         = 355;
static constexpr int WCS_BTN_RESET_X   = 264;
static constexpr int WCS_STATUS_Y      = 422;

static constexpr int WCS_KB_H          = 260;
static constexpr int WCS_KB_PAD_B      = 280;
#else
// Layout constants for 800x480 display
static const lv_font_t *const WCS_FONT_TITLE  = &lv_font_montserrat_18;
static const lv_font_t *const WCS_FONT_LABEL  = &lv_font_montserrat_20;
static const lv_font_t *const WCS_FONT_INPUT  = &lv_font_montserrat_18;
static const lv_font_t *const WCS_FONT_BTN    = &lv_font_montserrat_16;
static const lv_font_t *const WCS_FONT_STATUS = &lv_font_montserrat_14;
static const lv_font_t *const WCS_FONT_KB     = &lv_font_montserrat_20;

static constexpr int WCS_TITLE_X       = 20;
static constexpr int WCS_TITLE_Y       = 20;
static constexpr int WCS_LEFT_X        = 20;
static constexpr int WCS_RIGHT_X       = 350;
static constexpr int WCS_Y_START       = 60;
static constexpr int WCS_FIELD_H       = 45;
static constexpr int WCS_ROW_STEP      = 50;
static constexpr int WCS_LBL_Y_OFF     = 12;
static constexpr int WCS_INPUT_X_OFF   = 45;
static constexpr int WCS_NAME_W        = 200;
static constexpr int WCS_LOCK_X_OFF    = 255;

static constexpr int WCS_BTN_W         = 180;
static constexpr int WCS_BTN_H         = 50;
static constexpr int WCS_BTN_Y         = 280;
static constexpr int WCS_BTN_RESET_X   = 220;
static constexpr int WCS_STATUS_Y      = 335;

static constexpr int WCS_KB_H          = 220;
static constexpr int WCS_KB_PAD_B      = 240;
#endif

// Static member initialization
lv_obj_t *UITabSettingsWCS::name_inputs[6] = {nullptr};
lv_obj_t *UITabSettingsWCS::lock_buttons[6] = {nullptr};
lv_obj_t *UITabSettingsWCS::keyboard = nullptr;
lv_obj_t *UITabSettingsWCS::parent_tab = nullptr;
lv_obj_t *UITabSettingsWCS::status_label = nullptr;

// Textarea focused event handler - show keyboard
static void textarea_focused_event_handler(lv_event_t *e) {
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_target(e);
    UITabSettingsWCS::showKeyboard(ta);
}

// Show keyboard
void UITabSettingsWCS::showKeyboard(lv_obj_t *ta) {
    if (!keyboard) {
        keyboard = lv_keyboard_create(lv_scr_act());
        lv_obj_set_size(keyboard, SCREEN_WIDTH, WCS_KB_H);
        lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_set_style_text_font(keyboard, WCS_FONT_KB, 0);
        lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) { UITabSettingsWCS::hideKeyboard(); }, LV_EVENT_READY, nullptr);
        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) { UITabSettingsWCS::hideKeyboard(); }, LV_EVENT_CANCEL, nullptr);
        if (parent_tab) {
            lv_obj_add_event_cb(parent_tab, [](lv_event_t *e) { UITabSettingsWCS::hideKeyboard(); }, LV_EVENT_CLICKED, nullptr);
        }
    }
    
    // Enable scrolling on parent tab and add extra padding at bottom for keyboard
    if (parent_tab) {
        lv_obj_add_flag(parent_tab, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_pad_bottom(parent_tab, WCS_KB_PAD_B, 0);
    }
    
    lv_keyboard_set_textarea(keyboard, ta);
    lv_obj_clear_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    
    // Scroll the parent tab to position the focused textarea just above keyboard
    if (parent_tab && ta) {
        lv_coord_t ta_y = lv_obj_get_y(ta);
        lv_obj_t *parent = lv_obj_get_parent(ta);
        
        while (parent && parent != parent_tab) {
            ta_y += lv_obj_get_y(parent);
            parent = lv_obj_get_parent(parent);
        }
        
        lv_coord_t visible_height = SCREEN_HEIGHT - STATUS_BAR_HEIGHT - WCS_KB_H;
        lv_coord_t ta_height = lv_obj_get_height(ta);
        lv_coord_t target_position = visible_height - ta_height - 10;
        
        lv_coord_t scroll_y = ta_y - target_position;
        if (scroll_y < 0) scroll_y = 0;
        
        lv_obj_scroll_to_y(parent_tab, scroll_y, LV_ANIM_ON);
    }
}

// Hide keyboard
void UITabSettingsWCS::hideKeyboard() {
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
void UITabSettingsWCS::btn_save_event_handler(lv_event_t *e) {
    int machine_index = MachineConfigManager::getSelectedMachineIndex();
    
    for (int i = 0; i < 6; i++) {
        const char* name = lv_textarea_get_text(name_inputs[i]);
        bool locked = lv_obj_has_state(lock_buttons[i], LV_STATE_CHECKED);
        
        WCSConfig::saveWCSName(machine_index, i, name);
        WCSConfig::saveWCSLock(machine_index, i, locked);
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "WCS settings saved");
        lv_obj_set_style_text_color(status_label, UITheme::UI_SUCCESS, 0);
    }
    
    Serial.println("[WCS Settings] All settings saved");
}

// Reset to defaults button event handler
void UITabSettingsWCS::btn_reset_event_handler(lv_event_t *e) {
    for (int i = 0; i < 6; i++) {
        lv_textarea_set_text(name_inputs[i], "");
        lv_obj_clear_state(lock_buttons[i], LV_STATE_CHECKED);
        lv_obj_t *label = lv_obj_get_child(lock_buttons[i], 0);
        if (label) {
            lv_label_set_text(label, FA_ICON_UNLOCK);
        }
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "Reset to defaults (not saved)");
        lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
    }
    
    Serial.println("[WCS Settings] Reset to defaults");
}

// Lock button click handler - update icon based on state
static void lock_button_event_handler(lv_event_t *e) {
    lv_obj_t *btn = (lv_obj_t *)lv_event_get_target(e);
    lv_obj_t *label = lv_obj_get_child(btn, 0);
    
    if (label) {
        if (lv_obj_has_state(btn, LV_STATE_CHECKED)) {
            lv_label_set_text(label, FA_ICON_LOCK);
        } else {
            lv_label_set_text(label, FA_ICON_UNLOCK);
        }
    }
}

void UITabSettingsWCS::create(lv_obj_t *parent) {
    parent_tab = parent;
    
    // Title
    lv_obj_t *title = lv_label_create(parent);
    lv_label_set_text(title, "WORK COORDINATE SYSTEMS");
    lv_obj_set_style_text_font(title, WCS_FONT_TITLE, 0);
    lv_obj_set_style_text_color(title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(title, WCS_TITLE_X, WCS_TITLE_Y);
    
    // Load current WCS configuration
    int machine_index = MachineConfigManager::getSelectedMachineIndex();
    char names[6][32];
    bool locks[6];
    WCSConfig::loadWCSConfig(machine_index, names, locks);
    
    const char* wcs_labels[] = {"G54", "G55", "G56", "G57", "G58", "G59"};
    const lv_style_selector_t default_selector =
        static_cast<lv_style_selector_t>(LV_PART_MAIN) |
        static_cast<lv_style_selector_t>(LV_STATE_DEFAULT);
    
    // Two-column layout: G54-G56 (left), G57-G59 (right)
    for (int i = 0; i < 6; i++) {
        int col_x = (i < 3) ? WCS_LEFT_X : WCS_RIGHT_X;
        int row = (i < 3) ? i : (i - 3);
        int y_pos = WCS_Y_START + (row * WCS_ROW_STEP);
        
        // WCS label (G54-G59)
        lv_obj_t *lbl_wcs = lv_label_create(parent);
        lv_label_set_text(lbl_wcs, wcs_labels[i]);
        lv_obj_set_style_text_font(lbl_wcs, WCS_FONT_LABEL, 0);
        lv_obj_set_style_text_color(lbl_wcs, UITheme::POS_MODAL, 0);
        lv_obj_set_pos(lbl_wcs, col_x, y_pos + WCS_LBL_Y_OFF);
        
        // Name input text area
        name_inputs[i] = lv_textarea_create(parent);
        lv_textarea_set_one_line(name_inputs[i], true);
        lv_textarea_set_placeholder_text(name_inputs[i], "Custom name");
        lv_textarea_set_text(name_inputs[i], names[i]);
        lv_obj_set_size(name_inputs[i], WCS_NAME_W, WCS_FIELD_H);
        lv_obj_set_pos(name_inputs[i], col_x + WCS_INPUT_X_OFF, y_pos);
        lv_obj_set_style_text_font(name_inputs[i], WCS_FONT_INPUT, 0);
        lv_obj_set_style_pad_left(name_inputs[i], 8, 0);
        lv_obj_set_style_pad_right(name_inputs[i], 4, 0);
        lv_obj_clear_flag(name_inputs[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_event_cb(name_inputs[i], textarea_focused_event_handler, LV_EVENT_FOCUSED, nullptr);
        
        // Lock/unlock toggle button
        lock_buttons[i] = lv_button_create(parent);
        lv_obj_set_size(lock_buttons[i], WCS_FIELD_H, WCS_FIELD_H);
        lv_obj_set_pos(lock_buttons[i], col_x + WCS_LOCK_X_OFF, y_pos);
        lv_obj_set_style_bg_color(lock_buttons[i], UITheme::BG_BUTTON, default_selector);
        lv_obj_set_style_bg_color(lock_buttons[i], UITheme::ACCENT_PRIMARY, LV_STATE_CHECKED);
        lv_obj_add_flag(lock_buttons[i], LV_OBJ_FLAG_CHECKABLE);
        lv_obj_add_event_cb(lock_buttons[i], lock_button_event_handler, LV_EVENT_CLICKED, nullptr);
        
        if (locks[i]) {
            lv_obj_add_state(lock_buttons[i], LV_STATE_CHECKED);
        }
        
        lv_obj_t *lbl_icon = lv_label_create(lock_buttons[i]);
        lv_label_set_text(lbl_icon, locks[i] ? FA_ICON_LOCK : FA_ICON_UNLOCK);
        lv_obj_set_style_text_font(lbl_icon, &fontawesome_icons_20, 0);
        lv_obj_center(lbl_icon);
    }
    
    // === Action Buttons ===
    lv_obj_t *btn_save = lv_button_create(parent);
    lv_obj_set_size(btn_save, WCS_BTN_W, WCS_BTN_H);
    lv_obj_set_pos(btn_save, WCS_LEFT_X, WCS_BTN_Y);
    lv_obj_set_style_bg_color(btn_save, UITheme::BTN_PLAY, LV_PART_MAIN);
    lv_obj_t *lbl_save = lv_label_create(btn_save);
    lv_label_set_text(lbl_save, "Save Settings");
    lv_obj_set_style_text_font(lbl_save, WCS_FONT_BTN, 0);
    lv_obj_center(lbl_save);
    lv_obj_add_event_cb(btn_save, btn_save_event_handler, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *btn_reset = lv_button_create(parent);
    lv_obj_set_size(btn_reset, WCS_BTN_W, WCS_BTN_H);
    lv_obj_set_pos(btn_reset, WCS_BTN_RESET_X, WCS_BTN_Y);
    lv_obj_set_style_bg_color(btn_reset, UITheme::BG_BUTTON, LV_PART_MAIN);
    lv_obj_t *lbl_reset = lv_label_create(btn_reset);
    lv_label_set_text(lbl_reset, "Reset Defaults");
    lv_obj_set_style_text_font(lbl_reset, WCS_FONT_BTN, 0);
    lv_obj_center(lbl_reset);
    lv_obj_add_event_cb(btn_reset, btn_reset_event_handler, LV_EVENT_CLICKED, NULL);
    
    // Status label
    status_label = lv_label_create(parent);
    lv_label_set_text(status_label, "");
    lv_obj_set_style_text_font(status_label, WCS_FONT_STATUS, 0);
    lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
    lv_obj_set_pos(status_label, WCS_LEFT_X, WCS_STATUS_Y);
}