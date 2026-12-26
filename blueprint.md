# AirGap — Offline ESP32 Local Messaging Platform

## 1. Problem Statement
In environments without internet access or cellular coverage—such as underground labs, remote field sites, crowded campus events, or network outages—standard cloud messaging apps fail. Setting up a dedicated local server, router, or ad-hoc network is too slow for quick local communication.

**AirGap** turns a single ESP32 into a self-contained, plug-and-play Wi-Fi Access Point and WebSocket server. Users connect with any phone or laptop browser, unlock a private room using a shared **Chat ID + PIN** (with a dynamic **2–8 member** cap set by the first user), and exchange real-time text messages completely offline.

## 2. Core Features (v1)
* **Zero Internet Dependency:** Standalone ESP32 SoftAP (`AirGap-AP`) with static IP `192.168.4.1` and captive portal DNS redirect.
* **Clientless Dark UI:** Pitch-black minimalist interface served directly from flash (`PROGMEM`)—no SPIFFS/LittleFS setup or app installation required.
* **Two-Layer Security:**
  * *Wi-Fi Layer:* WPA2-PSK password on the `AirGap-AP` network.
  * *App Layer:* First user sets a `chatId`, `pin`, and `maxUsers` (2–8) to lock the session; subsequent users must match the credentials to join.
* **Dynamic Capacity WebSocket Chat:** Asynchronous WebSockets (`ESPAsyncWebServer` + `AsyncTCP`) with `JOIN`/`LEAVE` status indicators and lockout once the room hits capacity.
* **Ephemeral RAM Buffer:** Circular buffer storing the last 10 messages in RAM for quick reconnects; automatically wiped (along with credentials and capacity) when the room empties or the board resets.
* **Hardware Status LED:** Onboard LED (GPIO 2) blinks slowly while waiting for users and stays solid when the room is full.

## 3. Tech Stack & Libraries
* **Hardware:** ESP32 Dev Module
* **Framework:** Arduino Core for ESP32 (`WiFi.h`, `DNSServer.h`)
* **External Libraries:**
  * `ESPAsyncWebServer` (ESP32Async fork)
  * `AsyncTCP` (ESP32Async fork)
  * `ArduinoJson`
* **Frontend:** Single-file HTML5 / CSS3 / Vanilla JS (`PROGMEM`) using native browser `WebSocket` API (no external CDNs).

## 4. Repository Structure
```text
AirGap/
├── README.md          # Setup instructions, architecture overview, v1 trade-offs
├── BLUEPRINT.md       # This file
└── src/
    ├── main.ino       # SoftAP, DNSServer, AsyncWebServer, Auth & dynamic WebSocket logic
    └── web_ui.h       # Embedded PROGMEM dark-mode HTML/CSS/JS client

// Client -> Server: Join & authenticate (maxUsers only used by first user)
{"type": "join", "user": "User-1", "chatId": "room-07", "pin": "4829", "maxUsers": 4}

// Server -> Client: Auth accepted
{"type": "auth_ok", "user": "User-1", "online": 1, "max": 4}

// Server -> Client: Auth rejected or room full
{"type": "error", "msg": "Invalid Chat ID or PIN."}

// Client <-> Server: Chat message (authenticated clients only)
{"type": "msg", "user": "User-2", "text": "Connected to AirGap."}

// Server -> All Authenticated: Presence update
{"type": "status", "online": 2, "max": 4, "text": "Peer joined the room."}
