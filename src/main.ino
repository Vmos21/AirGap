#include <WiFi.h>
#include <DNSServer.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include "web_ui.h"

#define LED_PIN 2

const char* AP_SSID = "AirGap-AP";
const char* AP_PASS = "airgap1234";

IPAddress local_IP(192, 168, 4, 1);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

DNSServer dnsServer;
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// Dynamic room capacity bounded by ESP32 hardware stability
const int HARD_MAX_SLOTS = 8;
int activeMaxUsers = 0;

struct ClientSlot {
  uint32_t id = 0;
  String user = "";
  bool active = false;
};

ClientSlot slots[HARD_MAX_SLOTS];
String activeChatId = "";
String activePin = "";

// Circular RAM buffer for last 10 messages
struct ChatMsg {
  String user;
  String text;
};
const int MAX_HISTORY = 10;
ChatMsg history[MAX_HISTORY];
int historyCount = 0;
int historyIndex = 0;

int getOnlineCount() {
  int count = 0;
  for (int i = 0; i < HARD_MAX_SLOTS; i++) {
    if (slots[i].active) count++;
  }
  return count;
}

int findSlotById(uint32_t id) {
  for (int i = 0; i < HARD_MAX_SLOTS; i++) {
    if (slots[i].active && slots[i].id == id) return i;
  }
  return -1;
}

int findEmptySlot() {
  for (int i = 0; i < activeMaxUsers; i++) {
    if (!slots[i].active) return i;
  }
  return -1;
}

void resetRoomIfEmpty() {
  if (getOnlineCount() == 0) {
    activeChatId = "";
    activePin = "";
    activeMaxUsers = 0;
    historyCount = 0;
    historyIndex = 0;
    Serial.println("Room empty -> credentials, capacity & RAM buffer wiped.");
  }
}

void sendJsonToClient(AsyncWebSocketClient* client, JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  client->text(out);
}

void broadcastJson(JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  for (int i = 0; i < HARD_MAX_SLOTS; i++) {
    if (slots[i].active) {
      AsyncWebSocketClient* c = ws.client(slots[i].id);
      if (c && c->status() == WS_CONNECTED) {
        c->text(out);
      }
    }
  }
}

void handleWebSocketMessage(void* arg, uint8_t* data, size_t len, AsyncWebSocketClient* client) {
  AwsFrameInfo* info = (AwsFrameInfo*)arg;
  if (!(info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT)) return;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, data, len);
  if (err) return;

  const char* type = doc["type"] | "";

  if (strcmp(type, "join") == 0) {
    String user = doc["user"] | "";
    String chatId = doc["chatId"] | "";
    String pin = doc["pin"] | "";
    int requestedMax = doc["maxUsers"] | 2;

    if (user.isEmpty() || chatId.isEmpty() || pin.length() < 4) {
      JsonDocument res;
      res["type"] = "error";
      res["msg"] = "Invalid nickname, Chat ID, or PIN.";
      sendJsonToClient(client, res);
      return;
    }

    int existingSlot = findSlotById(client->id());

    // First user locks the room credentials AND capacity in RAM
    if (getOnlineCount() == 0) {
      if (requestedMax < 2) requestedMax = 2;
      if (requestedMax > HARD_MAX_SLOTS) requestedMax = HARD_MAX_SLOTS;
      activeChatId = chatId;
      activePin = pin;
      activeMaxUsers = requestedMax;
      Serial.printf("Room locked: %s (Max: %d)\n", activeChatId.c_str(), activeMaxUsers);
    } else {
      if (chatId != activeChatId || pin != activePin) {
        JsonDocument res;
        res["type"] = "error";
        res["msg"] = "Invalid Chat ID or PIN.";
        sendJsonToClient(client, res);
        return;
      }
      if (existingSlot == -1 && getOnlineCount() >= activeMaxUsers) {
        JsonDocument res;
        res["type"] = "error";
        res["msg"] = "Room full (" + String(getOnlineCount()) + "/" + String(activeMaxUsers) + " active).";
        sendJsonToClient(client, res);
        return;
      }
    }

    // Assign slot
    int targetSlot = (existingSlot != -1) ? existingSlot : findEmptySlot();
    if (targetSlot == -1) {
      JsonDocument res;
      res["type"] = "error";
      res["msg"] = "No slots available.";
      sendJsonToClient(client, res);
      return;
    }
    slots[targetSlot].id = client->id();
    slots[targetSlot].user = user;
    slots[targetSlot].active = true;

    // Confirm auth
    JsonDocument ok;
    ok["type"] = "auth_ok";
    ok["user"] = user;
    ok["online"] = getOnlineCount();
    ok["max"] = activeMaxUsers;
    sendJsonToClient(client, ok);

    // Replay last messages from RAM
    int start = (historyCount < MAX_HISTORY) ? 0 : historyIndex;
    for (int i = 0; i < historyCount; i++) {
      int idx = (start + i) % MAX_HISTORY;
      JsonDocument m;
      m["type"] = "msg";
      m["user"] = history[idx].user;
      m["text"] = history[idx].text;
      sendJsonToClient(client, m);
    }

    // Notify all users in room
    JsonDocument status;
    status["type"] = "status";
    status["online"] = getOnlineCount();
    status["max"] = activeMaxUsers;
    status["text"] = user + " joined the room.";
    broadcastJson(status);
    return;
  }

  if (strcmp(type, "msg") == 0) {
    int slot = findSlotById(client->id());
    if (slot == -1) return; // Block unauthenticated clients

    String text = doc["text"] | "";
    if (text.isEmpty()) return;

    // Store in circular RAM buffer
    history[historyIndex].user = slots[slot].user;
    history[historyIndex].text = text;
    historyIndex = (historyIndex + 1) % MAX_HISTORY;
    if (historyCount < MAX_HISTORY) historyCount++;

    JsonDocument out;
    out["type"] = "msg";
    out["user"] = slots[slot].user;
    out["text"] = text;
    broadcastJson(out);
  }
}

void onEvent(AsyncWebSocket* server, AsyncWebSocketClient* client, AwsEventType type, void* arg, uint8_t* data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.printf("WS Client #%u connected\n", client->id());
  } else if (type == WS_EVT_DISCONNECT) {
    int slot = findSlotById(client->id());
    if (slot != -1) {
      String leftUser = slots[slot].user;
      slots[slot].active = false;
      slots[slot].id = 0;
      slots[slot].user = "";

      JsonDocument status;
      status["type"] = "status";
      status["online"] = getOnlineCount();
      status["max"] = activeMaxUsers;
      status["text"] = leftUser + " left the room.";
      broadcastJson(status);
      resetRoomIfEmpty();
    }
  } else if (type == WS_EVT_DATA) {
    handleWebSocketMessage(arg, data, len, client);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  delay(500);

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(local_IP, gateway, subnet);
  WiFi.softAP(AP_SSID, AP_PASS, 1, 0, HARD_MAX_SLOTS); // Allow up to 8 Wi-Fi stations

  dnsServer.start(53, "*", local_IP);

  ws.onEvent(onEvent);
  server.addHandler(&ws);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send_P(200, "text/html", index_html);
  });

  server.onNotFound([](AsyncWebServerRequest* request) {
    request->redirect("/");
  });

  server.begin();
  Serial.println("\n--- AirGap: Dynamic Capacity WebSocket Ready ---");
  Serial.print("Open: http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  dnsServer.processNextRequest();
  ws.cleanupClients();

  // Hardware LED status: solid when room is FULL, slow blink otherwise
  static unsigned long lastBlink = 0;
  static bool ledState = false;
  if (activeMaxUsers > 0 && getOnlineCount() == activeMaxUsers) {
    digitalWrite(LED_PIN, HIGH);
  } else if (millis() - lastBlink > 600) {
    lastBlink = millis();
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
  }
}
