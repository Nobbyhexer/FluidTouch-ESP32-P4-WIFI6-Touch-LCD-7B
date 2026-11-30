#include <Arduino.h>
#include <lvgl.h>
#include <WiFi.h>
#include <Preferences.h>
#include "config.h"
#include "debug_log.h"
#include "core/display_driver.h"
#include "core/touch_driver.h"
#include "core/power_manager.h"
#include "core/usb_storage.h"
#include "network/screenshot_server.h"
#include "network/fluidnc_client.h"
#include "ui/ui_theme.h"
#include "ui/ui_splash.h"
#include "ui/ui_machine_select.h"
#include "ui/ui_common.h"
#include "ui/ui_tabs.h"
#include "ui/settings_manager.h"
#include "ui/tabs/ui_tab_status.h"
#include "ui/tabs/ui_tab_main.h"
#include "ui/tabs/ui_tab_files.h"
#include "ui/tabs/ui_tab_macros.h"
#include "ui/tabs/ui_tab_terminal.h"
#include "ui/tabs/settings/ui_tab_settings_about.h"
#include "ui/tabs/control/ui_tab_control_actions.h"
#include "ui/tabs/control/ui_tab_control_override.h"
#include "ui/tabs/control/ui_tab_control_probe.h"
#include "ui/machine_config.h"

bool g_serialMuted = false;

static void ensureNvsNamespaces() {
    Preferences prefs;
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.end();
    prefs.begin(PREFS_SYSTEM_NAMESPACE, false);
    prefs.end();
}

static bool anyMachineUsesUart0() {
    Preferences prefs;
    prefs.begin(PREFS_NAMESPACE, true);
    bool uses = false;
    for (int i = 0; i < MAX_MACHINES && !uses; i++) {
        String prefix = "m" + String(i) + "_";
        if (prefs.getBool((prefix + "cfg").c_str(), false)) {
            uint8_t type = prefs.getUChar((prefix + "type").c_str(), CONN_WIFI);
            uses = type == CONN_UART || type == CONN_USB_CDC;
        }
    }
    prefs.end();
    return uses;
}

void setup()
{
    ensureNvsNamespaces();

    if (anyMachineUsesUart0()) {
        g_serialMuted = true;
        stopUart0Logging();
    } else {
        Serial.setRxBufferSize(2048);
        Serial.begin(115200);
    }
    delay(1000);
    Serial.println("\n\n=== FluidTouch - LVGL 9 (Waveshare ESP32-P4-7B) ===");
    Serial.printf("Free heap: %d bytes\n", ESP.getFreeHeap());
    Serial.printf("PSRAM size: %d bytes\n", ESP.getPsramSize());
    Serial.printf("Free PSRAM: %d bytes\n", ESP.getFreePsram());

    // Initialize Display Driver
    Serial.println("Initializing display driver...");
    static DisplayDriver displayDriver;
    if (!displayDriver.init()) {
        Serial.println("ERROR: Failed to initialize display!");
        while (1) delay(1000);
    }
    Serial.println("Display driver initialized successfully");
    
    // Load and apply display rotation preference
    {
        Preferences prefs;
        prefs.begin(PREFS_SYSTEM_NAMESPACE, true);
        uint8_t display_rotation = prefs.getUChar("display_rot", 0);
        prefs.end();
        
        Serial.printf("Main: Loading display rotation: %d degrees\n", display_rotation * 90);
        displayDriver.setRotation(display_rotation);
    }

    // Initialize Touch Driver
    Serial.println("Initializing touch driver...");
    static TouchDriver touchDriver;
    if (!touchDriver.init(&displayDriver)) {
        Serial.println("ERROR: Failed to initialize touch!");
        while (1) delay(1000);
    }
    Serial.println("Touch driver initialized successfully");

    // Initialize Power Manager
    Serial.println("Initializing power manager...");
    PowerManager::init(&displayDriver);
    Serial.println("Power manager initialized successfully");

    // Initialize USB Host Storage (Display USB)
    Serial.println("Initializing USB Host storage...");
    UsbStorage::init();

    UICommon::setDisplayDriver(&displayDriver);
    Serial.println("Screenshot server will initialize after WiFi connection...");

    // Initialize FluidNC Client
    Serial.println("Initializing FluidNC client...");
    FluidNCClient::init();

    // Check for auto-import (only if no machines configured)
    Serial.println("Checking for settings auto-import...");
    if (SettingsManager::autoImportOnBoot()) {
        Serial.println("Settings imported successfully! Restarting...");
        delay(2000);
        ESP.restart();
    }

    // Show splash screen
    Serial.println("Showing splash screen...");
    UISplash::show(displayDriver.getDisplay());

    Preferences prefs;
    prefs.begin(PREFS_SYSTEM_NAMESPACE, true);
    bool show_machine_select = prefs.getBool("show_mach_sel", true);
    prefs.end();
    
    Serial.printf("Main: show_mach_sel preference = %d\n", show_machine_select);
    
    if (show_machine_select) {
        Serial.println("Showing machine selection screen...");
        UIMachineSelect::show(displayDriver.getDisplay());
    } else {
        Serial.println("Auto-loading last machine...");
        MachineConfig machines[MAX_MACHINES];
        MachineConfigManager::loadMachines(machines);

        int first_machine_index = MachineConfigManager::getSelectedMachineIndex();
        if (first_machine_index < 0 || first_machine_index >= MAX_MACHINES ||
            !machines[first_machine_index].is_configured) {
            first_machine_index = -1;
            for (int i = 0; i < MAX_MACHINES; i++) {
                if (machines[i].is_configured) {
                    first_machine_index = i;
                    break;
                }
            }
        }

        if (first_machine_index >= 0) {
            MachineConfigManager::setSelectedMachineIndex(first_machine_index);
            Serial.printf("Auto-selected machine: %s\n", machines[first_machine_index].name);
            UICommon::createMainUI();
        } else {
            Serial.println("No machines configured, showing selection screen...");
            UIMachineSelect::show(displayDriver.getDisplay());
        }
    }
}

void loop()
{
    ScreenshotServer::handleClient();
    FluidNCClient::loop();
    UICommon::checkConnectionTimeout();
    UITabFiles::checkPendingRefresh();
    UITabFiles::checkXModemProgress();
    UITabFiles::checkUploadProgress();
    
    static uint32_t lastUIUpdate = 0;
    uint32_t currentMillis = millis();
    if (currentMillis - lastUIUpdate >= 250) {
        lastUIUpdate = currentMillis;
        
        bool machine_connected = FluidNCClient::isConnected();
        bool wifi_connected = FluidNCClient::isEspNowMode() ? FluidNCClient::espnowLink().connected()
                                                            : (WiFi.status() == WL_CONNECTED);
        
        UICommon::updateConnectionStatus(machine_connected, wifi_connected);
        UITabSettingsAbout::update();
        
        if (machine_connected) {
            const FluidNCStatus& status = FluidNCClient::getStatus();
        
            const char* state_str = "IDLE";
            switch (status.state) {
                case STATE_IDLE: state_str = "IDLE"; break;
                case STATE_RUN: state_str = "RUN"; break;
                case STATE_HOLD: state_str = "HOLD"; break;
                case STATE_JOG: state_str = "JOG"; break;
                case STATE_ALARM: state_str = "ALARM"; break;
                case STATE_DOOR: state_str = "DOOR"; break;
                case STATE_CHECK: state_str = "CHECK"; break;
                case STATE_HOME: state_str = "HOME"; break;
                case STATE_SLEEP: state_str = "SLEEP"; break;
                default: state_str = "DISCONNECTED"; break;
            }
            
            UICommon::updateMachineState(state_str);
            UICommon::updateMachinePosition(status.mpos_x, status.mpos_y, status.mpos_z);
            UICommon::updateWorkPosition(status.wpos_x, status.wpos_y, status.wpos_z, status.wpos_a);

            UICommon::checkStatePopups(status.state, status.last_message, status.alarm_message);
            UITabControlActions::updatePauseButton(status.state);

            UITabStatus::updateState(state_str);
            UITabStatus::updateWorkPosition(status.wpos_x, status.wpos_y, status.wpos_z, status.wpos_a);
            UITabStatus::updateMachinePosition(status.mpos_x, status.mpos_y, status.mpos_z, status.mpos_a);
            UITabStatus::updateFeedRate(status.feed_rate, status.feed_override);
            UITabStatus::updateRapidOverride(status.rapid_override);
            UITabStatus::updateSpindle(status.spindle_speed, status.spindle_override);
            UITabStatus::updateModalStates(status.modal_wcs, status.modal_plane, status.modal_distance,
                                        status.modal_units, status.modal_motion, status.modal_feedrate,
                                        status.modal_spindle, status.modal_coolant, status.modal_tool);
            UITabStatus::updateMessage(status.last_message);
            UITabStatus::updateLimitSwitches(status.pin_limit_x, status.pin_limit_y, status.pin_limit_z, status.pin_limit_a);
            UITabControlActions::updateLimitSwitches(status.pin_limit_x, status.pin_limit_y, status.pin_limit_z, status.pin_limit_a);
            UITabStatus::updateProbe(status.pin_probe);
            UITabControlProbe::updateProbe(status.pin_probe);
            
            UITabMain::updateState(state_str);
            UITabMain::updateWorkPosition(status.wpos_x, status.wpos_y, status.wpos_z, status.wpos_a);
            UITabMain::updateMachinePosition(status.mpos_x, status.mpos_y, status.mpos_z, status.mpos_a);
            UITabMain::updateMessage(status.last_message);
            UITabMain::updateLimitSwitches(status.pin_limit_x, status.pin_limit_y, status.pin_limit_z, status.pin_limit_a);

            UICommon::updateFileProgress(status.is_sd_printing, status.sd_percent,
                                        status.sd_filename, status.sd_elapsed_ms);
            UITabStatus::updateControlButtons(status.state);
            
            static bool macro_print_started = false;
            static unsigned long completion_display_start = 0;
            static unsigned long macro_start_time = 0;
            static const unsigned long COMPLETION_DISPLAY_MS = 2000;
            static const unsigned long FAST_MACRO_TIMEOUT_MS = 1000;
            bool is_macro_running = UITabMacros::isMacroRunning();
            
            static bool was_macro_running = false;
            if (is_macro_running && !was_macro_running) {
                macro_start_time = millis();
                macro_print_started = false;
                LOG_PRINTF("[Main] New macro started, tracking start time\n");
            }
            was_macro_running = is_macro_running;
            
            if (status.is_sd_printing && status.sd_percent > 0 && is_macro_running) {
                macro_print_started = true;
                completion_display_start = 0;
                LOG_PRINTF("[Main] Showing progress: printing=%d, percent=%.1f, macro_running=%d\n", 
                    status.is_sd_printing, status.sd_percent, is_macro_running);
                UITabMacros::updateProgress((int)status.sd_percent, UITabMacros::getRunningMacroName(), status.last_message);
                UITabMacros::showProgress();
            } else {
                bool macro_completed = false;
                
                if (is_macro_running && macro_print_started && !status.is_sd_printing) {
                    macro_completed = true;
                    LOG_PRINTF("[Main] Macro completed (normal)\n");
                } else if (is_macro_running && !macro_print_started && macro_start_time > 0 && 
                          (millis() - macro_start_time >= FAST_MACRO_TIMEOUT_MS)) {
                    macro_completed = true;
                    LOG_PRINTF("[Main] Macro completed (fast, no SD activity detected)\n");
                }
                
                if (macro_completed) {
                    if (completion_display_start == 0) {
                        completion_display_start = millis();
                        LOG_PRINTF("[Main] Showing 100%% for 2 seconds\n");
                        UITabMacros::updateProgress(100, UITabMacros::getRunningMacroName(), "Complete");
                        UITabMacros::showProgress();
                    } else {
                        if (millis() - completion_display_start >= COMPLETION_DISPLAY_MS) {
                            LOG_PRINTF("[Main] Completion display timeout, clearing macro\n");
                            UITabMacros::clearRunningMacro();
                            macro_print_started = false;
                            completion_display_start = 0;
                            macro_start_time = 0;
                            UITabMacros::hideProgress();
                        } else {
                            UITabMacros::showProgress();
                        }
                    }
                } else if (is_macro_running && !macro_print_started && macro_start_time > 0) {
                    UITabMacros::showProgress();
                } else {
                    UITabMacros::hideProgress();
                }
            }
            
            UITabControlOverride::updateValues(status.feed_override, status.rapid_override, status.spindle_override);
            PowerManager::update(status.is_sd_printing ? STATE_RUN : status.state);
        } else {
            UICommon::updateMachineState("OFFLINE");
            UICommon::updateMachinePosition(-9999.0f, -9999.0f, -9999.0f);
            UICommon::updateWorkPosition(-9999.0f, -9999.0f, -9999.0f, -9999.0f);

            UITabStatus::updateState("OFFLINE");
            UITabStatus::updateWorkPosition(-9999.0f, -9999.0f, -9999.0f, -9999.0f);
            UITabStatus::updateMachinePosition(-9999.0f, -9999.0f, -9999.0f, -9999.0f);
            UITabStatus::updateFeedRate(-9999.0f, -9999.0f);
            UITabStatus::updateRapidOverride(-9999.0f);
            UITabStatus::updateSpindle(-9999.0f, -9999.0f);
            UITabStatus::updateModalStates("---", "---", "---", "---", "---", "---", "---", "---", "---");

            UITabMain::updateState("OFFLINE");
            UITabMain::updateWorkPosition(-9999.0f, -9999.0f, -9999.0f, -9999.0f);
            UITabMain::updateMachinePosition(-9999.0f, -9999.0f, -9999.0f, -9999.0f);
            
            PowerManager::update(STATE_IDLE);
        }
    }
    
    UICommon::checkConnectionTimeout();
    UITabTerminal::update();
    
    static uint32_t lastTick = 0;
    lv_tick_inc(currentMillis - lastTick);
    lastTick = currentMillis;
    
    lv_timer_handler();
    delay(5);
    
    static unsigned long lastUpdate = 0;
    if (millis() - lastUpdate > 5000) {
        lastUpdate = millis();
        LOG_PRINTF("[%lu] LVGL running, Free heap: %d, FluidNC: %s\n", 
                      millis()/1000, ESP.getFreeHeap(),
                      FluidNCClient::isConnected() ? "Connected" : "Disconnected");
    }
}