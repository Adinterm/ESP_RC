#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WebSocketsServer.h> //WebSockets by Markus Sattler

// WiFi Configuration
const char* ssid = "SSID";
const char* password = "Password";

// Static IP Configuration
IPAddress local_IP(192, 168, 1, 50);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);

// Pin Definitions (Wemos D1 Mini Labels)
#define R_LEFT  16 // D0
#define R_RIGHT 13 // D7
#define R_FWD   12 // D6
#define R_BWD   14 // D5

ESP8266WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

// --- Motor Logic ---
void stopAll() {
  digitalWrite(R_LEFT, HIGH);
  digitalWrite(R_RIGHT, HIGH);
  digitalWrite(R_FWD, HIGH);
  digitalWrite(R_BWD, HIGH);
}

// --- WebSocket Handler ---
void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.printf("[%u] Disconnected!\n", num);
      stopAll(); // Safety stop on disconnect
      break;
      
    case WStype_CONNECTED:
      Serial.printf("[%u] Connected!\n", num);
      break;
      
    case WStype_TEXT:
      // Payload format example: "F1" (Forward On), "F0" (Forward Off)
      char dir = payload[0];
      int state = (payload[1] == '1') ? LOW : HIGH; // Active Low Logic

      if (dir == 'F') digitalWrite(R_FWD, state);
      else if (dir == 'B') digitalWrite(R_BWD, state);
      else if (dir == 'L') digitalWrite(R_LEFT, state);
      else if (dir == 'R') digitalWrite(R_RIGHT, state);
      break;
  }
}

// --- HTML Interface ---
const char HTML_CONTENT[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <style>
    body { background:#111; color:white; font-family:sans-serif; text-align:center; margin:0; overflow:hidden; user-select:none; -webkit-user-select:none; }
    .container { display: flex; flex-direction: column; align-items: center; justify-content: center; height: 100vh; }
    .grid { display:grid; grid-template-columns:repeat(3, 90px); grid-gap:20px; }
    button { 
      width:90px; height:90px; font-size:40px; border:none; border-radius:20px; 
      background:#333; color:white; touch-action:none; outline:none;
      transition: background 0.1s;
    }
    button:active, .active { background:#00bcd4 !important; transform: scale(0.9); }
    .stop-btn { background:#d32f2f; font-size:25px; }
    .status { margin-bottom: 20px; font-size: 14px; color: #666; }
  </style>
</head>
<body>
  <div class="container">
    <h2>ESP RC 2026</h2>
    <div id="status" class="status">Connecting...</div>
    <div class="grid">
      <div></div>
      <button id="btnF" ontouchstart="send('F',1)" ontouchend="send('F',0)" onmousedown="send('F',1)" onmouseup="send('F',0)">↑</button>
      <div></div>
      <button id="btnL" ontouchstart="send('L',1)" ontouchend="send('L',0)" onmousedown="send('L',1)" onmouseup="send('L',0)">←</button>
      <button class="stop-btn" onclick="emergencyStop()">STOP</button>
      <button id="btnR" ontouchstart="send('R',1)" ontouchend="send('R',0)" onmousedown="send('R',1)" onmouseup="send('R',0)">→</button>
      <div></div>
      <button id="btnB" ontouchstart="send('B',1)" ontouchend="send('B',0)" onmousedown="send('B',1)" onmouseup="send('B',0)">↓</button>
      <div></div>
    </div>
  </div>

  <script>
    var gateway = `ws://${window.location.hostname}:81/`;
    var websocket;
    var statusEl = document.getElementById('status');

    function initWebSocket() {
      websocket = new WebSocket(gateway);
      websocket.onopen = () => { statusEl.innerText = "Connected"; statusEl.style.color = "#4CAF50"; };
      websocket.onclose = () => { statusEl.innerText = "Disconnected - Retrying..."; statusEl.style.color = "#f44336"; setTimeout(initWebSocket, 2000); };
    }

    function send(dir, state) {
      if (websocket.readyState === WebSocket.OPEN) {
        websocket.send(dir + state);
      }
    }

    function emergencyStop() {
      send('F', 0); send('B', 0); send('L', 0); send('R', 0);
    }

    window.onload = initWebSocket;
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", HTML_CONTENT);
}

// --- Setup & Loop ---
void setup() {
  Serial.begin(115200);

  // Initialize Pins
  pinMode(R_LEFT, OUTPUT);  digitalWrite(R_LEFT, HIGH);
  pinMode(R_RIGHT, OUTPUT); digitalWrite(R_RIGHT, HIGH);
  pinMode(R_FWD, OUTPUT);   digitalWrite(R_FWD, HIGH);
  pinMode(R_BWD, OUTPUT);   digitalWrite(R_BWD, HIGH);

  // WiFi Setup
  WiFi.config(local_IP, gateway, subnet);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
  Serial.println(WiFi.localIP());

  // Server Setup
  server.on("/", handleRoot);
  server.begin();

  // WebSocket Setup
  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);
}

void loop() {
  webSocket.loop();
  server.handleClient();
}
