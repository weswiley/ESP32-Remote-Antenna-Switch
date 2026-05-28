# Remote ESP32 Antenna Switch

A Wi-Fi controlled 4-port remote antenna switch built around the ESP32 with a modern web interface, OTA firmware updates, static IP support, WebSocket real-time updates, and touchscreen control compatibility.

Designed for amateur radio stations where you want remote antenna switching without running additional control cables through the shack.

---

# Credit / Original Project

This project is based on and inspired by the excellent original ESP32 Antenna Switch project by TechMindsYT:

https://github.com/TechMindsYT/ESP32-Antenna-Switch

This repository expands on the original project with additional features including:

* OTA firmware updates
* Static IP configuration
* Improved web interface
* WebSocket synchronization enhancements
* Touchscreen controller support
* UI refinements
* Application versioning

Huge thanks to TechMindsYT for creating the original foundation for this project.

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
* Home Assistant integration capability

---

# Hardware Used

## Main Antenna Switch

* ESP32 Dev Board
* 4-channel relay module
* RF antenna switch hardware
* Weatherproof enclosure
* SO-239 or N connectors

## Optional Touchscreen Controller

* ESP32-2432S028 CYD
* 2.8" touchscreen display
* Wi-Fi connectivity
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

Install these libraries before compiling:

* ESPAsyncWebServer
* AsyncTCP

Recommended repositories:

* https://github.com/ESP32Async/ESPAsyncWebServer
* https://github.com/ESP32Async/AsyncTCP

---

# Recommended Arduino IDE Settings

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

Before uploading the firmware to the ESP32 for the first time, you must edit the Wi-Fi credentials in the sketch.

Locate these lines near the top of the code:

```cpp
const char* ssid = "ENTER SSID HERE";
const char* password = "ENTER PASSWORD HERE";
```

Replace them with your actual Wi-Fi network name and password:

```cpp
const char* ssid = "MyWiFi";
const char* password = "MyPassword";
```

The ESP32 supports:

```text
2.4GHz Wi-Fi networks only
```

Do not use a 5GHz-only SSID.

---

# USB Upload Procedure

1. Connect the ESP32 to your computer using a USB data cable.

2. Select the correct COM port in Arduino IDE:

```text
Tools → Port
```

3. Click:

```text
Sketch → Upload
```

4. Some ESP32 boards may require manually entering bootloader mode.

If upload fails with:

```text
Failed to connect to ESP32
```

then:

* Hold the `IO0` button
* Tap the `EN` button once
* Continue holding `IO0`
* Release `IO0` when flashing begins

---

# Verify Boot

After upload completes, open:

```text
Tools → Serial Monitor
```

Set baud rate to:

```text
115200
```

You should see something similar to:

```text
WiFi connected.
IP: 192.168.x.x
HTTP server started.
```

---

# Accessing the Web Interface

Open a browser and navigate to:

```text
http://<esp-ip>
```

Example:

```text
http://192.168.1.50
```

---

# OTA Firmware Updates

Once the initial USB upload succeeds, future firmware updates can be performed directly from the browser.

Navigate to:

```text
http://<esp-ip>/update
```

In Arduino IDE, use:

```text
Sketch → Export Compiled Binary
```

Then upload the generated:

```text
.ino.bin
```

file using the OTA update page.

Do not upload:

```text
.bootloader.bin
.partitions.bin
```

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
