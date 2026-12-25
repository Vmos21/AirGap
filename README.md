# AirGap — Offline ESP32 Local Messaging Platform

## 1. Problem Statement
In environments without internet access or cellular coverage—such as underground labs, remote field sites, crowded campus events, or network outages—standard cloud messaging apps fail. Setting up a dedicated local server, router, or ad-hoc network is too slow for quick two-user communication.

**AirGap** turns a single ESP32 into a self-contained, plug-and-play Wi-Fi Access Point and WebSocket server. Two users connect with any phone or laptop browser, unlock a private room using a shared **Chat ID + PIN**, and exchange real-time text messages completely offline.

## 2. Core Features (v1 — Single-Day Delivery)
* **Zero Internet Dependency:** Standalone ESP32 SoftAP (`AirGap-AP`) with static IP `192.168.4.1` and captive portal DNS redirect.
* **Clientless Dark UI:** Pitch-black/obsidian minimalist interface served directly from flash (`PROGMEM`)—no SPIFFS/LittleFS setup or app installation required.
* **Two-Layer Security:**
  * *Wi-Fi Layer:* WPA2-PSK password on the `AirGap-AP` network.
  * *App Layer:* First user sets a `chatId` + `pin` to lock the session; second user must match both to authenticate and join.
* **Strict 2-User Real-Time Chat:** Asynchronous WebSockets (`ESPAsyncWebServer` + `AsyncTCP`) with `JOIN`/`LEAVE` status indicators and a 3rd-user lockout message.
* **Ephemeral RAM Buffer:** Circular buffer storing the last 10 messages in RAM for quick reconnects; automatically wiped when both users disconnect or the board resets.
* **Hardware Status LED:** Onboard LED blinks slowly when waiting for users and stays solid when both slots (2/2) are connected.

## 3. Tech Stack & Libraries
* **Hardware:** ESP32 Dev Module
* **Framework:** Arduino Core for ESP32 (`WiFi.h`, `DNSServer.h`)
* **External Libraries:**
  * `ESPAsyncWebServer`
  * `AsyncTCP`
  * `ArduinoJson` (v6 or v7)
* **Frontend:** Single-file HTML5 / CSS3 / Vanilla JS (`PROGMEM`) using native browser `WebSocket` API (no external CDNs).

## 4. Repository Structure
```text
AirGap/
├── README.md          # Setup instructions, architecture overview, v1 trade-offs
├── BLUEPRINT.md       # This file
└── src/
    ├── main.ino       # SoftAP, DNSServer, AsyncWebServer, Auth & 2-user WebSocket logic
    └── web_ui.h       # Embedded PROGMEM dark-mode HTML/CSS/JS client
