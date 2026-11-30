#include "ui/tabs/ui_tab_settings.h"
#include "ui/tabs/settings/ui_tab_settings_general.h"
#include "ui/tabs/settings/ui_tab_settings_backup.h"
#include "ui/tabs/settings/ui_tab_settings_power.h"
#include "ui/tabs/settings/ui_tab_settings_jog.h"
#include "ui/tabs/settings/ui_tab_settings_probe.h"
#include "ui/tabs/settings/ui_tab_settings_wcs.h"
#include "ui/tabs/settings/ui_tab_settings_about.h"
#include "ui/ui_theme.h"
#include "config.h"

void UITabSettings::create(lv_obj_t *tab) {
    // Remove padding from the tab itself
    lv_obj_set_style_pad_all(tab, 0, 0);
    
    // Create main content container
    lv_obj_t *content = lv_obj_create(tab);
    lv_obj_set_size(content, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(content, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_pad_all(content, 0, 0);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);

    // Create vertical tabview on the left side
    lv_obj_t *sub_tabview = lv_tabview_create(content);
    lv_obj_set_size(sub_tabview, lv_pct(100), lv_pct(100));
    lv_obj_set_pos(sub_tabview, 0, 0);
    lv_tabview_set_tab_bar_position(sub_tabview, LV_DIR_LEFT);
#ifdef HARDWARE_WAVESHARE_P4_7B
    lv_tabview_set_tab_bar_size(sub_tabview, 190);
    const lv_font_t *subtab_font = &lv_font_montserrat_24;
    const int subtab_pad = 10;
#else
    lv_tabview_set_tab_bar_size(sub_tabview, 120);
    const lv_font_t *subtab_font = &lv_font_montserrat_18;
    const int subtab_pad = 5;
#endif
    
    // Disable swiping between tabs by disabling scrolling on the content
    lv_obj_t *sub_content = lv_tabview_get_content(sub_tabview);
    lv_obj_clear_flag(sub_content, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(sub_content, 0, 0);
    
    // Style the sub-tabview
    lv_obj_set_style_bg_color(sub_tabview, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_pad_all(sub_tabview, 0, 0);
    
    // Get tab bar and remove all padding/spacing
    lv_obj_t *tab_bar = lv_tabview_get_tab_bar(sub_tabview);
    lv_obj_set_style_pad_all(tab_bar, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(tab_bar, 0, LV_PART_ITEMS);
    lv_obj_set_style_pad_row(tab_bar, 0, 0);
    lv_obj_set_style_pad_column(tab_bar, 0, 0);
    lv_obj_set_style_text_font(tab_bar, subtab_font, 0);
    lv_obj_set_style_bg_color(tab_bar, UITheme::BG_DARKER, 0);

    // Also ensure the content area has no padding
    lv_obj_set_style_pad_all(lv_tabview_get_content(sub_tabview), 0, 0);
    
    // Style tab buttons (inactive)
    lv_obj_set_style_bg_color(sub_tabview, UITheme::BG_MEDIUM, LV_PART_ITEMS);
    lv_obj_set_style_text_color(sub_tabview, UITheme::TEXT_MEDIUM, LV_PART_ITEMS);
    lv_obj_set_style_border_width(sub_tabview, 0, LV_PART_ITEMS);
    lv_obj_set_style_text_font(sub_tabview, subtab_font, LV_PART_ITEMS);
    
    // Style tab buttons (active/checked)
    lv_style_selector_t active_tab_selector = static_cast<lv_style_selector_t>(LV_PART_ITEMS) |
                                              static_cast<lv_style_selector_t>(LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(sub_tabview, UITheme::ACCENT_SECONDARY, active_tab_selector);
    lv_obj_set_style_text_color(sub_tabview, lv_color_white(), active_tab_selector);

    // Add sub-tabs
    lv_obj_t *general_tab = lv_tabview_add_tab(sub_tabview, "General");
    lv_obj_t *backup_tab = lv_tabview_add_tab(sub_tabview, "Backup");
    lv_obj_t *power_tab = lv_tabview_add_tab(sub_tabview, "Power");
    lv_obj_t *jog_tab = lv_tabview_add_tab(sub_tabview, "Jog");
    lv_obj_t *probe_tab = lv_tabview_add_tab(sub_tabview, "Probe");
    lv_obj_t *wcs_tab = lv_tabview_add_tab(sub_tabview, "WCS");
    lv_obj_t *about_tab = lv_tabview_add_tab(sub_tabview, "About");
    
    // Disable scrolling on sub-tabs
    lv_obj_clear_flag(general_tab, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(backup_tab, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(power_tab, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(jog_tab, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(probe_tab, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(wcs_tab, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(about_tab, LV_OBJ_FLAG_SCROLLABLE);
    
    // Set background for sub-tabs
    lv_obj_set_style_bg_color(general_tab, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_bg_color(backup_tab, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_bg_color(power_tab, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_bg_color(jog_tab, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_bg_color(probe_tab, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_bg_color(wcs_tab, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_bg_color(about_tab, UITheme::BG_MEDIUM, 0);
    
    // Add padding to all sub-tabs
    lv_obj_set_style_pad_all(general_tab, subtab_pad, 0);
    lv_obj_set_style_pad_all(backup_tab, subtab_pad, 0);
    lv_obj_set_style_pad_all(power_tab, subtab_pad, 0);
    lv_obj_set_style_pad_all(jog_tab, subtab_pad, 0);
    lv_obj_set_style_pad_all(probe_tab, subtab_pad, 0);
    lv_obj_set_style_pad_all(wcs_tab, subtab_pad, 0);
    lv_obj_set_style_pad_all(about_tab, subtab_pad, 0);

    // Get the actual tab buttons and style them directly with the teal accent color
    uint32_t tab_count = lv_obj_get_child_count(tab_bar);
    for (uint32_t i = 0; i < tab_count; i++) {
        lv_obj_t *btn = lv_obj_get_child(tab_bar, i);
        if (btn) {
            // Inactive state
            lv_obj_set_style_bg_color(btn, UITheme::BG_MEDIUM, 0);
            lv_obj_set_style_text_color(btn, UITheme::TEXT_MEDIUM, 0);
            
            // Checked/Active state - teal color scheme
            lv_obj_set_style_bg_color(btn, UITheme::ACCENT_SECONDARY, LV_STATE_CHECKED);
            lv_obj_set_style_text_color(btn, lv_color_white(), LV_STATE_CHECKED);
            
            // Set border on right side only (indicator pointing toward content)
            lv_obj_set_style_border_color(btn, UITheme::ACCENT_SECONDARY, LV_STATE_CHECKED);
            lv_obj_set_style_border_width(btn, 0, LV_STATE_CHECKED);
            lv_obj_set_style_border_side(btn, LV_BORDER_SIDE_RIGHT, LV_STATE_CHECKED);
            lv_obj_set_style_border_width(btn, 4, LV_STATE_CHECKED);
        }
    }
    
    // Add tab change event handler to close keyboards when switching tabs
    lv_obj_add_event_cb(sub_tabview, [](lv_event_t *e) {
        UITabSettingsJog::hideKeyboard();
        UITabSettingsProbe::hideKeyboard();
        UITabSettingsWCS::hideKeyboard();
    }, LV_EVENT_VALUE_CHANGED, nullptr);
    
    // Delegate creation to subtab modules
    createGeneralTab(general_tab);
    createBackupTab(backup_tab);
    createPowerTab(power_tab);
    createJogTab(jog_tab);
    createProbeTab(probe_tab);
    createWCSTab(wcs_tab);
    createAboutTab(about_tab);
}

void UITabSettings::createGeneralTab(lv_obj_t *tab) {
    UITabSettingsGeneral::create(tab);
}

void UITabSettings::createBackupTab(lv_obj_t *tab) {
    UITabSettingsBackup::create(tab);
}

void UITabSettings::createPowerTab(lv_obj_t *tab) {
    UITabSettingsPower::create(tab);
}

void UITabSettings::createJogTab(lv_obj_t *tab) {
    UITabSettingsJog::create(tab);
}

void UITabSettings::createProbeTab(lv_obj_t *tab) {
    UITabSettingsProbe::create(tab);
}

void UITabSettings::createWCSTab(lv_obj_t *tab) {
    UITabSettingsWCS::create(tab);
}

void UITabSettings::createAboutTab(lv_obj_t *tab) {
    UITabSettingsAbout::create(tab);
}