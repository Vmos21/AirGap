# AirGap

Offline, plug-and-play local messaging platform built on an **ESP32** with dynamic room capacity (2–8 users). No internet, cellular data, router, or mobile app required.

## Problem Statement
In localized environments without reliable internet or cellular coverage—such as underground labs, remote field sites, crowded campus events, or network outages—cloud messaging apps fail. **AirGap** turns a single ESP32 into a self-contained Wi-Fi Access Point (`AirGap-AP`) and WebSocket server so users can connect via any browser, unlock a private room with a shared **Chat ID + PIN**, and exchange real-time text messages completely offline.

## Features (v1)
* **Zero Internet Dependency:** Standalone ESP32 SoftAP (`192.168.4.1`) with wildcard captive DNS redirect.
* **Single-Binary Dark UI:** Pitch-black minimalist interface stored in flash (`PROGMEM`) inside `web_ui.h`—no SPIFFS/LittleFS upload or external CDNs required.
* **Two-Layer Access Control:**
  * *Wi-Fi Layer:* WPA2-PSK password on `AirGap-AP`.
  * *App Layer:* First user locks the session with a **Chat ID + 4–6 digit PIN**; subsequent users must match both to join.
* **Dynamic Room Capacity (2–8 Users):** First user sets the room's member limit alongside the credentials; extra devices are blocked once the room is full, and the hardware SoftAP supports up to 8 concurrent stations.
* **Ephemeral RAM Buffer:** Keeps the last 10 messages in volatile RAM for quick reconnects and automatically wipes credentials, capacity, and history when the room empties or the board resets.
* **Hardware Status LED:** Onboard LED (GPIO 2) blinks slowly while waiting for users and stays solid when the room reaches full capacity.

## Tech Stack
* **Hardware:** ESP32 Dev Module
* **Framework:** Arduino Core for ESP32 (`WiFi.h`, `DNSServer.h`)
* **Libraries:** `ESPAsyncWebServer` (ESP32Async fork), `AsyncTCP` (ESP32Async fork), `ArduinoJson`
* **Frontend:** Embedded HTML5 / CSS3 / Vanilla JS using the native browser `WebSocket` API

## Repository Structure
```text
AirGap/
├── README.md
├── BLUEPRINT.md
└── src/
    ├── main.ino
    └── web_ui.h
