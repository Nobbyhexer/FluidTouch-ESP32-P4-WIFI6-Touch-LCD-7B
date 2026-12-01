# Changelog

All notable changes to **FluidTouch for Waveshare ESP32-P4-7B** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.1.0-P4] - 2026-12-01

### Origin
- Based on **[FluidTouch v1.1.0](https://github.com/jeyeager65/FluidTouch)** by **Jason Yeager (`jeyeager65`)**.

### Added
- **Waveshare ESP32-P4-WIFI6-Touch-LCD-7B Support** – Adapted for the ESP32-P4 platform with 7" 1024×600 IPS MIPI-DSI display (EK79007), GT911 capacitive touch, and ESP32-C6 WiFi 6 (SDIO).
- **USB Drive Support (USB Host MSC)** – Added support for reading and managing files directly from connected USB flash drives.
- **Native 1024×600 UI** – Scaled LVGL 9.5.0 layouts, larger fonts, and touch-friendly controls across all screens.
- **PlatformIO Environment** – Configured `waveshare-p4-7b` (`esp32-p4-evboard`, Arduino framework).
