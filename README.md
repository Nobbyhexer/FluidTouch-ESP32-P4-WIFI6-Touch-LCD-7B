# FluidTouch for Waveshare ESP32-P4-7B

**A 1024×600 touchscreen CNC controller for FluidNC-based machines**

This project adapts [FluidTouch](https://github.com/jeyeager65/FluidTouch) (originally created by [jeyeager65](https://github.com/jeyeager65)) for the **Waveshare ESP32-P4-WIFI6-Touch-LCD-7B** display. It provides a native 1024×600 LVGL 9.5.0 touchscreen interface for controlling CNC machines running [FluidNC](https://github.com/bdring/FluidNC).

![Version](https://img.shields.io/badge/version-1.1.0--P4-blue)
![Platform](https://img.shields.io/badge/platform-ESP32--P4-green)
![License](https://img.shields.io/badge/license-MIT-orange)

![FluidTouch Status](./docs/images/status-tab.png)

## ✨ Key Features

- **Native 1024×600 UI** - Scaled layouts, larger Montserrat fonts, and touch-friendly controls across all screens (Splash, Machine Select, Status, Control, Files, Macros, Terminal, Settings)
- **Real-time Machine Control** - Monitor position, state, feed/spindle rates with live updates from FluidNC
- **Multi-Machine Support** - Store and switch between up to 4 different CNC configurations
- **Intuitive Jogging** - Button-based and analog joystick interfaces with configurable step sizes
- **Touch Probe Operations** - Automated probing with customizable parameters for precise work coordinate setup
- **Macro Support** - Configure and store up to 9 file-based macros per machine
- **File Management** - Browse and manage files from FluidNC SD, FluidNC Flash, and local storage
- **Settings Backup & Restore** - Export settings to JSON, auto-import on fresh install, Clear All Settings option
- **Power Management** - Configurable display dimming and sleep modes
- **Terminal** - Execute custom commands and view FluidNC messages
- **Flexible Connectivity** - WiFi 6 (WebSocket) and USB support with automatic status reporting
- **Reduced-Axis Machines** - Turn off unused axes per machine; X-only machines get a single Main tab with saved positions

---

## 🖥️ Target Hardware

**Waveshare ESP32-P4-WIFI6-Touch-LCD-7B**
- **MCU:** ESP32-P4 (32MB Flash + 32MB PSRAM)
- **Wireless:** ESP32-C6 WiFi 6 (via SDIO)
- **Display:** 7" 1024×600 IPS MIPI-DSI (EK79007)
- **Touch:** GT911 Capacitive Touch

---

## 🚀 Build & Flash (PlatformIO)

This project is built with **PlatformIO** (VS Code or CLI) using the `waveshare-p4-7b` environment (`esp32-p4-evboard`, Arduino framework, LVGL 9.5.0).

1. **Clone the repository:**
   ```bash
   git clone https://github.com/Nobbyhexer/FluidTouch-ESP32-P4-WIFI6-Touch-LCD-7B.git
   cd FluidTouch-ESP32-P4-WIFI6-Touch-LCD-7B
   ```

2. **Build the firmware:**
   ```bash
   pio run
   ```

3. **Connect the Waveshare ESP32-P4-7B via USB-C and flash:**
   ```bash
   pio run -t upload
   ```

4. **Optional – open the serial monitor (`115200` baud):**
   ```bash
   pio device monitor
   ```

---

## 📖 Documentation

General FluidTouch documentation is available in the [`docs/`](./docs/) folder:

- **[User Interface Guide](./docs/ui-guide.md)** - Complete UI walkthrough
- **[Usage Instructions](./docs/usage.md)** - Operating instructions and workflows
- **[Configuration](./docs/configuration.md)** - WiFi setup, machine configuration, and settings
- **[Development Guide](./docs/development.md)** - Building, debugging, and contributing
- **[Desktop Simulator](./sim/README.md)** - Run and develop the UI on your PC, connected to a real FluidNC controller

---

## 🔧 First-Time Setup

1. Power on the device.
2. On the **Select Machine** screen, click **Edit**.
3. Click **Add** to create a new machine:
   - **Name**
   - **Connection:** WiFi or USB
   - **For WiFi:**
     - WiFi SSID and Password (machine-specific)
     - FluidNC IP address or hostname (e.g. `192.168.0.1` or `fluidnc.local`)
     - WebSocket port (default: `80`)
       - Port `80` is used by FluidNC v4.0+
       - Port `81` is used by WebUI v2 (FluidNC v3.x)
       - Port `82` is used by WebUI v3 (FluidNC v3.x)
4. Click **Save**, then **Done**.
5. Select your newly created machine to connect.

---

## 📝 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 🙏 Acknowledgments

- **[FluidTouch](https://github.com/jeyeager65/FluidTouch)** by **Jason Yeager (`jeyeager65`)** - Original project
- **[FluidNC](https://github.com/bdring/FluidNC)** - CNC control firmware
- **[LVGL](https://lvgl.io/)** - Embedded graphics library
