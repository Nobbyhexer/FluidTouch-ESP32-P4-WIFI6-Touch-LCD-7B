#include "ui/ui_machine_select.h"
#include "ui/ui_common.h"
#include "ui/ui_tabs.h"
#include "ui/ui_theme.h"
#include "core/power_manager.h"
#include "network/fluidnc_client.h"
#include "network/espnow_crypto.h"
#include "config.h"
#include <Preferences.h>

// Static member initialization
lv_obj_t *UIMachineSelect::screen = nullptr;
lv_display_t *UIMachineSelect::display = nullptr;
MachineConfig UIMachineSelect::machines[MAX_MACHINES];
bool UIMachineSelect::edit_mode = false;
lv_obj_t *UIMachineSelect::edit_mode_button = nullptr;
lv_obj_t *UIMachineSelect::list_container = nullptr;
lv_obj_t *UIMachineSelect::machine_buttons[MAX_MACHINES] = {nullptr};
lv_obj_t *UIMachineSelect::edit_buttons[MAX_MACHINES] = {nullptr};
lv_obj_t *UIMachineSelect::move_up_buttons[MAX_MACHINES] = {nullptr};
lv_obj_t *UIMachineSelect::move_down_buttons[MAX_MACHINES] = {nullptr};
lv_obj_t *UIMachineSelect::delete_buttons[MAX_MACHINES] = {nullptr};
lv_obj_t *UIMachineSelect::add_button = nullptr;
lv_obj_t *UIMachineSelect::config_dialog = nullptr;
lv_obj_t *UIMachineSelect::dialog_content = nullptr;
lv_obj_t *UIMachineSelect::keyboard = nullptr;
int UIMachineSelect::editing_index = -1;
lv_obj_t *UIMachineSelect::ta_name = nullptr;
lv_obj_t *UIMachineSelect::ta_ssid = nullptr;
lv_obj_t *UIMachineSelect::ta_password = nullptr;
lv_obj_t *UIMachineSelect::ta_url = nullptr;
lv_obj_t *UIMachineSelect::ta_port = nullptr;
lv_obj_t *UIMachineSelect::dd_connection_type = nullptr;
lv_obj_t *UIMachineSelect::ta_baud_rate = nullptr;
lv_obj_t *UIMachineSelect::baud_rate_container = nullptr;
lv_obj_t *UIMachineSelect::lbl_ssid = nullptr;
lv_obj_t *UIMachineSelect::lbl_url = nullptr;
lv_obj_t *UIMachineSelect::lbl_password = nullptr;
lv_obj_t *UIMachineSelect::lbl_port = nullptr;
lv_obj_t *UIMachineSelect::sw_autoload = nullptr;
bool UIMachineSelect::autoload_touched = false;
bool UIMachineSelect::baud_touched = false;

static uint32_t defaultBaud(ConnectionType type) {
    return type == CONN_UART ? 1000000 : 115200;
}

static bool setting_baud = false;

static void setBaudText(lv_obj_t *ta, uint32_t baud) {
    char baud_str[12];
    snprintf(baud_str, sizeof(baud_str), "%lu", (unsigned long)baud);
    setting_baud = true;
    lv_textarea_set_text(ta, baud_str);
    setting_baud = false;
}

lv_obj_t *UIMachineSelect::espnow_panel = nullptr;
lv_obj_t *UIMachineSelect::lbl_espnow_status = nullptr;
lv_obj_t *UIMachineSelect::lbl_espnow_hint = nullptr;
lv_obj_t *UIMachineSelect::btn_espnow_pair = nullptr;
lv_obj_t *UIMachineSelect::lbl_espnow_pair = nullptr;
lv_timer_t *UIMachineSelect::espnow_timer = nullptr;
EspNowPairing UIMachineSelect::new_pairing = {};
bool UIMachineSelect::has_new_pairing = false;
bool UIMachineSelect::espnow_pairing = false;
bool UIMachineSelect::espnow_pair_failed = false;
lv_obj_t *UIMachineSelect::delete_dialog = nullptr;
int UIMachineSelect::deleting_index = -1;

#ifdef HARDWARE_ADVANCE
static const ConnectionType CONNECTION_OPTIONS[] = {CONN_WIFI, CONN_UART, CONN_USB_CDC, CONN_ESPNOW};
static const char *CONNECTION_OPTION_TEXT = "WiFi\nUART\nUSB CDC\nESP-NOW";
#else
static const ConnectionType CONNECTION_OPTIONS[] = {CONN_WIFI, CONN_USB_CDC, CONN_ESPNOW};
static const char *CONNECTION_OPTION_TEXT = "WiFi\nUSB CDC\nESP-NOW";
#endif
static const uint16_t CONNECTION_OPTION_COUNT = sizeof(CONNECTION_OPTIONS) / sizeof(CONNECTION_OPTIONS[0]);

void UIMachineSelect::show(lv_display_t *disp) {
    display = disp;
    Serial.println("UIMachineSelect: Creating machine selection screen (1024x600 native)");

    edit_mode = false;
    MachineConfigManager::loadMachines(machines);

    screen = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(screen, UITheme::BG_DARK, 0);

    // Title
    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "Select Machine");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 20, 18);

    // Button container for right-aligned buttons
    lv_obj_t *btn_container = lv_obj_create(screen);
    lv_obj_set_size(btn_container, LV_SIZE_CONTENT, 52);
    lv_obj_align(btn_container, LV_ALIGN_TOP_RIGHT, -20, 12);
    lv_obj_set_flex_flow(btn_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(btn_container, 0, 0);
    lv_obj_set_style_pad_column(btn_container, 10, 0);
    lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_container, 0, 0);

    // Add Machine button
    add_button = lv_btn_create(btn_container);
    lv_obj_set_size(add_button, 145, 52);
    lv_obj_set_style_bg_color(add_button, UITheme::BTN_PLAY, 0);
    lv_obj_add_event_cb(add_button, onAddMachine, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_flag(add_button, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(add_button, LV_OBJ_FLAG_FLOATING);

    lv_obj_t *add_label = lv_label_create(add_button);
    lv_label_set_text(add_label, LV_SYMBOL_PLUS " Add");
    lv_obj_set_style_text_font(add_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(add_label, lv_color_white(), 0);
    lv_obj_center(add_label);

    // Edit Mode toggle button
    edit_mode_button = lv_btn_create(btn_container);
    lv_obj_set_size(edit_mode_button, 145, 52);
    lv_obj_set_style_bg_color(edit_mode_button, UITheme::ACCENT_SECONDARY, 0);
    lv_obj_add_event_cb(edit_mode_button, onEditModeToggle, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *edit_mode_label = lv_label_create(edit_mode_button);
    lv_label_set_text(edit_mode_label, LV_SYMBOL_EDIT " Edit");
    lv_obj_set_style_text_font(edit_mode_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(edit_mode_label, lv_color_white(), 0);
    lv_obj_center(edit_mode_label);

    // Power Off button
    if (PowerManager::isEnabled()) {
        lv_obj_t *power_off_btn = lv_btn_create(btn_container);
        lv_obj_set_size(power_off_btn, 120, 52);
        lv_obj_set_style_bg_color(power_off_btn, lv_color_hex(0xB43000), 0);
        lv_obj_add_event_cb(power_off_btn, [](lv_event_t *e) {
            UICommon::showPowerOffConfirmDialog();
        }, LV_EVENT_CLICKED, nullptr);

        lv_obj_t *power_off_label = lv_label_create(power_off_btn);
        lv_label_set_text(power_off_label, LV_SYMBOL_POWER);
        lv_obj_set_style_text_font(power_off_label, &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_color(power_off_label, lv_color_white(), 0);
        lv_obj_center(power_off_label);
    }

    // Machine list container (volle Breite/Höhe für 1024x600: 984x505)
    list_container = lv_obj_create(screen);
    lv_obj_set_size(list_container, SCREEN_WIDTH - 40, SCREEN_HEIGHT - 95);
    lv_obj_set_style_bg_color(list_container, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_width(list_container, 1, 0);
    lv_obj_set_style_border_color(list_container, UITheme::BORDER_MEDIUM, 0);
    lv_obj_set_style_pad_all(list_container, 20, 0);
    lv_obj_align(list_container, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_clear_flag(list_container, LV_OBJ_FLAG_SCROLLABLE);

    refreshMachineList();
    lv_scr_load(screen);

    if (!MachineConfigManager::hasConfiguredMachines()) {
        Serial.println("UIMachineSelect: No machines configured, showing Add Machine dialog");
        lv_timer_t *timer = lv_timer_create([](lv_timer_t *t) {
            onAddMachine(nullptr);
            lv_timer_del(t);
        }, 100, nullptr);
        lv_timer_set_repeat_count(timer, 1);
    }

    Serial.println("UIMachineSelect: Machine selection screen displayed");
}

void UIMachineSelect::hide() {
    if (screen) {
        lv_obj_del(screen);
        screen = nullptr;
    }
}

void UIMachineSelect::refreshMachineList() {
    Serial.println("UIMachineSelect::refreshMachineList: Starting refresh");
    lv_obj_clean(list_container);

    int configured_count = getConfiguredMachineCount();
    Serial.printf("UIMachineSelect: Found %d configured machines\n", configured_count);

    for (int i = 0; i < MAX_MACHINES; i++) {
        Serial.printf("  Machine %d: is_configured=%d, name='%s'\n",
                     i, machines[i].is_configured, machines[i].name);
    }

    if (edit_mode && configured_count < MAX_MACHINES) {
        lv_obj_clear_flag(add_button, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(add_button, LV_OBJ_FLAG_FLOATING);
    } else {
        lv_obj_add_flag(add_button, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(add_button, LV_OBJ_FLAG_FLOATING);
    }

    lv_obj_update_layout(lv_obj_get_parent(add_button));

    const int usable_w = (SCREEN_WIDTH - 40) - 40;   // 944px bei 1024
    const int usable_h = (SCREEN_HEIGHT - 95) - 40;  // 465px bei 600

    if (edit_mode) {
        lv_obj_set_layout(list_container, LV_LAYOUT_NONE);

        const int ctrl_size = 64;
        const int gap = 8;
        const int name_btn_w = usable_w - (4 * ctrl_size + 4 * gap);

        int displayed_index = 0;
        for (int i = 0; i < MAX_MACHINES; i++) {
            if (machines[i].is_configured) {
                int y_pos = displayed_index * (ctrl_size + 10);

                machine_buttons[i] = lv_btn_create(list_container);
                lv_obj_set_size(machine_buttons[i], name_btn_w, ctrl_size);
                lv_obj_set_pos(machine_buttons[i], 0, y_pos);
                lv_obj_set_style_bg_color(machine_buttons[i], UITheme::ACCENT_PRIMARY, 0);
                lv_obj_set_style_bg_color(machine_buttons[i], UITheme::ACCENT_SECONDARY, LV_STATE_PRESSED);

                lv_obj_t *label = lv_label_create(machine_buttons[i]);
                const char *symbol = connectionIsWireless(machines[i].connection_type) ? LV_SYMBOL_WIFI : LV_SYMBOL_USB;
                String text = String(symbol) + " " + String(machines[i].name);
                lv_label_set_text(label, text.c_str());
                lv_obj_set_style_text_font(label, &lv_font_montserrat_24, 0);
                lv_obj_set_style_text_color(label, lv_color_white(), 0);
                lv_obj_align(label, LV_ALIGN_LEFT_MID, 14, 0);

                int x_cursor = name_btn_w + gap;

                move_up_buttons[i] = lv_btn_create(list_container);
                lv_obj_set_size(move_up_buttons[i], ctrl_size, ctrl_size);
                lv_obj_set_pos(move_up_buttons[i], x_cursor, y_pos);
                lv_obj_set_style_bg_color(move_up_buttons[i], UITheme::BG_BUTTON, 0);
                lv_obj_add_event_cb(move_up_buttons[i], onMoveUpMachine, LV_EVENT_CLICKED, (void*)(intptr_t)i);
                if (displayed_index == 0) {
                    lv_obj_add_state(move_up_buttons[i], LV_STATE_DISABLED);
                }
                lv_obj_t *up_label = lv_label_create(move_up_buttons[i]);
                lv_label_set_text(up_label, LV_SYMBOL_UP);
                lv_obj_set_style_text_font(up_label, &lv_font_montserrat_22, 0);
                lv_obj_center(up_label);

                x_cursor += ctrl_size + gap;
                move_down_buttons[i] = lv_btn_create(list_container);
                lv_obj_set_size(move_down_buttons[i], ctrl_size, ctrl_size);
                lv_obj_set_pos(move_down_buttons[i], x_cursor, y_pos);
                lv_obj_set_style_bg_color(move_down_buttons[i], UITheme::BG_BUTTON, 0);
                lv_obj_add_event_cb(move_down_buttons[i], onMoveDownMachine, LV_EVENT_CLICKED, (void*)(intptr_t)i);
                if (displayed_index == configured_count - 1) {
                    lv_obj_add_state(move_down_buttons[i], LV_STATE_DISABLED);
                }
                lv_obj_t *down_label = lv_label_create(move_down_buttons[i]);
                lv_label_set_text(down_label, LV_SYMBOL_DOWN);
                lv_obj_set_style_text_font(down_label, &lv_font_montserrat_22, 0);
                lv_obj_center(down_label);

                x_cursor += ctrl_size + gap;
                edit_buttons[i] = lv_btn_create(list_container);
                lv_obj_set_size(edit_buttons[i], ctrl_size, ctrl_size);
                lv_obj_set_pos(edit_buttons[i], x_cursor, y_pos);
                lv_obj_set_style_bg_color(edit_buttons[i], UITheme::ACCENT_SECONDARY, 0);
                lv_obj_add_event_cb(edit_buttons[i], onEditMachine, LV_EVENT_CLICKED, (void*)(intptr_t)i);
                lv_obj_t *edit_label = lv_label_create(edit_buttons[i]);
                lv_label_set_text(edit_label, LV_SYMBOL_EDIT);
                lv_obj_set_style_text_font(edit_label, &lv_font_montserrat_22, 0);
                lv_obj_center(edit_label);

                x_cursor += ctrl_size + gap;
                delete_buttons[i] = lv_btn_create(list_container);
                lv_obj_set_size(delete_buttons[i], ctrl_size, ctrl_size);
                lv_obj_set_pos(delete_buttons[i], x_cursor, y_pos);
                lv_obj_set_style_bg_color(delete_buttons[i], UITheme::STATE_ALARM, 0);
                lv_obj_add_event_cb(delete_buttons[i], onDeleteMachine, LV_EVENT_CLICKED, (void*)(intptr_t)i);
                lv_obj_t *del_label = lv_label_create(delete_buttons[i]);
                lv_label_set_text(del_label, LV_SYMBOL_TRASH);
                lv_obj_set_style_text_font(del_label, &lv_font_montserrat_20, 0);
                lv_obj_center(del_label);

                displayed_index++;
            }
        }
    } else {
        Serial.println("UIMachineSelect: NORMAL MODE - creating machine buttons");

        lv_obj_set_flex_flow(list_container, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_flex_align(list_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_style_pad_gap(list_container, 20, 0);

        const int card_w = (usable_w - 22) / 2;  // 2 Spalten
        const int card_h = (usable_h - 22) / 2;  // 2 Zeilen

        for (int i = 0; i < MAX_MACHINES; i++) {
            if (machines[i].is_configured) {
                Serial.printf("  Creating button for machine %d: %s\n", i, machines[i].name);

                machine_buttons[i] = lv_btn_create(list_container);
                lv_obj_set_size(machine_buttons[i], card_w, card_h);
                lv_obj_set_style_bg_color(machine_buttons[i], UITheme::ACCENT_PRIMARY, 0);
                lv_obj_set_style_bg_color(machine_buttons[i], UITheme::ACCENT_SECONDARY, LV_STATE_PRESSED);
                lv_obj_add_event_cb(machine_buttons[i], onMachineSelected, LV_EVENT_CLICKED, (void*)(intptr_t)i);
                lv_obj_set_style_pad_all(machine_buttons[i], 22, 0);

                // Machine name (groß, reines Weiß für maximalen Kontrast)
                lv_obj_t *name_label = lv_label_create(machine_buttons[i]);
                lv_label_set_text(name_label, machines[i].name);
                lv_obj_set_style_text_font(name_label, &lv_font_montserrat_40, 0);
                lv_obj_set_style_text_color(name_label, lv_color_white(), 0);
                lv_label_set_long_mode(name_label, LV_LABEL_LONG_WRAP);
                lv_obj_set_width(name_label, card_w - 44);
                lv_obj_align(name_label, LV_ALIGN_TOP_LEFT, 0, 0);

                // Connection / SSID (Weiß für klaren Kontrast auf blauem Grund)
                lv_obj_t *connection_label = lv_label_create(machine_buttons[i]);
                String connection_text;
                if (machines[i].connection_type == CONN_WIFI) {
                    connection_text = String(LV_SYMBOL_WIFI) + " " + String(machines[i].ssid);
                } else if (machines[i].connection_type == CONN_UART) {
                    connection_text = String(LV_SYMBOL_USB) + " UART";
                } else if (machines[i].connection_type == CONN_USB_CDC) {
                    connection_text = String(LV_SYMBOL_USB) + " USB CDC";
                } else if (machines[i].connection_type == CONN_ESPNOW) {
                    connection_text = String(LV_SYMBOL_WIFI) + " ESP-NOW";
                } else {
                    connection_text = String(LV_SYMBOL_USB) + " Wired";
                }
                lv_label_set_text(connection_label, connection_text.c_str());
                lv_obj_set_style_text_font(connection_label, &lv_font_montserrat_26, 0);
                lv_obj_set_style_text_color(connection_label, lv_color_white(), 0);
                lv_obj_align(connection_label, LV_ALIGN_BOTTOM_LEFT, 0, -38);

                // URL / IP / Baud (sehr helles Grau für gute Lesbarkeit)
                lv_obj_t *url_label = lv_label_create(machine_buttons[i]);
                char url_text[128];
                if (machines[i].connection_type == CONN_ESPNOW) {
                    const EspNowPairing &pairing = machines[i].espnow_pairing;
                    snprintf(url_text, sizeof(url_text), "%s",
                             espnowIsPaired(pairing) ? pairing.hostname : "Not paired");
                } else if (connectionIsSerial(machines[i].connection_type)) {
                    snprintf(url_text, sizeof(url_text), "%lu baud",
                             (unsigned long)machines[i].uart_baud_rate);
                } else {
                    snprintf(url_text, sizeof(url_text), "%s:%d",
                            machines[i].fluidnc_url, machines[i].websocket_port);
                }
                lv_label_set_text(url_label, url_text);
                lv_obj_set_style_text_font(url_label, &lv_font_montserrat_24, 0);
                lv_obj_set_style_text_color(url_label, lv_color_hex(0xE8E8E8), 0);
                lv_obj_align(url_label, LV_ALIGN_BOTTOM_LEFT, 0, 0);

                move_up_buttons[i] = nullptr;
                move_down_buttons[i] = nullptr;
                edit_buttons[i] = nullptr;
                delete_buttons[i] = nullptr;
            }
        }
    }
}

int UIMachineSelect::getConfiguredMachineCount() {
    int count = 0;
    for (int i = 0; i < MAX_MACHINES; i++) {
        if (machines[i].is_configured) {
            count++;
        }
    }
    return count;
}

void UIMachineSelect::swapMachines(int index1, int index2) {
    if (index1 < 0 || index1 >= MAX_MACHINES || index2 < 0 || index2 >= MAX_MACHINES) {
        return;
    }
    if (!machines[index1].is_configured || !machines[index2].is_configured) {
        return;
    }

    MachineConfig temp = machines[index1];
    machines[index1] = machines[index2];
    machines[index2] = temp;

    MachineConfigManager::saveMachines(machines);

    int selected = MachineConfigManager::getSelectedMachineIndex();
    if (selected == index1) {
        MachineConfigManager::setSelectedMachineIndex(index2);
    } else if (selected == index2) {
        MachineConfigManager::setSelectedMachineIndex(index1);
    }

    refreshMachineList();
}

void UIMachineSelect::onMoveUpMachine(lv_event_t *e) {
    int index = (int)(intptr_t)lv_event_get_user_data(e);
    int prev_index = -1;
    for (int i = index - 1; i >= 0; i--) {
        if (machines[i].is_configured) {
            prev_index = i;
            break;
        }
    }
    if (prev_index >= 0) {
        swapMachines(index, prev_index);
    }
}

void UIMachineSelect::onMoveDownMachine(lv_event_t *e) {
    int index = (int)(intptr_t)lv_event_get_user_data(e);
    int next_index = -1;
    for (int i = index + 1; i < MAX_MACHINES; i++) {
        if (machines[i].is_configured) {
            next_index = i;
            break;
        }
    }
    if (next_index >= 0) {
        swapMachines(index, next_index);
    }
}

void UIMachineSelect::onEditModeToggle(lv_event_t *e) {
    edit_mode = !edit_mode;
    lv_obj_t *label = lv_obj_get_child(edit_mode_button, 0);
    if (edit_mode) {
        lv_label_set_text(label, LV_SYMBOL_CLOSE " Done");
        lv_obj_set_style_bg_color(edit_mode_button, UITheme::BTN_PLAY, 0);
    } else {
        lv_label_set_text(label, LV_SYMBOL_EDIT " Edit");
        lv_obj_set_style_bg_color(edit_mode_button, UITheme::ACCENT_SECONDARY, 0);
    }
    refreshMachineList();
}

void UIMachineSelect::onMachineSelected(lv_event_t *e) {
    int index = (int)(intptr_t)lv_event_get_user_data(e);
    Serial.printf("UIMachineSelect: Machine selected: %s (index %d)\n", machines[index].name, index);

    if (machines[index].connection_type == CONN_WIFI && strlen(machines[index].password) == 0) {
        lv_obj_t *backdrop = lv_obj_create(lv_layer_top());
        lv_obj_set_size(backdrop, SCREEN_WIDTH, SCREEN_HEIGHT);
        lv_obj_set_style_bg_color(backdrop, lv_color_hex(0x000000), 0);
        lv_obj_set_style_bg_opa(backdrop, LV_OPA_50, 0);
        lv_obj_set_style_border_width(backdrop, 0, 0);
        lv_obj_clear_flag(backdrop, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_center(backdrop);

        lv_obj_t *dialog = lv_obj_create(backdrop);
        lv_obj_set_size(dialog, 640, 320);
        lv_obj_center(dialog);
        lv_obj_set_style_bg_color(dialog, UITheme::BG_MEDIUM, 0);
        lv_obj_set_style_border_width(dialog, 3, 0);
        lv_obj_set_style_border_color(dialog, UITheme::STATE_ALARM, 0);
        lv_obj_set_style_pad_all(dialog, 20, 0);
        lv_obj_clear_flag(dialog, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t *title = lv_label_create(dialog);
        lv_label_set_text(title, LV_SYMBOL_WARNING " WiFi Password Required");
        lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_color(title, UITheme::STATE_ALARM, 0);
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);

        lv_obj_t *message = lv_label_create(dialog);
        char msg[256];
        snprintf(msg, sizeof(msg),
            "Machine: %s\n\n"
            "This machine requires a WiFi password\n"
            "but none is configured.\n\n"
            "Please edit the machine configuration and set the\n"
            "WiFi password before attempting to connect.",
            machines[index].name);
        lv_label_set_text(message, msg);
        lv_obj_set_style_text_font(message, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(message, UITheme::TEXT_LIGHT, 0);
        lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(message, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(message, 600);
        lv_obj_align(message, LV_ALIGN_TOP_MID, 0, 50);

        lv_obj_t *btn_container = lv_obj_create(dialog);
        lv_obj_set_size(btn_container, 600, 60);
        lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(btn_container, 0, 0);
        lv_obj_set_style_pad_all(btn_container, 0, 0);
        lv_obj_align(btn_container, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_clear_flag(btn_container, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t *btn_ok = lv_button_create(btn_container);
        lv_obj_set_size(btn_ok, 180, 50);
        lv_obj_center(btn_ok);
        lv_obj_set_style_bg_color(btn_ok, UITheme::BTN_PLAY, 0);
        lv_obj_t *lbl_ok = lv_label_create(btn_ok);
        lv_label_set_text(lbl_ok, "OK");
        lv_obj_set_style_text_font(lbl_ok, &lv_font_montserrat_18, 0);
        lv_obj_center(lbl_ok);
        lv_obj_add_event_cb(btn_ok, [](lv_event_t *e) {
            if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
                lv_obj_del((lv_obj_t*)lv_event_get_user_data(e));
            }
        }, LV_EVENT_CLICKED, backdrop);

        return;
    }

    MachineConfigManager::setSelectedMachineIndex(index);
    UICommon::createMainUI();
    hide();
}

void UIMachineSelect::onEditMachine(lv_event_t *e) {
    int index = (int)(intptr_t)lv_event_get_user_data(e);
    showConfigDialog(index);
}

void UIMachineSelect::onAddMachine(lv_event_t *e) {
    int index = -1;
    for (int i = 0; i < MAX_MACHINES; i++) {
        if (!machines[i].is_configured) {
            index = i;
            break;
        }
    }
    if (index >= 0) {
        showConfigDialog(index);
    }
}

void UIMachineSelect::onDeleteMachine(lv_event_t *e) {
    int index = (int)(intptr_t)lv_event_get_user_data(e);
    showDeleteConfirmDialog(index);
}

void UIMachineSelect::onDeleteConfirm(lv_event_t *e) {
    MachineConfigManager::deleteMachine(deleting_index);
    MachineConfigManager::loadMachines(machines);
    hideDeleteConfirmDialog();
    refreshMachineList();
}

void UIMachineSelect::onDeleteCancel(lv_event_t *e) {
    hideDeleteConfirmDialog();
}

void UIMachineSelect::onConfigSave(lv_event_t *e) {
    const char *name = lv_textarea_get_text(ta_name);
    const char *ssid = lv_textarea_get_text(ta_ssid);
    const char *password = lv_textarea_get_text(ta_password);
    const char *url = lv_textarea_get_text(ta_url);
    const char *port_str = lv_textarea_get_text(ta_port);

    if (strlen(name) == 0) {
        Serial.println("UIMachineSelect: Machine name required");
        return;
    }

    MachineConfig config;
    if (editing_index >= 0 && editing_index < MAX_MACHINES && machines[editing_index].is_configured) {
        config = machines[editing_index];
    }
    strncpy(config.name, name, sizeof(config.name) - 1);
    config.connection_type = selectedConnectionType();
    if (has_new_pairing) {
        config.espnow_pairing = new_pairing;
    }
    strncpy(config.ssid, ssid, sizeof(config.ssid) - 1);
    strncpy(config.password, password, sizeof(config.password) - 1);
    strncpy(config.fluidnc_url, url, sizeof(config.fluidnc_url) - 1);
    config.websocket_port = atoi(port_str);
    if (config.websocket_port == 0) config.websocket_port = 80;
    if (ta_baud_rate) {
        uint32_t baud = (uint32_t)atol(lv_textarea_get_text(ta_baud_rate));
        config.uart_baud_rate = (baud > 0) ? baud : defaultBaud(config.connection_type);
    }
    config.is_configured = true;

    MachineConfigManager::saveMachine(editing_index, config);
    MachineConfigManager::loadMachines(machines);

    Preferences sys_prefs;
    sys_prefs.begin(PREFS_SYSTEM_NAMESPACE, false);
    if (lv_obj_has_state(sw_autoload, LV_STATE_CHECKED)) {
        sys_prefs.putBool("show_mach_sel", false);
        MachineConfigManager::setSelectedMachineIndex(editing_index);
    } else if (!sys_prefs.getBool("show_mach_sel", true) &&
               MachineConfigManager::getSelectedMachineIndex() == editing_index) {
        sys_prefs.putBool("show_mach_sel", true);
    }
    sys_prefs.end();

    hideConfigDialog();
    refreshMachineList();
}

void UIMachineSelect::onConfigCancel(lv_event_t *e) {
    hideConfigDialog();
}

void UIMachineSelect::onConnectionTypeChanged(lv_event_t *e) {
    updateConnectionFields();
}

void UIMachineSelect::onAutoloadChanged(lv_event_t *e) {
    autoload_touched = true;
}

ConnectionType UIMachineSelect::selectedConnectionType() {
    uint16_t sel = lv_dropdown_get_selected(dd_connection_type);
    return sel < CONNECTION_OPTION_COUNT ? CONNECTION_OPTIONS[sel] : CONN_WIFI;
}

static void setHidden(lv_obj_t *obj, bool hidden) {
    if (!obj) return;
    if (hidden) {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

void UIMachineSelect::updateConnectionFields() {
    ConnectionType type = selectedConnectionType();
    bool is_wifi    = (type == CONN_WIFI);
    bool is_uart    = (type == CONN_UART);
    bool is_usb_cdc = (type == CONN_USB_CDC);
    bool is_espnow  = (type == CONN_ESPNOW);

    lv_obj_t *wifi_fields[] = {lbl_ssid, ta_ssid, lbl_url, ta_url, lbl_password, ta_password, lbl_port, ta_port};
    for (lv_obj_t *obj : wifi_fields) {
        setHidden(obj, !is_wifi);
    }
    setHidden(espnow_panel, !is_espnow);
    if (!is_espnow && espnow_pairing) {
        stopEspNowPairing();
    }
    updateEspNowPanel();

    if (sw_autoload && !autoload_touched && !machines[editing_index].is_configured) {
        if (is_uart || is_usb_cdc) {
            lv_obj_add_state(sw_autoload, LV_STATE_CHECKED);
        } else {
            lv_obj_clear_state(sw_autoload, LV_STATE_CHECKED);
        }
    }

    if (ta_baud_rate && !baud_touched && !machines[editing_index].is_configured && (is_uart || is_usb_cdc)) {
        setBaudText(ta_baud_rate, defaultBaud(type));
    }
    if (baud_rate_container) {
        if (is_uart || is_usb_cdc) {
            lv_obj_clear_flag(baud_rate_container, (lv_obj_flag_t)(LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_FLOATING));
        } else {
            lv_obj_add_flag(baud_rate_container, (lv_obj_flag_t)(LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_FLOATING));
        }
    }
}

void UIMachineSelect::updateEspNowPanel() {
    if (!espnow_panel || lv_obj_has_flag(espnow_panel, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }
    const EspNowPairing *paired = nullptr;
    if (has_new_pairing) {
        paired = &new_pairing;
    } else if (editing_index >= 0 && machines[editing_index].is_configured &&
               espnowIsPaired(machines[editing_index].espnow_pairing)) {
        paired = &machines[editing_index].espnow_pairing;
    }

    char status[96];
    lv_color_t status_color;
    const char *hint;
    const char *button;
    if (espnow_pairing) {
        EspNowLink &link = FluidNCClient::espnowLink();
        if (link.state() == EspNowLink::State::Confirming) {
            snprintf(status, sizeof(status), "FluidNC found, confirming...");
        } else {
            snprintf(status, sizeof(status), "Searching for FluidNC... channel %u", link.channel());
        }
        status_color = UITheme::UI_INFO;
        hint = "On FluidNC, run  $espnow/pair  now\n(in its terminal or WebUI).";
        button = LV_SYMBOL_CLOSE " Cancel";
    } else if (espnow_pair_failed) {
        snprintf(status, sizeof(status), "No FluidNC answered.");
        status_color = UITheme::STATE_ALARM;
        hint = "Check FluidNC is v4.1.0 or later and is\nwithin range, then try again.";
        button = LV_SYMBOL_REFRESH " Pair";
    } else if (paired) {
        snprintf(status, sizeof(status), "Paired with %s (channel %u)", paired->hostname, paired->channel);
        status_color = UITheme::STATE_IDLE;
        hint = has_new_pairing ? "Tap Save to keep this pairing." : "";
        button = LV_SYMBOL_REFRESH " Pair again";
    } else {
        snprintf(status, sizeof(status), "Not paired");
        status_color = UITheme::UI_WARNING;
        hint = "Needs FluidNC v4.1.0 or later. Tap Pair, then run\n$espnow/pair on FluidNC within 60 seconds.";
        button = LV_SYMBOL_REFRESH " Pair";
    }

    lv_label_set_text(lbl_espnow_status, status);
    lv_obj_set_style_text_color(lbl_espnow_status, status_color, 0);
    lv_label_set_text(lbl_espnow_hint, hint);
    setHidden(lbl_espnow_hint, hint[0] == '\0');
    lv_label_set_text(lbl_espnow_pair, button);
    lv_obj_set_style_bg_color(btn_espnow_pair, espnow_pairing ? UITheme::BG_BUTTON : UITheme::ACCENT_PRIMARY, 0);
}

void UIMachineSelect::stopEspNowPairing() {
    if (espnow_pairing) {
        FluidNCClient::espnowLink().cancelPairing();
        espnow_pairing = false;
    }
}

void UIMachineSelect::onEspNowPair(lv_event_t *e) {
    if (espnow_pairing) {
        stopEspNowPairing();
        updateEspNowPanel();
        return;
    }
    EspNowLink &link = FluidNCClient::espnowLink();
    espnow_pair_failed = false;
    if (!link.begin()) {
        lv_label_set_text(lbl_espnow_status, "ESP-NOW radio failed to start");
        lv_obj_set_style_text_color(lbl_espnow_status, UITheme::STATE_ALARM, 0);
        return;
    }
    link.startPairing();
    espnow_pairing = true;
    updateEspNowPanel();
}

void UIMachineSelect::onEspNowTimer(lv_timer_t *timer) {
    if (!espnow_pairing) {
        return;
    }
    EspNowLink &link = FluidNCClient::espnowLink();
    if (link.pairingChanged()) {
        new_pairing = link.pairing();
        has_new_pairing = true;
        espnow_pairing = false;
        link.clearPairing();
    } else if (link.state() != EspNowLink::State::Discovering &&
               link.state() != EspNowLink::State::Confirming) {
        espnow_pairing = false;
        espnow_pair_failed = true;
    }
    updateEspNowPanel();
}

void UIMachineSelect::showConfigDialog(int index) {
    editing_index = index;
    bool is_new = !machines[index].is_configured;
    has_new_pairing = false;
    espnow_pairing = false;
    espnow_pair_failed = false;

    const int dlg_w = SCREEN_WIDTH - 20;   // 1004px bei 1024
    const int dlg_h = SCREEN_HEIGHT - 20;  // 580px bei 600
    const int inner_w = dlg_w - 40;        // 964px

    config_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(config_dialog, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(config_dialog, lv_color_make(0, 0, 0), 0);
    lv_obj_set_style_bg_opa(config_dialog, LV_OPA_70, 0);
    lv_obj_set_style_border_width(config_dialog, 0, 0);
    lv_obj_clear_flag(config_dialog, LV_OBJ_FLAG_SCROLLABLE);

    dialog_content = lv_obj_create(config_dialog);
    lv_obj_set_size(dialog_content, dlg_w, dlg_h);
    lv_obj_center(dialog_content);
    lv_obj_set_style_bg_color(dialog_content, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_color(dialog_content, UITheme::BORDER_MEDIUM, 0);
    lv_obj_set_style_border_width(dialog_content, 2, 0);
    lv_obj_set_layout(dialog_content, LV_LAYOUT_NONE);
    lv_obj_set_style_pad_all(dialog_content, 20, 0);
    lv_obj_clear_flag(dialog_content, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *dlg_title = lv_label_create(dialog_content);
    lv_label_set_text(dlg_title, is_new ? "ADD MACHINE" : "EDIT MACHINE");
    lv_obj_set_style_text_font(dlg_title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(dlg_title, UITheme::TEXT_DISABLED, 0);
    lv_obj_set_pos(dlg_title, 0, 0);
    lv_obj_set_width(dlg_title, inner_w);

    lv_obj_t *fields_container = lv_obj_create(dialog_content);
    lv_obj_set_size(fields_container, inner_w, LV_SIZE_CONTENT);
    lv_obj_set_pos(fields_container, 0, 40);
    lv_obj_set_flex_flow(fields_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(fields_container, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(fields_container, 0, 0);
    lv_obj_set_style_border_width(fields_container, 0, 0);
    lv_obj_set_style_bg_opa(fields_container, LV_OPA_TRANSP, 0);

    // LEFT COLUMN
    lv_obj_t *left_col = lv_obj_create(fields_container);
    lv_obj_set_size(left_col, LV_PCT(64), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(left_col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(left_col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(left_col, 0, 0);
    lv_obj_set_style_pad_gap(left_col, 12, 0);
    lv_obj_set_style_border_width(left_col, 0, 0);
    lv_obj_set_style_bg_opa(left_col, LV_OPA_TRANSP, 0);

    lv_obj_t *lbl_name = lv_label_create(left_col);
    lv_label_set_text(lbl_name, "Name:");
    lv_obj_set_style_text_font(lbl_name, &lv_font_montserrat_20, 0);

    ta_name = lv_textarea_create(left_col);
    lv_obj_set_width(ta_name, LV_PCT(100));
    lv_obj_set_height(ta_name, 48);
    lv_textarea_set_one_line(ta_name, true);
    lv_textarea_set_max_length(ta_name, 31);
    lv_obj_set_style_text_font(ta_name, &lv_font_montserrat_20, 0);
    if (!is_new) lv_textarea_set_text(ta_name, machines[index].name);
    lv_obj_add_event_cb(ta_name, onTextareaFocused, LV_EVENT_FOCUSED, nullptr);

    lbl_ssid = lv_label_create(left_col);
    lv_label_set_text(lbl_ssid, "WiFi SSID:");
    lv_obj_set_style_text_font(lbl_ssid, &lv_font_montserrat_20, 0);

    ta_ssid = lv_textarea_create(left_col);
    lv_obj_set_width(ta_ssid, LV_PCT(100));
    lv_obj_set_height(ta_ssid, 48);
    lv_textarea_set_one_line(ta_ssid, true);
    lv_textarea_set_max_length(ta_ssid, 32);
    lv_obj_set_style_text_font(ta_ssid, &lv_font_montserrat_20, 0);
    if (!is_new) lv_textarea_set_text(ta_ssid, machines[index].ssid);
    lv_obj_add_event_cb(ta_ssid, onTextareaFocused, LV_EVENT_FOCUSED, nullptr);

    lbl_url = lv_label_create(left_col);
    lv_label_set_text(lbl_url, "FluidNC URL:");
    lv_obj_set_style_text_font(lbl_url, &lv_font_montserrat_20, 0);

    ta_url = lv_textarea_create(left_col);
    lv_obj_set_width(ta_url, LV_PCT(100));
    lv_obj_set_height(ta_url, 48);
    lv_textarea_set_one_line(ta_url, true);
    lv_textarea_set_max_length(ta_url, 127);
    lv_obj_set_style_text_font(ta_url, &lv_font_montserrat_20, 0);
    if (!is_new) {
        lv_textarea_set_text(ta_url, machines[index].fluidnc_url);
    } else {
        lv_textarea_set_text(ta_url, "fluidnc.local");
    }
    lv_obj_add_event_cb(ta_url, onTextareaFocused, LV_EVENT_FOCUSED, nullptr);

    // ESP-NOW pairing panel
    espnow_panel = lv_obj_create(left_col);
    lv_obj_set_size(espnow_panel, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(espnow_panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(espnow_panel, 0, 0);
    lv_obj_set_style_pad_top(espnow_panel, 10, 0);
    lv_obj_set_style_pad_gap(espnow_panel, 12, 0);
    lv_obj_set_style_border_width(espnow_panel, 0, 0);
    lv_obj_set_style_bg_opa(espnow_panel, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(espnow_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(espnow_panel, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *lbl_espnow_title = lv_label_create(espnow_panel);
    lv_label_set_text(lbl_espnow_title, "ESP-NOW PAIRING");
    lv_obj_set_style_text_font(lbl_espnow_title, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(lbl_espnow_title, UITheme::TEXT_DISABLED, 0);

    lbl_espnow_status = lv_label_create(espnow_panel);
    lv_obj_set_width(lbl_espnow_status, LV_PCT(100));
    lv_label_set_long_mode(lbl_espnow_status, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lbl_espnow_status, &lv_font_montserrat_18, 0);

    lbl_espnow_hint = lv_label_create(espnow_panel);
    lv_obj_set_width(lbl_espnow_hint, LV_PCT(100));
    lv_label_set_long_mode(lbl_espnow_hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lbl_espnow_hint, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(lbl_espnow_hint, UITheme::TEXT_MEDIUM, 0);

    btn_espnow_pair = lv_btn_create(espnow_panel);
    lv_obj_set_size(btn_espnow_pair, 240, 52);
    lv_obj_add_event_cb(btn_espnow_pair, onEspNowPair, LV_EVENT_CLICKED, nullptr);
    lbl_espnow_pair = lv_label_create(btn_espnow_pair);
    lv_obj_set_style_text_font(lbl_espnow_pair, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl_espnow_pair);

    espnow_timer = lv_timer_create(onEspNowTimer, 200, nullptr);

    // RIGHT COLUMN
    lv_obj_t *right_col = lv_obj_create(fields_container);
    lv_obj_set_size(right_col, LV_PCT(33), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(right_col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(right_col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(right_col, 0, 0);
    lv_obj_set_style_pad_gap(right_col, 12, 0);
    lv_obj_set_style_border_width(right_col, 0, 0);
    lv_obj_set_style_bg_opa(right_col, LV_OPA_TRANSP, 0);

    lv_obj_t *lbl_type = lv_label_create(right_col);
    lv_label_set_text(lbl_type, "Connection:");
    lv_obj_set_style_text_font(lbl_type, &lv_font_montserrat_20, 0);

    dd_connection_type = lv_dropdown_create(right_col);
    lv_obj_set_width(dd_connection_type, LV_PCT(100));
    lv_obj_set_height(dd_connection_type, 48);
    lv_obj_set_style_text_font(dd_connection_type, &lv_font_montserrat_20, 0);
    lv_obj_set_style_pad_top(dd_connection_type, 10, LV_PART_MAIN);
    lv_dropdown_set_options(dd_connection_type, CONNECTION_OPTION_TEXT);
    if (!is_new) {
        for (uint16_t i = 0; i < CONNECTION_OPTION_COUNT; i++) {
            if (CONNECTION_OPTIONS[i] == machines[index].connection_type) {
                lv_dropdown_set_selected(dd_connection_type, i);
            }
        }
    }
    lv_obj_add_event_cb(dd_connection_type, onConnectionTypeChanged, LV_EVENT_VALUE_CHANGED, nullptr);

    baud_rate_container = lv_obj_create(right_col);
    lv_obj_set_width(baud_rate_container, LV_PCT(100));
    lv_obj_set_height(baud_rate_container, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(baud_rate_container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(baud_rate_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(baud_rate_container, 0, 0);
    lv_obj_set_style_pad_gap(baud_rate_container, 12, 0);
    lv_obj_set_style_border_width(baud_rate_container, 0, 0);
    lv_obj_set_style_bg_opa(baud_rate_container, LV_OPA_TRANSP, 0);
    lv_obj_add_flag(baud_rate_container, (lv_obj_flag_t)(LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_FLOATING));

    lv_obj_t *lbl_baud = lv_label_create(baud_rate_container);
    lv_label_set_text(lbl_baud, "Baud Rate:");
    lv_obj_set_style_text_font(lbl_baud, &lv_font_montserrat_20, 0);

    ta_baud_rate = lv_textarea_create(baud_rate_container);
    lv_obj_set_width(ta_baud_rate, LV_PCT(100));
    lv_obj_set_height(ta_baud_rate, 48);
    lv_textarea_set_one_line(ta_baud_rate, true);
    lv_textarea_set_max_length(ta_baud_rate, 10);
    lv_obj_set_style_text_font(ta_baud_rate, &lv_font_montserrat_20, 0);
    baud_touched = false;
    setBaudText(ta_baud_rate, (!is_new && machines[index].uart_baud_rate > 0)
                                  ? machines[index].uart_baud_rate
                                  : defaultBaud(selectedConnectionType()));
    lv_obj_add_event_cb(ta_baud_rate, onTextareaFocused, LV_EVENT_FOCUSED, nullptr);
    lv_obj_add_event_cb(ta_baud_rate, [](lv_event_t *e) {
        if (!setting_baud) baud_touched = true;
    }, LV_EVENT_VALUE_CHANGED, nullptr);

    lbl_password = lv_label_create(right_col);
    lv_label_set_text(lbl_password, "Password:");
    lv_obj_set_style_text_font(lbl_password, &lv_font_montserrat_20, 0);

    ta_password = lv_textarea_create(right_col);
    lv_obj_set_width(ta_password, LV_PCT(100));
    lv_obj_set_height(ta_password, 48);
    lv_textarea_set_one_line(ta_password, true);
    lv_textarea_set_max_length(ta_password, 63);
    lv_textarea_set_password_mode(ta_password, true);
    lv_obj_set_style_text_font(ta_password, &lv_font_montserrat_20, 0);
    if (!is_new) lv_textarea_set_text(ta_password, machines[index].password);
    lv_obj_add_event_cb(ta_password, onTextareaFocused, LV_EVENT_FOCUSED, nullptr);

    lbl_port = lv_label_create(right_col);
    lv_label_set_text(lbl_port, "Port:");
    lv_obj_set_style_text_font(lbl_port, &lv_font_montserrat_20, 0);

    ta_port = lv_textarea_create(right_col);
    lv_obj_set_width(ta_port, LV_PCT(100));
    lv_obj_set_height(ta_port, 48);
    lv_textarea_set_one_line(ta_port, true);
    lv_textarea_set_max_length(ta_port, 5);
    lv_textarea_set_accepted_chars(ta_port, "0123456789");
    lv_obj_set_style_text_font(ta_port, &lv_font_montserrat_20, 0);
    if (!is_new) {
        char port_str[6];
        snprintf(port_str, sizeof(port_str), "%d", machines[index].websocket_port);
        lv_textarea_set_text(ta_port, port_str);
    } else {
        lv_textarea_set_text(ta_port, "80");
    }
    lv_obj_add_event_cb(ta_port, onTextareaFocused, LV_EVENT_FOCUSED, nullptr);

    // Autoload row (dynamisch am unteren Rand positioniert)
    lv_obj_t *autoload_row = lv_obj_create(dialog_content);
    lv_obj_set_size(autoload_row, inner_w, 44);
    lv_obj_set_pos(autoload_row, 0, dlg_h - 155);
    lv_obj_set_flex_flow(autoload_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(autoload_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(autoload_row, 0, 0);
    lv_obj_set_style_pad_gap(autoload_row, 14, 0);
    lv_obj_set_style_border_width(autoload_row, 0, 0);
    lv_obj_set_style_bg_opa(autoload_row, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(autoload_row, LV_OBJ_FLAG_SCROLLABLE);

    sw_autoload = lv_switch_create(autoload_row);
    autoload_touched = false;
    if (!is_new) {
        Preferences sys_prefs;
        sys_prefs.begin(PREFS_SYSTEM_NAMESPACE, true);
        bool show_machine_select = sys_prefs.getBool("show_mach_sel", true);
        sys_prefs.end();
        if (!show_machine_select && MachineConfigManager::getSelectedMachineIndex() == index) {
            lv_obj_add_state(sw_autoload, LV_STATE_CHECKED);
        }
    }
    lv_obj_add_event_cb(sw_autoload, onAutoloadChanged, LV_EVENT_VALUE_CHANGED, nullptr);

    lv_obj_t *lbl_autoload = lv_label_create(autoload_row);
    lv_label_set_text(lbl_autoload, "Load this machine at startup (skips the machine list)");
    lv_obj_set_style_text_font(lbl_autoload, &lv_font_montserrat_20, 0);

    // Button container (dynamisch am unteren Rand)
    lv_obj_t *btn_container = lv_obj_create(dialog_content);
    lv_obj_set_size(btn_container, inner_w, 56);
    lv_obj_set_pos(btn_container, 0, dlg_h - 96);
    lv_obj_set_flex_flow(btn_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_container, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(btn_container, 0, 0);
    lv_obj_set_style_border_width(btn_container, 0, 0);
    lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);

    lv_obj_t *btn_save = lv_btn_create(btn_container);
    lv_obj_set_size(btn_save, LV_PCT(48), 56);
    lv_obj_set_style_bg_color(btn_save, UITheme::BTN_PLAY, 0);
    lv_obj_add_event_cb(btn_save, onConfigSave, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *lbl_save = lv_label_create(btn_save);
    lv_label_set_text(lbl_save, LV_SYMBOL_OK " Save");
    lv_obj_set_style_text_font(lbl_save, &lv_font_montserrat_20, 0);
    lv_obj_center(lbl_save);

    lv_obj_t *btn_cancel = lv_btn_create(btn_container);
    lv_obj_set_size(btn_cancel, LV_PCT(48), 56);
    lv_obj_set_style_bg_color(btn_cancel, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(btn_cancel, onConfigCancel, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
    lv_label_set_text(lbl_cancel, LV_SYMBOL_CLOSE " Cancel");
    lv_obj_set_style_text_font(lbl_cancel, &lv_font_montserrat_20, 0);
    lv_obj_center(lbl_cancel);

    updateConnectionFields();
}

void UIMachineSelect::hideConfigDialog() {
    hideKeyboard();
    stopEspNowPairing();
    if (espnow_timer) {
        lv_timer_delete(espnow_timer);
        espnow_timer = nullptr;
    }
    if (config_dialog) {
        lv_obj_del(config_dialog);
        config_dialog = nullptr;
        dialog_content = nullptr;
    }
    lbl_ssid = lbl_url = lbl_password = lbl_port = nullptr;
    sw_autoload = nullptr;
    espnow_panel = lbl_espnow_status = lbl_espnow_hint = btn_espnow_pair = lbl_espnow_pair = nullptr;
    has_new_pairing = false;
    EspNowCrypto::wipe(&new_pairing, sizeof(new_pairing));
    editing_index = -1;
}

void UIMachineSelect::showDeleteConfirmDialog(int index) {
    deleting_index = index;

    delete_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(delete_dialog, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(delete_dialog, lv_color_make(0, 0, 0), 0);
    lv_obj_set_style_bg_opa(delete_dialog, LV_OPA_70, 0);
    lv_obj_set_style_border_width(delete_dialog, 0, 0);
    lv_obj_clear_flag(delete_dialog, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *content = lv_obj_create(delete_dialog);
    lv_obj_set_size(content, 540, 220);
    lv_obj_center(content);
    lv_obj_set_style_bg_color(content, UITheme::BG_MEDIUM, 0);
    lv_obj_set_style_border_color(content, UITheme::STATE_ALARM, 0);
    lv_obj_set_style_border_width(content, 3, 0);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(content, 20, 0);
    lv_obj_set_style_pad_gap(content, 15, 0);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(content);
    lv_label_set_text_fmt(title, "%s Delete Machine?", LV_SYMBOL_WARNING);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(title, UITheme::STATE_ALARM, 0);

    lv_obj_t *name_label = lv_label_create(content);
    lv_label_set_text_fmt(name_label, "\"%s\"", machines[index].name);
    lv_obj_set_style_text_font(name_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(name_label, UITheme::TEXT_LIGHT, 0);

    lv_obj_t *msg_label = lv_label_create(content);
    lv_label_set_text(msg_label, "This action cannot be undone.");
    lv_obj_set_style_text_font(msg_label, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(msg_label, UITheme::UI_WARNING, 0);

    lv_obj_t *btn_container = lv_obj_create(content);
    lv_obj_set_size(btn_container, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(btn_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_container, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_opa(btn_container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_container, 0, 0);
    lv_obj_set_style_pad_all(btn_container, 0, 0);
    lv_obj_clear_flag(btn_container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *cancel_btn = lv_btn_create(btn_container);
    lv_obj_set_size(cancel_btn, 200, 50);
    lv_obj_set_style_bg_color(cancel_btn, UITheme::BG_BUTTON, 0);
    lv_obj_add_event_cb(cancel_btn, onDeleteCancel, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *cancel_label = lv_label_create(cancel_btn);
    lv_label_set_text(cancel_label, "Cancel");
    lv_obj_set_style_text_font(cancel_label, &lv_font_montserrat_18, 0);
    lv_obj_center(cancel_label);

    lv_obj_t *delete_btn = lv_btn_create(btn_container);
    lv_obj_set_size(delete_btn, 200, 50);
    lv_obj_set_style_bg_color(delete_btn, UITheme::STATE_ALARM, 0);
    lv_obj_add_event_cb(delete_btn, onDeleteConfirm, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *delete_label = lv_label_create(delete_btn);
    lv_label_set_text(delete_label, LV_SYMBOL_TRASH " Delete");
    lv_obj_set_style_text_font(delete_label, &lv_font_montserrat_18, 0);
    lv_obj_center(delete_label);
}

void UIMachineSelect::hideDeleteConfirmDialog() {
    if (delete_dialog) {
        lv_obj_del(delete_dialog);
        delete_dialog = nullptr;
    }
    deleting_index = -1;
}

void UIMachineSelect::onTextareaFocused(lv_event_t *e) {
    lv_obj_t *ta = (lv_obj_t*)lv_event_get_target(e);
    showKeyboard(ta);
}

void UIMachineSelect::showKeyboard(lv_obj_t *ta) {
    const int kb_h = 250;
    if (!keyboard) {
        keyboard = lv_keyboard_create(lv_scr_act());
        lv_obj_set_size(keyboard, SCREEN_WIDTH, kb_h);
        lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_set_style_text_font(keyboard, &lv_font_montserrat_22, 0);

        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) {
            UIMachineSelect::hideKeyboard();
        }, LV_EVENT_READY, nullptr);

        lv_obj_add_event_cb(keyboard, [](lv_event_t *e) {
            UIMachineSelect::hideKeyboard();
        }, LV_EVENT_CANCEL, nullptr);

        lv_obj_add_event_cb(config_dialog, [](lv_event_t *e) {
            UIMachineSelect::hideKeyboard();
        }, LV_EVENT_CLICKED, nullptr);

        lv_obj_add_event_cb(dialog_content, [](lv_event_t *e) {
            lv_obj_t *target = (lv_obj_t*)lv_event_get_target(e);
            if (target == dialog_content) {
                UIMachineSelect::hideKeyboard();
            }
        }, LV_EVENT_CLICKED, nullptr);

        lv_obj_add_flag(dialog_content, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_pad_bottom(dialog_content, kb_h + 20, 0);
    }

    lv_keyboard_set_textarea(keyboard, ta);

    if (ta == ta_port) {
        lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_NUMBER);
    } else {
        lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
    }

    if (dialog_content && ta) {
        lv_coord_t ta_y = lv_obj_get_y(ta);
        lv_obj_t *parent = lv_obj_get_parent(ta);
        while (parent && parent != dialog_content) {
            ta_y += lv_obj_get_y(parent);
            parent = lv_obj_get_parent(parent);
        }

        lv_coord_t visible_height = (SCREEN_HEIGHT - 20) - kb_h;
        lv_coord_t ta_height = lv_obj_get_height(ta);
        lv_coord_t target_position = visible_height - ta_height - 15;

        lv_coord_t scroll_y = ta_y - target_position;
        if (scroll_y < 0) scroll_y = 0;

        lv_obj_scroll_to_y(dialog_content, scroll_y, LV_ANIM_ON);
    }
}

void UIMachineSelect::hideKeyboard() {
    if (keyboard) {
        lv_obj_del(keyboard);
        keyboard = nullptr;

        if (dialog_content) {
            lv_obj_clear_flag(dialog_content, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_pad_bottom(dialog_content, 20, 0);
            lv_obj_scroll_to_y(dialog_content, 0, LV_ANIM_ON);
        }

        if (config_dialog) {
            lv_obj_remove_event_cb_with_user_data(config_dialog, nullptr, nullptr);
        }
    }
}