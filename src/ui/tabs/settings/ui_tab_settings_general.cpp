#include "ui/tabs/settings/ui_tab_settings_general.h"
#include "ui/ui_theme.h"
#include "ui/ui_common.h"
#include "ui/machine_config.h"
#include "ui/settings_manager.h"
#include "core/display_driver.h"
#include "config.h"
#include <Preferences.h>

#ifdef HARDWARE_WAVESHARE_P4_7B
// Layout constants for 1024x600 native display
static const lv_font_t *const GEN_FONT_SECTION = &lv_font_montserrat_22;
static const lv_font_t *const GEN_FONT_LABEL   = &lv_font_montserrat_22;
static const lv_font_t *const GEN_FONT_DESC    = &lv_font_montserrat_16;
static const lv_font_t *const GEN_FONT_BTN     = &lv_font_montserrat_20;
static const lv_font_t *const GEN_FONT_STATUS  = &lv_font_montserrat_18;

static constexpr int COL_LEFT_X        = 24;
static constexpr int COL_RIGHT_X       = 440;
static constexpr int SW_W              = 64;
static constexpr int SW_H              = 34;

static constexpr int SEC1_Y            = 16;
static constexpr int SHOW_LBL_Y        = 64;
static constexpr int SHOW_SW_X         = 165;
static constexpr int SHOW_SW_Y         = 58;
static constexpr int DESC1_Y           = 108;

static constexpr int ROT_SW_X          = 625;

static constexpr int FILES_SEC_Y       = 185;
static constexpr int FOLDERS_LBL_Y     = 233;
static constexpr int FOLDERS_SW_X      = 240;
static constexpr int FOLDERS_SW_Y      = 227;
static constexpr int FOLDERS_DESC_Y    = 277;

static constexpr int AXIS_SEC_Y        = 195;
static constexpr int AXIS_ROW1_LBL_Y   = 243;
static constexpr int AXIS_ROW1_SW_Y    = 237;
static constexpr int AXIS_ROW2_LBL_Y   = 295;
static constexpr int AXIS_ROW2_SW_Y    = 289;
static constexpr int AXIS_SW1_X        = 475;
static constexpr int AXIS_COL2_X       = 600;
static constexpr int AXIS_SW2_X        = 635;
static constexpr int AXIS_DESC_Y       = 340;

static constexpr int BTN_W             = 220;
static constexpr int BTN_H             = 58;
static constexpr int BTN_Y             = 355;
static constexpr int BTN_RESET_X       = 264;
static constexpr int STATUS_LBL_Y      = 422;
#else
// Layout constants for 800x480 display
static const lv_font_t *const GEN_FONT_SECTION = &lv_font_montserrat_18;
static const lv_font_t *const GEN_FONT_LABEL   = &lv_font_montserrat_18;
static const lv_font_t *const GEN_FONT_DESC    = &lv_font_montserrat_14;
static const lv_font_t *const GEN_FONT_BTN     = &lv_font_montserrat_16;
static const lv_font_t *const GEN_FONT_STATUS  = &lv_font_montserrat_14;

static constexpr int COL_LEFT_X        = 20;
static constexpr int COL_RIGHT_X       = 400;
static constexpr int SW_W              = 50;
static constexpr int SW_H              = 25;

static constexpr int SEC1_Y            = 20;
static constexpr int SHOW_LBL_Y        = 70;
static constexpr int SHOW_SW_X         = 140;
static constexpr int SHOW_SW_Y         = 65;
static constexpr int DESC1_Y           = 107;

static constexpr int ROT_SW_X          = 560;

static constexpr int FILES_SEC_Y       = 155;
static constexpr int FOLDERS_LBL_Y     = 205;
static constexpr int FOLDERS_SW_X      = 200;
static constexpr int FOLDERS_SW_Y      = 200;
static constexpr int FOLDERS_DESC_Y    = 242;

static constexpr int AXIS_SEC_Y        = 175;
static constexpr int AXIS_ROW1_LBL_Y   = 220;
static constexpr int AXIS_ROW1_SW_Y    = 215;
static constexpr int AXIS_ROW2_LBL_Y   = 260;
static constexpr int AXIS_ROW2_SW_Y    = 255;
static constexpr int AXIS_SW1_X        = 425;
static constexpr int AXIS_COL2_X       = 540;
static constexpr int AXIS_SW2_X        = 565;
static constexpr int AXIS_DESC_Y       = 295;

static constexpr int BTN_W             = 180;
static constexpr int BTN_H             = 50;
static constexpr int BTN_Y             = 280;
static constexpr int BTN_RESET_X       = 220;
static constexpr int STATUS_LBL_Y      = 335;
#endif

// Global references for UI elements
static lv_obj_t *status_label = NULL;
static lv_obj_t *show_machine_select_switch = NULL;
static lv_obj_t *folders_on_top_switch = NULL;
static lv_obj_t *rotate_display_switch = NULL;
static lv_obj_t *axis_x_switch = NULL;
static lv_obj_t *axis_y_switch = NULL;
static lv_obj_t *axis_z_switch = NULL;
static lv_obj_t *axis_a_switch = NULL;

// Forward declarations for event handlers
static void btn_save_general_event_handler(lv_event_t *e);
static void btn_reset_event_handler(lv_event_t *e);
static void showRotationRestartDialog();
static void showAxisRestartDialog();

void UITabSettingsGeneral::create(lv_obj_t *tab) {
    lv_obj_set_style_bg_color(tab, UITheme::BG_MEDIUM, LV_PART_MAIN);
    lv_obj_clear_flag(tab, LV_OBJ_FLAG_SCROLLABLE);
    
    Preferences prefs;
    prefs.begin(PREFS_SYSTEM_NAMESPACE, true);
    bool show_machine_select = prefs.getBool("show_mach_sel", true);
    bool folders_on_top = prefs.getBool("folders_on_top", false);
    uint8_t display_rotation = prefs.getUChar("display_rot", 0);
    prefs.end();

    bool axis_x_enabled = true;
    bool axis_y_enabled = true;
    bool axis_z_enabled = true;
    bool axis_a_enabled = false;
    MachineConfig mc;
    if (MachineConfigManager::getSelectedMachine(mc)) {
        axis_x_enabled = mc.axis_x_enabled;
        axis_y_enabled = mc.axis_y_enabled;
        axis_z_enabled = mc.axis_z_enabled;
        axis_a_enabled = mc.axis_a_enabled;
    }

    Serial.printf("UITabSettingsGeneral: Loaded show_mach_sel=%d, folders_on_top=%d, display_rot=%d, axis_x_enabled=%d, axis_y_enabled=%d, axis_z_enabled=%d, axis_a_enabled=%d\n",
                  show_machine_select, folders_on_top, display_rotation, axis_x_enabled, axis_y_enabled, axis_z_enabled, axis_a_enabled);
    
    // === Machine Selection Section ===
    lv_obj_t *section_title = lv_label_create(tab);
    lv_label_set_text(section_title, "MACHINE SELECTION");
    lv_obj_set_style_text_font(section_title, GEN_FONT_SECTION, 0);
    lv_obj_set_style_text_color(section_title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(section_title, COL_LEFT_X, SEC1_Y);
    
    lv_obj_t *machine_sel_label = lv_label_create(tab);
    lv_label_set_text(machine_sel_label, "Show:");
    lv_obj_set_style_text_font(machine_sel_label, GEN_FONT_LABEL, 0);
    lv_obj_set_style_text_color(machine_sel_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(machine_sel_label, COL_LEFT_X, SHOW_LBL_Y);
    
    show_machine_select_switch = lv_switch_create(tab);
    lv_obj_set_size(show_machine_select_switch, SW_W, SW_H);
    lv_obj_set_pos(show_machine_select_switch, SHOW_SW_X, SHOW_SW_Y);
    if (show_machine_select) {
        lv_obj_add_state(show_machine_select_switch, LV_STATE_CHECKED);
    }
    
    lv_obj_t *desc_label = lv_label_create(tab);
    lv_label_set_text(desc_label, "When disabled, the last machine used will be\nloaded automatically at startup.");
    lv_obj_set_style_text_font(desc_label, GEN_FONT_DESC, 0);
    lv_obj_set_style_text_color(desc_label, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(desc_label, COL_LEFT_X, DESC1_Y);
    
    // === Display Section (Top right) ===
    lv_obj_t *display_section_title = lv_label_create(tab);
    lv_label_set_text(display_section_title, "DISPLAY");
    lv_obj_set_style_text_font(display_section_title, GEN_FONT_SECTION, 0);
    lv_obj_set_style_text_color(display_section_title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(display_section_title, COL_RIGHT_X, SEC1_Y);
    
    lv_obj_t *rotate_label = lv_label_create(tab);
    lv_label_set_text(rotate_label, "Rotate 180°:");
    lv_obj_set_style_text_font(rotate_label, GEN_FONT_LABEL, 0);
    lv_obj_set_style_text_color(rotate_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(rotate_label, COL_RIGHT_X, SHOW_LBL_Y);
    
    rotate_display_switch = lv_switch_create(tab);
    lv_obj_set_size(rotate_display_switch, SW_W, SW_H);
    lv_obj_set_pos(rotate_display_switch, ROT_SW_X, SHOW_SW_Y);
    if (display_rotation == 2) {
        lv_obj_add_state(rotate_display_switch, LV_STATE_CHECKED);
    }
    
    lv_obj_t *rotate_desc_label = lv_label_create(tab);
    lv_label_set_text(rotate_desc_label, "Rotate display 180° for\nupside-down mounting.\nRequires restart.");
    lv_obj_set_style_text_font(rotate_desc_label, GEN_FONT_DESC, 0);
    lv_obj_set_style_text_color(rotate_desc_label, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(rotate_desc_label, COL_RIGHT_X, DESC1_Y);
    
    // === Files Section (Left column, below Machine Selection) ===
    lv_obj_t *files_section_title = lv_label_create(tab);
    lv_label_set_text(files_section_title, "FILES");
    lv_obj_set_style_text_font(files_section_title, GEN_FONT_SECTION, 0);
    lv_obj_set_style_text_color(files_section_title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(files_section_title, COL_LEFT_X, FILES_SEC_Y);
    
    lv_obj_t *folders_label = lv_label_create(tab);
    lv_label_set_text(folders_label, "Folders on Top:");
    lv_obj_set_style_text_font(folders_label, GEN_FONT_LABEL, 0);
    lv_obj_set_style_text_color(folders_label, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_pos(folders_label, COL_LEFT_X, FOLDERS_LBL_Y);
    
    folders_on_top_switch = lv_switch_create(tab);
    lv_obj_set_size(folders_on_top_switch, SW_W, SW_H);
    lv_obj_set_pos(folders_on_top_switch, FOLDERS_SW_X, FOLDERS_SW_Y);
    if (folders_on_top) {
        lv_obj_add_state(folders_on_top_switch, LV_STATE_CHECKED);
    }
    
    lv_obj_t *folders_desc_label = lv_label_create(tab);
    lv_label_set_text(folders_desc_label, "When enabled, folders appear at the top\nof the file list instead of the bottom.");
    lv_obj_set_style_text_font(folders_desc_label, GEN_FONT_DESC, 0);
    lv_obj_set_style_text_color(folders_desc_label, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(folders_desc_label, COL_LEFT_X, FOLDERS_DESC_Y);

    // === Axis Configuration Section (Right column, below Display) ===
    lv_obj_t *axis_section_title = lv_label_create(tab);
    lv_label_set_text(axis_section_title, "AXIS CONFIGURATION");
    lv_obj_set_style_text_font(axis_section_title, GEN_FONT_SECTION, 0);
    lv_obj_set_style_text_color(axis_section_title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(axis_section_title, COL_RIGHT_X, AXIS_SEC_Y);

    // X-Axis toggle
    lv_obj_t *axis_x_label = lv_label_create(tab);
    lv_label_set_text(axis_x_label, "X");
    lv_obj_set_style_text_font(axis_x_label, GEN_FONT_LABEL, 0);
    lv_obj_set_style_text_color(axis_x_label, UITheme::AXIS_X, 0);
    lv_obj_set_pos(axis_x_label, COL_RIGHT_X, AXIS_ROW1_LBL_Y);

    axis_x_switch = lv_switch_create(tab);
    lv_obj_set_size(axis_x_switch, SW_W, SW_H);
    lv_obj_set_pos(axis_x_switch, AXIS_SW1_X, AXIS_ROW1_SW_Y);
    if (axis_x_enabled) {
        lv_obj_add_state(axis_x_switch, LV_STATE_CHECKED);
    }

    // Y-Axis toggle
    lv_obj_t *axis_y_label = lv_label_create(tab);
    lv_label_set_text(axis_y_label, "Y");
    lv_obj_set_style_text_font(axis_y_label, GEN_FONT_LABEL, 0);
    lv_obj_set_style_text_color(axis_y_label, UITheme::AXIS_Y, 0);
    lv_obj_set_pos(axis_y_label, AXIS_COL2_X, AXIS_ROW1_LBL_Y);

    axis_y_switch = lv_switch_create(tab);
    lv_obj_set_size(axis_y_switch, SW_W, SW_H);
    lv_obj_set_pos(axis_y_switch, AXIS_SW2_X, AXIS_ROW1_SW_Y);
    if (axis_y_enabled) {
        lv_obj_add_state(axis_y_switch, LV_STATE_CHECKED);
    }

    // Z-Axis toggle
    lv_obj_t *axis_z_label = lv_label_create(tab);
    lv_label_set_text(axis_z_label, "Z");
    lv_obj_set_style_text_font(axis_z_label, GEN_FONT_LABEL, 0);
    lv_obj_set_style_text_color(axis_z_label, UITheme::AXIS_Z, 0);
    lv_obj_set_pos(axis_z_label, COL_RIGHT_X, AXIS_ROW2_LBL_Y);

    axis_z_switch = lv_switch_create(tab);
    lv_obj_set_size(axis_z_switch, SW_W, SW_H);
    lv_obj_set_pos(axis_z_switch, AXIS_SW1_X, AXIS_ROW2_SW_Y);
    if (axis_z_enabled) {
        lv_obj_add_state(axis_z_switch, LV_STATE_CHECKED);
    }

    // A-Axis toggle
    lv_obj_t *axis_a_label = lv_label_create(tab);
    lv_label_set_text(axis_a_label, "A");
    lv_obj_set_style_text_font(axis_a_label, GEN_FONT_LABEL, 0);
    lv_obj_set_style_text_color(axis_a_label, UITheme::AXIS_A, 0);
    lv_obj_set_pos(axis_a_label, AXIS_COL2_X, AXIS_ROW2_LBL_Y);

    axis_a_switch = lv_switch_create(tab);
    lv_obj_set_size(axis_a_switch, SW_W, SW_H);
    lv_obj_set_pos(axis_a_switch, AXIS_SW2_X, AXIS_ROW2_SW_Y);
    if (axis_a_enabled) {
        lv_obj_add_state(axis_a_switch, LV_STATE_CHECKED);
    }

    lv_obj_t *axis_desc_label = lv_label_create(tab);
    lv_label_set_text(axis_desc_label, "Turn off unused axes.\nTurn on A for a rotary axis.\nRequires restart.");
    lv_obj_set_style_text_font(axis_desc_label, GEN_FONT_DESC, 0);
    lv_obj_set_style_text_color(axis_desc_label, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(axis_desc_label, COL_RIGHT_X, AXIS_DESC_Y);

    // === Action Buttons ===
    lv_obj_t *btn_save = lv_button_create(tab);
    lv_obj_set_size(btn_save, BTN_W, BTN_H);
    lv_obj_set_pos(btn_save, COL_LEFT_X, BTN_Y);
    lv_obj_set_style_bg_color(btn_save, UITheme::BTN_PLAY, LV_PART_MAIN);
    lv_obj_t *lbl_save = lv_label_create(btn_save);
    lv_label_set_text(lbl_save, "Save Settings");
    lv_obj_set_style_text_font(lbl_save, GEN_FONT_BTN, 0);
    lv_obj_center(lbl_save);
    lv_obj_add_event_cb(btn_save, btn_save_general_event_handler, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *btn_reset = lv_button_create(tab);
    lv_obj_set_size(btn_reset, BTN_W, BTN_H);
    lv_obj_set_pos(btn_reset, BTN_RESET_X, BTN_Y);
    lv_obj_set_style_bg_color(btn_reset, UITheme::BG_BUTTON, LV_PART_MAIN);
    lv_obj_t *lbl_reset = lv_label_create(btn_reset);
    lv_label_set_text(lbl_reset, "Reset Defaults");
    lv_obj_set_style_text_font(lbl_reset, GEN_FONT_BTN, 0);
    lv_obj_center(lbl_reset);
    lv_obj_add_event_cb(btn_reset, btn_reset_event_handler, LV_EVENT_CLICKED, NULL);
    
    // Status label
    status_label = lv_label_create(tab);
    lv_label_set_text(status_label, "");
    lv_obj_set_style_text_font(status_label, GEN_FONT_STATUS, 0);
    lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
    lv_obj_set_pos(status_label, COL_LEFT_X, STATUS_LBL_Y);
}

// Save button event handler
static void btn_save_general_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        bool show_machine_select = lv_obj_has_state(show_machine_select_switch, LV_STATE_CHECKED);
        bool folders_on_top = lv_obj_has_state(folders_on_top_switch, LV_STATE_CHECKED);
        bool rotate_display = lv_obj_has_state(rotate_display_switch, LV_STATE_CHECKED);
        bool axis_x_enabled = lv_obj_has_state(axis_x_switch, LV_STATE_CHECKED);
        bool axis_y_enabled = lv_obj_has_state(axis_y_switch, LV_STATE_CHECKED);
        bool axis_z_enabled = lv_obj_has_state(axis_z_switch, LV_STATE_CHECKED);
        bool axis_a_enabled = lv_obj_has_state(axis_a_switch, LV_STATE_CHECKED);
        uint8_t rotation = rotate_display ? 2 : 0;

        Serial.printf("UITabSettingsGeneral: Saving show_mach_sel=%d, folders_on_top=%d, display_rot=%d, axis_x_enabled=%d, axis_y_enabled=%d, axis_z_enabled=%d, axis_a_enabled=%d\n",
                      show_machine_select, folders_on_top, rotation, axis_x_enabled, axis_y_enabled, axis_z_enabled, axis_a_enabled);
        
        Preferences prefs;
        if (!prefs.begin(PREFS_SYSTEM_NAMESPACE, false)) {
            Serial.println("UITabSettingsGeneral: ERROR - Failed to open Preferences for writing!");
            if (status_label != NULL) {
                lv_label_set_text(status_label, "Error: Failed to save!");
                lv_obj_set_style_text_color(status_label, UITheme::STATE_ALARM, 0);
            }
            return;
        }
        
        prefs.putBool("show_mach_sel", show_machine_select);
        prefs.putBool("folders_on_top", folders_on_top);

        uint8_t old_rotation = prefs.getUChar("display_rot", 0);
        bool rotation_changed = (rotation != old_rotation);
        
        prefs.putUChar("display_rot", rotation);
        prefs.end();

        bool axis_config_changed = false;
        {
            MachineConfig mc;
            int sel_idx = MachineConfigManager::getSelectedMachineIndex();
            if (sel_idx >= 0 && MachineConfigManager::getMachine(sel_idx, mc)) {
                axis_config_changed = (axis_x_enabled != mc.axis_x_enabled) ||
                                      (axis_y_enabled != mc.axis_y_enabled) ||
                                      (axis_z_enabled != mc.axis_z_enabled) ||
                                      (axis_a_enabled != mc.axis_a_enabled);
                mc.axis_x_enabled = axis_x_enabled;
                mc.axis_y_enabled = axis_y_enabled;
                mc.axis_z_enabled = axis_z_enabled;
                mc.axis_a_enabled = axis_a_enabled;
                MachineConfigManager::saveMachine(sel_idx, mc);
            }
        }

        UICommon::setXAxisEnabled(axis_x_enabled);
        UICommon::setYAxisEnabled(axis_y_enabled);
        UICommon::setZAxisEnabled(axis_z_enabled);
        UICommon::setAAxisEnabled(axis_a_enabled);

        prefs.begin(PREFS_SYSTEM_NAMESPACE, true);
        bool verified_machine = prefs.getBool("show_mach_sel", true);
        bool verified_folders = prefs.getBool("folders_on_top", false);
        uint8_t verified_rotation = prefs.getUChar("display_rot", 0);
        prefs.end();

        Serial.printf("UITabSettingsGeneral: Verified show_mach_sel=%d, folders_on_top=%d, display_rot=%d, axis_x_enabled=%d, axis_y_enabled=%d, axis_z_enabled=%d, axis_a_enabled=%d\n",
                      verified_machine, verified_folders, verified_rotation, axis_x_enabled, axis_y_enabled, axis_z_enabled, axis_a_enabled);

        if (status_label != NULL) {
            lv_label_set_text(status_label, "Settings saved!");
            lv_obj_set_style_text_color(status_label, UITheme::UI_SUCCESS, 0);
        }

        if (rotation_changed) {
            showRotationRestartDialog();
        } else if (axis_config_changed) {
            showAxisRestartDialog();
        }
    }
}

// Reset to defaults button event handler
static void btn_reset_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        lv_obj_add_state(show_machine_select_switch, LV_STATE_CHECKED);
        lv_obj_clear_state(folders_on_top_switch, LV_STATE_CHECKED);
        lv_obj_clear_state(rotate_display_switch, LV_STATE_CHECKED);
        lv_obj_add_state(axis_x_switch, LV_STATE_CHECKED);
        lv_obj_add_state(axis_y_switch, LV_STATE_CHECKED);
        lv_obj_add_state(axis_z_switch, LV_STATE_CHECKED);
        lv_obj_clear_state(axis_a_switch, LV_STATE_CHECKED);
        
        if (status_label != NULL) {
            lv_label_set_text(status_label, "Reset to defaults");
            lv_obj_set_style_text_color(status_label, UITheme::UI_INFO, 0);
        }
        Serial.println("General Reset button clicked");
    }
}

// Show rotation restart confirmation dialog
static void showRotationRestartDialog() {
    Serial.println("[SettingsGeneral] Showing rotation restart dialog");
    
    lv_obj_t *backdrop = lv_obj_create(lv_layer_top());
    lv_obj_set_size(backdrop, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_bg_color(backdrop, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(backdrop, LV_OPA_50, 0);
    lv_obj_set_style_border_width(backdrop, 0, 0);
    lv_obj_clear_flag(backdrop, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_center(backdrop);
    
    lv_obj_t *dialog = lv_obj_create(backdrop);
    lv_obj_set_size(dialog, 600, 250);
    lv_obj_center(dialog);
    lv_obj_set_style_bg_color(dialog, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_width(dialog, 3, 0);
    lv_obj_set_style_border_color(dialog, UITheme::UI_WARNING, 0);
    lv_obj_set_style_pad_all(dialog, 20, 0);
    lv_obj_clear_flag(dialog, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t *title = lv_label_create(dialog);
    lv_label_set_text(title, LV_SYMBOL_WARNING " Restart Required");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(title, UITheme::UI_WARNING, 0);
    lv_obj_set_pos(title, 0, 0);
    
    lv_obj_t *message = lv_label_create(dialog);
    lv_label_set_text(message, "Display rotation requires a restart\nto take effect.\n\nRestart now?");
    lv_obj_set_style_text_font(message, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(message, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(message, 0, 45);
    lv_obj_set_width(message, 560);
    
    lv_obj_t *btn_container = lv_obj_create(dialog);
    lv_obj_set_size(btn_container, 560, 60);
    lv_obj_set_pos(btn_container, 0, 150);
    lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_container, 0, 0);
    lv_obj_set_style_pad_all(btn_container, 0, 0);
    lv_obj_set_flex_flow(btn_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_container, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(btn_container, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t *btn_restart = lv_button_create(btn_container);
    lv_obj_set_size(btn_restart, 240, 50);
    lv_obj_set_style_bg_color(btn_restart, UITheme::UI_WARNING, 0);
    lv_obj_t *lbl_restart = lv_label_create(btn_restart);
    lv_label_set_text(lbl_restart, LV_SYMBOL_REFRESH " Restart");
    lv_obj_set_style_text_font(lbl_restart, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_restart);
    lv_obj_add_event_cb(btn_restart, [](lv_event_t *e) {
        if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("[SettingsGeneral] Restart button clicked - restarting ESP32");
            lv_obj_t *backdrop = (lv_obj_t*)lv_event_get_user_data(e);
            lv_obj_clean(backdrop);
            
            lv_obj_t *restart_label = lv_label_create(backdrop);
            lv_label_set_text(restart_label, "Restarting...");
            lv_obj_set_style_text_font(restart_label, &lv_font_montserrat_32, 0);
            lv_obj_set_style_text_color(restart_label, UITheme::UI_INFO, 0);
            lv_obj_set_style_text_align(restart_label, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_center(restart_label);
            
            lv_task_handler();
            delay(2000);
            ESP.restart();
        }
    }, LV_EVENT_CLICKED, backdrop);
    
    lv_obj_t *btn_later = lv_button_create(btn_container);
    lv_obj_set_size(btn_later, 240, 50);
    lv_obj_set_style_bg_color(btn_later, UITheme::BG_BUTTON, 0);
    lv_obj_t *lbl_later = lv_label_create(btn_later);
    lv_label_set_text(lbl_later, "Later");
    lv_obj_set_style_text_font(lbl_later, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_later);
    lv_obj_add_event_cb(btn_later, [](lv_event_t *e) {
        if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("[SettingsGeneral] Later button clicked - rotation will apply on next restart");
            lv_obj_del((lv_obj_t*)lv_event_get_user_data(e));
        }
    }, LV_EVENT_CLICKED, backdrop);
}

// Show axis configuration restart confirmation dialog
static void showAxisRestartDialog() {
    Serial.println("[SettingsGeneral] Showing axis configuration restart dialog");

    lv_obj_t *backdrop = lv_obj_create(lv_layer_top());
    lv_obj_set_size(backdrop, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_bg_color(backdrop, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(backdrop, LV_OPA_50, 0);
    lv_obj_set_style_border_width(backdrop, 0, 0);
    lv_obj_clear_flag(backdrop, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_center(backdrop);

    lv_obj_t *dialog = lv_obj_create(backdrop);
    lv_obj_set_size(dialog, 600, 250);
    lv_obj_center(dialog);
    lv_obj_set_style_bg_color(dialog, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_width(dialog, 3, 0);
    lv_obj_set_style_border_color(dialog, UITheme::UI_WARNING, 0);
    lv_obj_set_style_pad_all(dialog, 20, 0);
    lv_obj_clear_flag(dialog, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(dialog);
    lv_label_set_text(title, LV_SYMBOL_WARNING " Restart Required");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(title, UITheme::UI_WARNING, 0);
    lv_obj_set_pos(title, 0, 0);

    lv_obj_t *message = lv_label_create(dialog);
    lv_label_set_text(message, "Axis configuration requires a restart\nto take effect.\n\nRestart now?");
    lv_obj_set_style_text_font(message, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(message, UITheme::TEXT_LIGHT, 0);
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(message, 0, 45);
    lv_obj_set_width(message, 560);

    lv_obj_t *btn_container = lv_obj_create(dialog);
    lv_obj_set_size(btn_container, 560, 60);
    lv_obj_set_pos(btn_container, 0, 150);
    lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_container, 0, 0);
    lv_obj_set_style_pad_all(btn_container, 0, 0);
    lv_obj_set_flex_flow(btn_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_container, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(btn_container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *btn_restart = lv_button_create(btn_container);
    lv_obj_set_size(btn_restart, 240, 50);
    lv_obj_set_style_bg_color(btn_restart, UITheme::UI_WARNING, 0);
    lv_obj_t *lbl_restart = lv_label_create(btn_restart);
    lv_label_set_text(lbl_restart, LV_SYMBOL_REFRESH " Restart");
    lv_obj_set_style_text_font(lbl_restart, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_restart);
    lv_obj_add_event_cb(btn_restart, [](lv_event_t *e) {
        if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("[SettingsGeneral] Restart button clicked - restarting ESP32");
            lv_obj_t *backdrop = (lv_obj_t*)lv_event_get_user_data(e);
            lv_obj_clean(backdrop);

            lv_obj_t *restart_label = lv_label_create(backdrop);
            lv_label_set_text(restart_label, "Restarting...");
            lv_obj_set_style_text_font(restart_label, &lv_font_montserrat_32, 0);
            lv_obj_set_style_text_color(restart_label, UITheme::UI_INFO, 0);
            lv_obj_set_style_text_align(restart_label, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_center(restart_label);

            lv_task_handler();
            delay(2000);
            ESP.restart();
        }
    }, LV_EVENT_CLICKED, backdrop);

    lv_obj_t *btn_later = lv_button_create(btn_container);
    lv_obj_set_size(btn_later, 240, 50);
    lv_obj_set_style_bg_color(btn_later, UITheme::BG_BUTTON, 0);
    lv_obj_t *lbl_later = lv_label_create(btn_later);
    lv_label_set_text(lbl_later, "Later");
    lv_obj_set_style_text_font(lbl_later, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_later);
    lv_obj_add_event_cb(btn_later, [](lv_event_t *e) {
        if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("[SettingsGeneral] Later button clicked - axis configuration will apply on next restart");
            lv_obj_del((lv_obj_t*)lv_event_get_user_data(e));
        }
    }, LV_EVENT_CLICKED, backdrop);
}