#ifndef USB_STORAGE_H
#define USB_STORAGE_H

#include <Arduino.h>

class UsbStorage {
public:
    static void init();
    static bool isMounted();
    static const char* getMountPoint();
};

#endif // USB_STORAGE_H