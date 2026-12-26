#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no" />
  <title>AirGap</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
    body { background: #050505; color: #f1f1f1; height: 100dvh; display: flex; flex-direction: column; overflow: hidden; }
    header { background: #0d0d0f; border-bottom: 1px solid #1f1f23; padding: 14px 16px; display: flex; justify-content: space-between; align-items: center; }
    .brand { font-weight: 700; letter-spacing: 1.5px; font-size: 16px; color: #ffffff; }
    .status { font-size: 12px; color: #888; display: flex; align-items: center; gap: 6px; }
    .dot { width: 8px; height: 8px; border-radius: 50%; background: #444; }
    .dot.online { background: #22c55e; }
    #login-screen { flex: 1; display: flex; align-items: center; justify-content: center; padding: 20px; }
    .card { width: 100%; max-width: 340px; background: #0d0d0f; border: 1px solid #1f1f23; border-radius: 12px; padding: 24px; display: flex; flex-direction: column; gap: 14px; }
    .card h2 { font-size: 18px; font-weight: 600; text-align: center; }
    .card p { font-size: 12px; color: #777; text-align: center; margin-top: -8px; }
    input { background: #141417; border: 1px solid #27272a; color: #fff; padding: 12px; border-radius: 8px; font-size: 14px; outline: none; }
    input:focus { border-color: #52525b; }
    button { background: #f4f4f5; color: #050505; border: none; padding: 12px; border-radius: 8px; font-weight: 600; font-size: 14px; cursor: pointer; }
    button:active { opacity: 0.85; }
    #chat-screen { flex: 1; display: none; flex-direction: column; overflow: hidden; }
    #messages { flex: 1; overflow-y: auto; padding: 16px; display: flex; flex-direction: column; gap: 10px; }
    .msg { max-width: 80%; padding: 10px 12px; border-radius: 10px; font-size: 14px; line-height: 1.4; word-break: break-word; background: #141417; border: 1px solid #27272a; align-self: flex-start; }
    .msg.mine { background: #27272a; border-color: #3f3f46; align-self: flex-end; }
    .msg .sender { font-size: 11px; color: #888; margin-bottom: 3px; display: block; }
    .msg.sys { align-self: center; background: transparent; border: none; color: #666; font-size: 12px; }
    #input-bar { display: flex; gap: 8px; padding: 12px; background: #0d0d0f; border-top: 1px solid #1f1f23; }
    #msg-input { flex: 1; }
    #send-btn { padding: 0 18px; }
    #error-text { color: #ef4444; font-size: 12px; text-align: center; min-height: 16px; }
    .hint { font-size: 11px; color: #666; margin-top: -8px; }
  </style>
</head>
<body>
  <header>
    <div class="brand">AIRGAP</div>
    <div class="status"><span class="dot" id="dot"></span><span id="status-text">Offline</span></div>
  </header>

  <div id="login-screen">
    <div class="card">
      <h2>Enter Room</h2>
      <p>Offline PIN-Locked Local Chat</p>
      <input id="username" type="text" placeholder="Nickname" maxlength="16" autocomplete="off" />
      <input id="chatId" type="text" placeholder="Chat ID (e.g. room-07)" maxlength="16" autocomplete="off" />
      <input id="pin" type="password" inputmode="numeric" placeholder="4-6 Digit PIN" maxlength="6" />
      <input id="maxUsers" type="number" inputmode="numeric" min="2" max="8" value="2" placeholder="Max Members (2-8)" />
      <span class="hint">Max members is set by the first user (2–8).</span>
      <button id="join-btn">Join Session</button>
      <div id="error-text"></div>
    </div>
  </div>

  <div id="chat-screen">
    <div id="messages"></div>
    <div id="input-bar">
      <input id="msg-input" type="text" placeholder="Type a message..." autocomplete="off" />
      <button id="send-btn">Send</button>
    </div>
  </div>

  <script>
    let ws;
    let myUser = "";
    let myCreds = null;
    const dot = document.getElementById("dot");
    const statusText = document.getElementById("status-text");
    const errorText = document.getElementById("error-text");
    const loginScreen = document.getElementById("login-screen");
    const chatScreen = document.getElementById("chat-screen");
    const messagesDiv = document.getElementById("messages");
    const msgInput = document.getElementById("msg-input");

    function connectWS() {
      ws = new WebSocket(`ws://${location.host}/ws`);
      ws.onopen = () => {
        dot.classList.add("online");
        statusText.textContent = "Connected";
        if (myCreds) {
          ws.send(JSON.stringify(myCreds));
        }
      };
      ws.onclose = () => {
        dot.classList.remove("online");
        statusText.textContent = "Reconnecting...";
        setTimeout(connectWS, 2000);
      };
      ws.onmessage = (event) => {
        const data = JSON.parse(event.data);
        if (data.type === "auth_ok") {
          myUser = data.user;
          loginScreen.style.display = "none";
          chatScreen.style.display = "flex";
          statusText.textContent = `${data.online}/${data.max} Online`;
          errorText.textContent = "";
        } else if (data.type === "error") {
          errorText.textContent = data.msg;
          myCreds = null;
        } else if (data.type === "status") {
          statusText.textContent = `${data.online}/${data.max} Online`;
          addSystemMsg(data.text);
        } else if (data.type === "msg") {
          addMessage(data.user, data.text, data.user === myUser);
        }
      };
    }

    function addMessage(sender, text, isMine) {
      const div = document.createElement("div");
      div.className = "msg" + (isMine ? " mine" : "");
      const s = document.createElement("span");
      s.className = "sender";
      s.textContent = sender;
      const body = document.createElement("div");
      body.textContent = text;
      div.appendChild(s);
      div.appendChild(body);
      messagesDiv.appendChild(div);
      messagesDiv.scrollTop = messagesDiv.scrollHeight;
    }

    function addSystemMsg(text) {
      const div = document.createElement("div");
      div.className = "msg sys";
      div.textContent = text;
      messagesDiv.appendChild(div);
      messagesDiv.scrollTop = messagesDiv.scrollHeight;
    }

    document.getElementById("join-btn").onclick = () => {
      const user = document.getElementById("username").value.trim();
      const chatId = document.getElementById("chatId").value.trim();
      const pin = document.getElementById("pin").value.trim();
      let maxUsers = parseInt(document.getElementById("maxUsers").value, 10) || 2;
      maxUsers = Math.max(2, Math.min(8, maxUsers));

      if (!user || !chatId || pin.length < 4) {
        errorText.textContent = "Enter nickname, Chat ID & 4-6 digit PIN.";
        return;
      }
      myCreds = { type: "join", user, chatId, pin, maxUsers };
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify(myCreds));
      } else {
        errorText.textContent = "Connecting to AirGap...";
      }
    };

    function sendMsg() {
      const text = msgInput.value.trim();
      if (!text || !ws || ws.readyState !== WebSocket.OPEN) return;
      ws.send(JSON.stringify({ type: "msg", user: myUser, text }));
      msgInput.value = "";
    }

    document.getElementById("send-btn").onclick = sendMsg;
    msgInput.addEventListener("keydown", (e) => {
      if (e.key === "Enter") sendMsg();
    });

    connectWS();
  </script>
</body>
</html>
)rawliteral";

#endif
