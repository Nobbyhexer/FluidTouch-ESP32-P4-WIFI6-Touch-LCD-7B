#include "core/usb_storage.h"
#include "config.h"

#ifdef HARDWARE_WAVESHARE_P4_7B

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <esp_vfs_fat.h>
#include <usb/usb_host.h>
#include <usb/msc_host.h>
#include <usb/msc_host_vfs.h>

static const char* USB_MOUNT_POINT = "/usb";

enum UsbEventId {
    USB_EVENT_CONNECTED,
    USB_EVENT_DISCONNECTED
};

struct UsbEventMsg {
    UsbEventId id;
    uint8_t address;
    msc_host_device_handle_t handle;
};

static QueueHandle_t s_usb_queue = nullptr;
static msc_host_device_handle_t s_msc_device = nullptr;
static msc_host_vfs_handle_t s_vfs_handle = nullptr;
static volatile bool s_usb_mounted = false;
static bool s_usb_initialized = false;

#ifdef CONFIG_USB_HOST_ENABLE_ENUM_FILTER_CALLBACK
static bool usbEnumFilterCallback(const usb_device_desc_t* dev_desc, uint8_t* bConfigurationValue) {
    if (bConfigurationValue) {
        *bConfigurationValue = 1;
    }
    return true;
}
#endif

static void mscEventCallback(const msc_host_event_t* event, void* arg) {
    if (!s_usb_queue || !event) return;

    UsbEventMsg msg = {};
    if (event->event == msc_host_event_t::MSC_DEVICE_CONNECTED) {
        msg.id = USB_EVENT_CONNECTED;
        msg.address = event->device.address;
        xQueueSend(s_usb_queue, &msg, pdMS_TO_TICKS(10));
    } else if (event->event == msc_host_event_t::MSC_DEVICE_DISCONNECTED) {
        msg.id = USB_EVENT_DISCONNECTED;
        msg.handle = event->device.handle;
        xQueueSend(s_usb_queue, &msg, pdMS_TO_TICKS(10));
    }
}

static void usbHostLibTask(void* args) {
    usb_host_config_t host_config = {};
    host_config.skip_phy_setup = false;
    host_config.root_port_unpowered = false;
    host_config.intr_flags = ESP_INTR_FLAG_LEVEL1;
    host_config.peripheral_map = (1U << 0);  // ESP32-P4 High-Speed USB-OTG (USB-A Port J1)
#ifdef CONFIG_USB_HOST_ENABLE_ENUM_FILTER_CALLBACK
    host_config.enum_filter_cb = usbEnumFilterCallback;
#endif

    esp_err_t err = usb_host_install(&host_config);
    if (err != ESP_OK) {
        Serial.printf("[UsbStorage] usb_host_install failed: %s\n", esp_err_to_name(err));
        vTaskDelete(nullptr);
        return;
    }

    msc_host_driver_config_t msc_config = {};
    msc_config.create_backround_task = true;
    msc_config.task_priority = 5;
    msc_config.stack_size = 4096;
    msc_config.callback = mscEventCallback;

    err = msc_host_install(&msc_config);
    if (err != ESP_OK) {
        Serial.printf("[UsbStorage] msc_host_install failed: %s\n", esp_err_to_name(err));
        vTaskDelete(nullptr);
        return;
    }

    Serial.println("[UsbStorage] USB Host MSC driver started (enum_filter_cb active, BIT0)");

    while (true) {
        uint32_t event_flags = 0;
        usb_host_lib_handle_events(portMAX_DELAY, &event_flags);
        if (event_flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) {
            usb_host_device_free_all();
        }
    }
}

static void usbMountTask(void* args) {
    UsbEventMsg msg = {};
    while (true) {
        if (xQueueReceive(s_usb_queue, &msg, portMAX_DELAY) == pdTRUE) {
            if (msg.id == USB_EVENT_CONNECTED && !s_usb_mounted) {
                Serial.printf("[UsbStorage] USB device connected (addr=%u), mounting...\n", msg.address);
                if (msc_host_install_device(msg.address, &s_msc_device) == ESP_OK) {
                    esp_vfs_fat_mount_config_t mount_config = {};
                    mount_config.format_if_mount_failed = false;
                    mount_config.max_files = 5;
                    mount_config.allocation_unit_size = 4096;

                    if (msc_host_vfs_register(s_msc_device, USB_MOUNT_POINT, &mount_config, &s_vfs_handle) == ESP_OK) {
                        s_usb_mounted = true;
                        Serial.printf("[UsbStorage] USB mounted at %s\n", USB_MOUNT_POINT);
                    } else {
                        Serial.println("[UsbStorage] Failed to mount USB VFS");
                        msc_host_uninstall_device(s_msc_device);
                        s_msc_device = nullptr;
                    }
                }
            } else if (msg.id == USB_EVENT_DISCONNECTED) {
                Serial.println("[UsbStorage] USB device disconnected");
                s_usb_mounted = false;
                if (s_vfs_handle) {
                    msc_host_vfs_unregister(s_vfs_handle);
                    s_vfs_handle = nullptr;
                }
                if (s_msc_device) {
                    msc_host_uninstall_device(s_msc_device);
                    s_msc_device = nullptr;
                }
            }
        }
    }
}

void UsbStorage::init() {
    if (s_usb_initialized) return;
    s_usb_initialized = true;

    s_usb_queue = xQueueCreate(10, sizeof(UsbEventMsg));
    if (!s_usb_queue) {
        Serial.println("[UsbStorage] Failed to create event queue");
        return;
    }

    xTaskCreatePinnedToCore(usbHostLibTask, "usb_host_lib", 4096, nullptr, 5, nullptr, 0);
    xTaskCreatePinnedToCore(usbMountTask, "usb_mount", 4096, nullptr, 5, nullptr, 0);
}

bool UsbStorage::isMounted() {
    return s_usb_mounted;
}

const char* UsbStorage::getMountPoint() {
    return USB_MOUNT_POINT;
}

#else

void UsbStorage::init() {}
bool UsbStorage::isMounted() { return false; }
const char* UsbStorage::getMountPoint() { return "/usb"; }

#endif // HARDWARE_WAVESHARE_P4_7B