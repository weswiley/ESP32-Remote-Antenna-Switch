# Remote ESP32 Antenna Switch

A Wi-Fi controlled 4-port remote antenna switch built around the ESP32 with a modern web interface, OTA firmware updates, static IP support, WebSocket real-time updates, and touchscreen control compatibility.

Designed for amateur radio stations where you want remote antenna switching without running additional control cables through the shack.

---

# Project Overview

This project started with a simple goal:

> Build a remotely located HF antenna switch without needing to run additional control wiring into the shack.

The solution uses:

* An ESP32-based relay controller located at the antenna switch
* A browser-based control interface
* Real-time WebSocket updates
* OTA firmware updates
* Optional touchscreen control using an ESP32-2432S028 "Cheap Yellow Display" (CYD)

The result is a flexible, network-based antenna control system that can be operated from:

* Desktop browser
* Mobile phone
* Tablet
* ESP32 touchscreen controller
* Home Assistant dashboard

---

# Features

* 4-port antenna switching
* Real-time WebSocket UI updates
* Responsive mobile-friendly interface
* OTA firmware updates
* Static IP configuration
* Persistent antenna naming
* Relay state memory after reboot
* ESP32 touchscreen controller support
* Modern dark-mode UI
* Browser-based administration
* Home Assistant integration capable

---

# Hardware Used

## Main Antenna Switch

* ESP32 Dev Board
* 4-channel relay module
* Antenna switch hardware
* Weatherproof enclosure
* SO-239 or N connectors

## Optional Touchscreen Controller

* ESP32-2432S028 CYD
* 2.8" touchscreen display
* WebSocket remote control interface

---

# Software Features

## Web Interface

The web interface provides:

* Large touch-friendly antenna buttons
* Real-time relay status
* Settings page
* OTA firmware upload page
* Network configuration page
* Persistent antenna naming

---

# OTA Firmware Updates

After the initial USB upload, future firmware updates can be uploaded directly from the browser.

Navigate to:

```text
http://<esp-ip>/update
```

Upload the exported:

```text
.ino.bin
```

file from Arduino IDE.

---

# Static IP Support

Static IP configuration is built directly into the settings page.

You can configure:

* Static IP
* Gateway
* Subnet mask
* DNS server

The ESP32 automatically reboots after applying settings.

---

# WebSocket Real-Time Control

The interface uses WebSockets for:

* Instant status updates
* Real-time relay synchronization
* Multi-client support
* Touchscreen controller support

Any connected browser or controller immediately reflects relay changes.

---

# ESP32 CYD Touchscreen Controller

An ESP32-2432S028 CYD can be used as a dedicated shack touchscreen controller.

The CYD connects to the antenna switch over Wi-Fi and provides:

* Large touch-friendly buttons
* Real-time relay status
* Dark/light themes
* Dedicated station control panel

No additional control wiring is required between the shack and antenna switch.

---

# Wiring Notes

## Relay Outputs

Example GPIO assignments:

| Relay   | GPIO   |
| ------- | ------ |
| Relay 1 | GPIO5  |
| Relay 2 | GPIO18 |
| Relay 3 | GPIO19 |
| Relay 4 | GPIO23 |

Relays are configured as:

```text
Active LOW
```

---

# Required Arduino Libraries

Install:

* ESPAsyncWebServer
* AsyncTCP

Recommended repositories:

* https://github.com/ESP32Async/ESPAsyncWebServer
* https://github.com/ESP32Async/AsyncTCP

---

# Arduino IDE Settings

Recommended settings:

| Setting          | Value                   |
| ---------------- | ----------------------- |
| Board            | ESP32 Dev Module        |
| Upload Speed     | 115200                  |
| Flash Mode       | DIO                     |
| Flash Size       | 4MB                     |
| Partition Scheme | Default 4MB with spiffs |
| PSRAM            | Disabled                |

---

# First Upload

The first firmware upload must be done over USB.

After that, OTA updates can be used.

Some ESP32 boards may require:

* Hold IO0
* Tap EN
* Release IO0 after flashing begins

---

# Future Ideas

Potential future enhancements:

* Ethernet support
* MQTT support
* Multi-radio routing
* Automatic band decoding
* Rotor integration
* GPS synchronization
* PoE support
* Relay feedback sensing
* Redundant fail-safe switching
* Touchscreen-only appliance mode

---

# License

Open-source project for amateur radio experimentation and station automation.

Use at your own risk.

Always verify proper RF grounding, relay isolation, and power handling for your station.

---

# Author

KQ4WES

https://kq4wes.blogspot.com
