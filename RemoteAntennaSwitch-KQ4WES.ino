#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <Preferences.h>
#include <Update.h>

// =====================================================
// Application Info
// =====================================================

const char* APP_NAME = "Remote Antenna Switch";
const char* APP_VERSION = "v1.1.2-svg-settings";

// =====================================================
// Wi-Fi Credentials
// =====================================================

const char* ssid = "ENTER SSID HERE";
const char* password = "ENTER PASSWORD HERE";

// =====================================================
// Relay Pins
// Active LOW relay board assumed
// =====================================================

const int relayPins[4] = {5, 18, 19, 23};

bool relayState[4] = {false, false, false, false};

String relayNames[4] = {
  "Antenna 1",
  "Antenna 2",
  "Antenna 3",
  "Antenna 4"
};

// =====================================================
// Preferences / Server
// =====================================================

Preferences prefs;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// =====================================================
// Network Settings
// =====================================================

bool useStaticIP = false;

String staticIP = "192.168.1.50";
String staticGateway = "192.168.1.1";
String staticSubnet = "255.255.255.0";
String staticDNS = "8.8.8.8";

// =====================================================
// Utility
// =====================================================

String jsonEscape(String input) {
  input.replace("\\", "\\\\");
  input.replace("\"", "\\\"");
  input.replace("\n", "\\n");
  input.replace("\r", "");
  return input;
}

bool parseIPAddress(String value, IPAddress &ip) {
  value.trim();
  return ip.fromString(value);
}

String getAppInfoJson() {
  String json = "{";
  json += "\"appName\":\"" + jsonEscape(String(APP_NAME)) + "\",";
  json += "\"appVersion\":\"" + jsonEscape(String(APP_VERSION)) + "\",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\"";
  json += "}";
  return json;
}

// =====================================================
// Main Control Page
// =====================================================

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Remote Antenna Switch</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body {
      font-family: Arial, sans-serif;
      background: #111;
      color: #fff;
      text-align: center;
      margin: 0;
      padding: 20px;
    }

    h2 {
      margin-top: 10px;
      margin-bottom: 5px;
      font-size: 42px;
    }

    .version {
      color: #aaa;
      font-size: 20px;
      margin-bottom: 34px;
    }

    .topbar {
      display: flex;
      justify-content: flex-end;
      max-width: 1040px;
      margin: 0 auto 10px auto;
    }

    .settings {
      color: #fff;
      text-decoration: none;
      background: #333;
      padding: 14px;
      border-radius: 14px;
      width: 46px;
      height: 46px;
      display: flex;
      align-items: center;
      justify-content: center;
    }

    .settings svg {
      width: 28px;
      height: 28px;
      display: block;
    }

    .grid {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 28px;
      max-width: 1040px;
      margin: 20px auto;
    }

    button {
      font-size: 32px;
      font-weight: bold;
      padding: 58px 10px;
      border: none;
      border-radius: 22px;
      color: white;
      cursor: pointer;
      min-height: 160px;
    }

    .off {
      background: #c40026;
    }

    .on {
      background: #0b8f2a;
    }

    .status {
      margin-top: 38px;
      font-size: 24px;
      color: #bbb;
    }

    @media (max-width: 700px) {
      h2 {
        font-size: 32px;
      }

      .version {
        font-size: 15px;
      }

      .grid {
        grid-template-columns: 1fr;
        gap: 16px;
      }

      button {
        min-height: 100px;
        padding: 32px 10px;
        font-size: 26px;
      }
    }
  </style>
</head>
<body>
  <div class="topbar">
    <a class="settings" href="/settings" aria-label="Settings">
      <svg viewBox="0 0 24 24" fill="white" aria-hidden="true">
        <path d="M19.43 12.98c.04-.32.07-.65.07-.98s-.02-.66-.07-.98l2.11-1.65c.19-.15.24-.42.12-.64l-2-3.46c-.12-.22-.37-.31-.6-.22l-2.49 1a7.28 7.28 0 0 0-1.69-.98L14.5 2.42A.5.5 0 0 0 14 2h-4a.5.5 0 0 0-.5.42L9.12 5.07c-.61.23-1.18.55-1.69.98l-2.49-1a.5.5 0 0 0-.6.22l-2 3.46c-.12.22-.07.49.12.64l2.11 1.65c-.04.32-.07.65-.07.98s.02.66.07.98l-2.11 1.65a.5.5 0 0 0-.12.64l2 3.46c.12.22.37.31.6.22l2.49-1c.51.4 1.08.73 1.69.98l.38 2.65c.04.24.25.42.5.42h4c.25 0 .46-.18.5-.42l.38-2.65c.61-.23 1.18-.55 1.69-.98l2.49 1c.23.08.48 0 .6-.22l2-3.46a.5.5 0 0 0-.12-.64l-2.11-1.65ZM12 15.5A3.5 3.5 0 1 1 12 8a3.5 3.5 0 0 1 0 7.5Z"/>
      </svg>
    </a>
  </div>

  <h2>Remote Antenna Switch</h2>
  <div class="version" id="version">Loading version...</div>

  <div class="grid">
    <button id="btn0" class="off" onclick="toggleRelay(0)">Antenna 1</button>
    <button id="btn1" class="off" onclick="toggleRelay(1)">Antenna 2</button>
    <button id="btn2" class="off" onclick="toggleRelay(2)">Antenna 3</button>
    <button id="btn3" class="off" onclick="toggleRelay(3)">Antenna 4</button>
  </div>

  <div class="status" id="status">Connecting...</div>

  <script>
    let gateway = `ws://${window.location.hostname}/ws`;
    let websocket;

    async function loadAppInfo() {
      try {
        const response = await fetch("/app-info");
        const data = await response.json();
        document.getElementById("version").innerText =
          data.appName + " " + data.appVersion + " | " + data.ip;
      } catch (e) {
        document.getElementById("version").innerText = "Version unavailable";
      }
    }

    function initWebSocket() {
      websocket = new WebSocket(gateway);

      websocket.onopen = function() {
        document.getElementById("status").innerText = "Connected";
      };

      websocket.onclose = function() {
        document.getElementById("status").innerText = "Disconnected - retrying...";
        setTimeout(initWebSocket, 2000);
      };

      websocket.onmessage = function(event) {
        let data = JSON.parse(event.data);

        for (let i = 0; i < 4; i++) {
          let btn = document.getElementById("btn" + i);

          if (data.names && data.names[i]) {
            btn.innerText = data.names[i];
          }

          if (data.states && data.states[i]) {
            btn.className = "on";
          } else {
            btn.className = "off";
          }
        }
      };
    }

    function toggleRelay(id) {
      if (websocket && websocket.readyState === WebSocket.OPEN) {
        websocket.send(JSON.stringify({
          action: "toggle",
          id: id
        }));
      }
    }

    window.onload = function() {
      loadAppInfo();
      initWebSocket();
    };
  </script>
</body>
</html>
)rawliteral";

// =====================================================
// Settings Page
// =====================================================

const char settings_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Antenna Switch Settings</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body {
      font-family: Arial, sans-serif;
      background: #111;
      color: #fff;
      margin: 0;
      padding: 20px;
    }

    .container {
      max-width: 560px;
      margin: 0 auto;
    }

    h2, h3 {
      text-align: center;
    }

    .version {
      color: #aaa;
      font-size: 13px;
      text-align: center;
      margin-top: -8px;
      margin-bottom: 18px;
    }

    label {
      display: block;
      margin-top: 12px;
      font-size: 14px;
      color: #ccc;
    }

    input[type="text"] {
      width: 100%;
      box-sizing: border-box;
      padding: 10px;
      font-size: 16px;
      border-radius: 8px;
      border: none;
      margin-top: 4px;
    }

    .checkbox-row {
      margin-top: 18px;
      display: flex;
      align-items: center;
      gap: 10px;
    }

    button {
      width: 100%;
      margin-top: 20px;
      padding: 14px;
      font-size: 18px;
      border: none;
      border-radius: 10px;
      background: #0b8f2a;
      color: white;
      cursor: pointer;
    }

    .secondary {
      display: block;
      text-align: center;
      text-decoration: none;
      color: white;
      background: #333;
      padding: 12px;
      border-radius: 10px;
      margin-top: 15px;
    }

    .warning {
      color: #ffd166;
      font-size: 13px;
      line-height: 1.4;
      margin-top: 10px;
    }

    hr {
      border: 0;
      border-top: 1px solid #444;
      margin: 28px 0;
    }
  </style>
</head>
<body>
  <div class="container">
    <h2>Antenna Switch Settings</h2>
    <div class="version" id="version">Loading version...</div>

    <h3>Rename Antennas</h3>

    <form method="POST" action="/save-names">
      <label for="name0">Antenna 1 Name</label>
      <input type="text" id="name0" name="name0">

      <label for="name1">Antenna 2 Name</label>
      <input type="text" id="name1" name="name1">

      <label for="name2">Antenna 3 Name</label>
      <input type="text" id="name2" name="name2">

      <label for="name3">Antenna 4 Name</label>
      <input type="text" id="name3" name="name3">

      <button type="submit">Save Antenna Names</button>
    </form>

    <hr>

    <h3>Network Settings</h3>

    <form method="POST" action="/save-network">
      <div class="checkbox-row">
        <input type="checkbox" id="useStatic" name="useStatic" value="1">
        <label for="useStatic" style="margin:0;">Use Static IP</label>
      </div>

      <label for="staticIP">Static IP</label>
      <input type="text" id="staticIP" name="staticIP" placeholder="192.168.1.50">

      <label for="staticGateway">Gateway</label>
      <input type="text" id="staticGateway" name="staticGateway" placeholder="192.168.1.1">

      <label for="staticSubnet">Subnet Mask</label>
      <input type="text" id="staticSubnet" name="staticSubnet" placeholder="255.255.255.0">

      <label for="staticDNS">DNS</label>
      <input type="text" id="staticDNS" name="staticDNS" placeholder="8.8.8.8">

      <div class="warning">
        Saving network settings will reboot the ESP32. If the new static IP is incorrect,
        reconnect using the new address.
      </div>

      <button type="submit">Save Network Settings & Reboot</button>
    </form>

    <hr>

    <a class="secondary" href="/update">OTA Firmware Update</a>
    <a class="secondary" href="/app-info">View App Info JSON</a>
    <a class="secondary" href="/">Back to Control</a>
  </div>

  <script>
    async function loadSettings() {
      const infoResponse = await fetch("/app-info");
      const info = await infoResponse.json();

      document.getElementById("version").innerText =
        info.appName + " " + info.appVersion + " | " + info.ip;

      const namesResponse = await fetch("/get-names");
      const namesData = await namesResponse.json();

      for (let i = 0; i < 4; i++) {
        document.getElementById("name" + i).value = namesData.names[i];
      }

      const configResponse = await fetch("/get-config");
      const config = await configResponse.json();

      document.getElementById("useStatic").checked = config.useStatic;
      document.getElementById("staticIP").value = config.staticIP;
      document.getElementById("staticGateway").value = config.staticGateway;
      document.getElementById("staticSubnet").value = config.staticSubnet;
      document.getElementById("staticDNS").value = config.staticDNS;
    }

    window.onload = loadSettings;
  </script>
</body>
</html>
)rawliteral";

// =====================================================
// OTA Page
// =====================================================

const char update_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>OTA Update</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body {
      font-family: Arial, sans-serif;
      background: #111;
      color: #fff;
      padding: 20px;
      margin: 0;
    }

    .container {
      max-width: 560px;
      margin: 0 auto;
      text-align: center;
    }

    .version {
      color: #aaa;
      font-size: 13px;
      margin-top: -8px;
      margin-bottom: 20px;
    }

    input[type="file"] {
      width: 100%;
      margin-top: 20px;
      background: #222;
      padding: 12px;
      border-radius: 8px;
      color: white;
      box-sizing: border-box;
    }

    button {
      width: 100%;
      margin-top: 20px;
      padding: 14px;
      font-size: 18px;
      border: none;
      border-radius: 10px;
      background: #0b8f2a;
      color: white;
      cursor: pointer;
    }

    .secondary {
      display: block;
      text-align: center;
      text-decoration: none;
      color: white;
      background: #333;
      padding: 12px;
      border-radius: 10px;
      margin-top: 15px;
    }

    .warning {
      color: #ffd166;
      font-size: 14px;
      line-height: 1.4;
      margin-top: 20px;
    }

    #progressOuter {
      width: 100%;
      background: #333;
      border-radius: 8px;
      margin-top: 20px;
      overflow: hidden;
      height: 22px;
    }

    #progressInner {
      height: 22px;
      width: 0%;
      background: #0b8f2a;
      text-align: center;
      color: white;
      font-size: 13px;
      line-height: 22px;
    }

    #status {
      color: #ddd;
      min-height: 20px;
    }
  </style>
</head>
<body>
  <div class="container">
    <h2>OTA Firmware Update</h2>
    <div class="version" id="version">Loading version...</div>

    <div class="warning">
      Upload a compiled ESP32 firmware <strong>.bin</strong> file.
      Use the file ending in <strong>.ino.bin</strong>, not bootloader or partition binaries.
    </div>

    <form id="uploadForm">
      <input type="file" id="firmware" name="firmware" accept=".bin" required>
      <button type="submit">Upload Firmware</button>
    </form>

    <div id="progressOuter">
      <div id="progressInner">0%</div>
    </div>

    <p id="status"></p>

    <a class="secondary" href="/settings">Back to Settings</a>
    <a class="secondary" href="/">Back to Control</a>
  </div>

  <script>
    async function loadAppInfo() {
      try {
        const response = await fetch("/app-info");
        const data = await response.json();
        document.getElementById("version").innerText =
          "Current: " + data.appName + " " + data.appVersion + " | " + data.ip;
      } catch (e) {
        document.getElementById("version").innerText = "Version unavailable";
      }
    }

    document.getElementById("uploadForm").addEventListener("submit", function(e) {
      e.preventDefault();

      const fileInput = document.getElementById("firmware");
      const file = fileInput.files[0];

      if (!file) {
        alert("Choose a .bin file first.");
        return;
      }

      const formData = new FormData();
      formData.append("firmware", file);

      const xhr = new XMLHttpRequest();

      xhr.upload.addEventListener("progress", function(e) {
        if (e.lengthComputable) {
          const percent = Math.round((e.loaded / e.total) * 100);
          document.getElementById("progressInner").style.width = percent + "%";
          document.getElementById("progressInner").innerText = percent + "%";
        }
      });

      xhr.onreadystatechange = function() {
        if (xhr.readyState === 4) {
          document.getElementById("status").innerText = xhr.responseText;
        }
      };

      xhr.open("POST", "/update", true);
      xhr.send(formData);
    });

    window.onload = loadAppInfo;
  </script>
</body>
</html>
)rawliteral";

// =====================================================
// WebSocket
// =====================================================

void notifyClients() {
  String json = "{\"states\":[";

  for (int i = 0; i < 4; i++) {
    json += relayState[i] ? "true" : "false";
    if (i < 3) json += ",";
  }

  json += "],\"names\":[";

  for (int i = 0; i < 4; i++) {
    json += "\"" + jsonEscape(relayNames[i]) + "\"";
    if (i < 3) json += ",";
  }

  json += "],\"appVersion\":\"";
  json += jsonEscape(String(APP_VERSION));
  json += "\"}";

  ws.textAll(json);
}

void selectRelay(int relayID) {
  if (relayID < 0 || relayID > 3) return;

  for (int i = 0; i < 4; i++) {
    relayState[i] = false;
    digitalWrite(relayPins[i], HIGH);
  }

  relayState[relayID] = true;
  digitalWrite(relayPins[relayID], LOW);

  prefs.putInt("lastRelay", relayID);

  notifyClients();
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;

  if (info->final &&
      info->index == 0 &&
      info->len == len &&
      info->opcode == WS_TEXT) {

    data[len] = 0;
    String msg = (char*)data;

    if (msg.indexOf("\"action\":\"toggle\"") >= 0) {
      int idStart = msg.indexOf("\"id\":") + 5;
      int idEnd = msg.indexOf("}", idStart);

      if (idStart > 4 && idEnd > idStart) {
        int relayID = msg.substring(idStart, idEnd).toInt();
        selectRelay(relayID);
      }
    }
  }
}

void onWsEvent(
  AsyncWebSocket *server,
  AsyncWebSocketClient *client,
  AwsEventType type,
  void *arg,
  uint8_t *data,
  size_t len
) {
  if (type == WS_EVT_CONNECT) {
    notifyClients();
  } else if (type == WS_EVT_DATA) {
    handleWebSocketMessage(arg, data, len);
  }
}

// =====================================================
// Web Handlers
// =====================================================

void onRoot(AsyncWebServerRequest *request) {
  request->send_P(200, "text/html", index_html);
}

void onSettings(AsyncWebServerRequest *request) {
  request->send_P(200, "text/html", settings_html);
}

void onUpdatePage(AsyncWebServerRequest *request) {
  request->send_P(200, "text/html", update_html);
}

void onAppInfo(AsyncWebServerRequest *request) {
  request->send(200, "application/json", getAppInfoJson());
}

void onGetNames(AsyncWebServerRequest *request) {
  String json = "{\"names\":[";

  for (int i = 0; i < 4; i++) {
    json += "\"" + jsonEscape(relayNames[i]) + "\"";
    if (i < 3) json += ",";
  }

  json += "]}";

  request->send(200, "application/json", json);
}

void onGetConfig(AsyncWebServerRequest *request) {
  String json = "{";
  json += "\"useStatic\":" + String(useStaticIP ? "true" : "false") + ",";
  json += "\"staticIP\":\"" + jsonEscape(staticIP) + "\",";
  json += "\"staticGateway\":\"" + jsonEscape(staticGateway) + "\",";
  json += "\"staticSubnet\":\"" + jsonEscape(staticSubnet) + "\",";
  json += "\"staticDNS\":\"" + jsonEscape(staticDNS) + "\",";
  json += "\"appName\":\"" + jsonEscape(String(APP_NAME)) + "\",";
  json += "\"appVersion\":\"" + jsonEscape(String(APP_VERSION)) + "\"";
  json += "}";

  request->send(200, "application/json", json);
}

void onSaveNames(AsyncWebServerRequest *request) {
  for (int i = 0; i < 4; i++) {
    String paramName = "name" + String(i);

    if (request->hasParam(paramName, true)) {
      String newName = request->getParam(paramName, true)->value();
      newName.trim();

      if (newName.length() > 0) {
        relayNames[i] = newName;
        prefs.putString(("name" + String(i)).c_str(), relayNames[i]);
      }
    }
  }

  notifyClients();

  request->redirect("/settings");
}

void onSaveNetwork(AsyncWebServerRequest *request) {
  useStaticIP = request->hasParam("useStatic", true);

  if (request->hasParam("staticIP", true)) {
    staticIP = request->getParam("staticIP", true)->value();
    staticIP.trim();
  }

  if (request->hasParam("staticGateway", true)) {
    staticGateway = request->getParam("staticGateway", true)->value();
    staticGateway.trim();
  }

  if (request->hasParam("staticSubnet", true)) {
    staticSubnet = request->getParam("staticSubnet", true)->value();
    staticSubnet.trim();
  }

  if (request->hasParam("staticDNS", true)) {
    staticDNS = request->getParam("staticDNS", true)->value();
    staticDNS.trim();
  }

  prefs.putBool("useStatic", useStaticIP);
  prefs.putString("staticIP", staticIP);
  prefs.putString("gateway", staticGateway);
  prefs.putString("subnet", staticSubnet);
  prefs.putString("dns", staticDNS);

  request->send(
    200,
    "text/html",
    "<html><body style='font-family:Arial;background:#111;color:white;text-align:center;padding:30px;'>"
    "<h2>Network settings saved.</h2>"
    "<p>The ESP32 is rebooting now.</p>"
    "<p>If you enabled static IP, reconnect using the new address.</p>"
    "</body></html>"
  );

  delay(500);
  ESP.restart();
}

// =====================================================
// OTA Handler
// =====================================================

void setupOTA() {
  server.on("/update", HTTP_GET, onUpdatePage);

  server.on(
    "/update",
    HTTP_POST,
    [](AsyncWebServerRequest *request) {
      bool updateOK = !Update.hasError();

      AsyncWebServerResponse *response = request->beginResponse(
        200,
        "text/plain",
        updateOK ? "Firmware update successful. Rebooting..." : "Firmware update failed."
      );

      response->addHeader("Connection", "close");
      request->send(response);

      if (updateOK) {
        delay(700);
        ESP.restart();
      }
    },
    [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
      if (!index) {
        Serial.printf("OTA update started: %s\n", filename.c_str());

        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
          Update.printError(Serial);
        }
      }

      if (!Update.hasError()) {
        if (Update.write(data, len) != len) {
          Update.printError(Serial);
        }
      }

      if (final) {
        if (Update.end(true)) {
          Serial.printf("OTA update complete: %u bytes\n", index + len);
        } else {
          Update.printError(Serial);
        }
      }
    }
  );
}

// =====================================================
// Preferences
// =====================================================

void loadPreferences() {
  prefs.begin("antenna", false);

  for (int i = 0; i < 4; i++) {
    relayNames[i] = prefs.getString(("name" + String(i)).c_str(), relayNames[i]);
  }

  useStaticIP = prefs.getBool("useStatic", false);
  staticIP = prefs.getString("staticIP", staticIP);
  staticGateway = prefs.getString("gateway", staticGateway);
  staticSubnet = prefs.getString("subnet", staticSubnet);
  staticDNS = prefs.getString("dns", staticDNS);
}

// =====================================================
// Wi-Fi
// =====================================================

void connectWiFi() {
  WiFi.mode(WIFI_STA);

  if (useStaticIP) {
    IPAddress localIP;
    IPAddress gateway;
    IPAddress subnet;
    IPAddress dns;

    bool validConfig =
      parseIPAddress(staticIP, localIP) &&
      parseIPAddress(staticGateway, gateway) &&
      parseIPAddress(staticSubnet, subnet) &&
      parseIPAddress(staticDNS, dns);

    if (validConfig) {
      Serial.println("Using static IP configuration:");
      Serial.println("IP: " + staticIP);
      Serial.println("Gateway: " + staticGateway);
      Serial.println("Subnet: " + staticSubnet);
      Serial.println("DNS: " + staticDNS);

      if (!WiFi.config(localIP, gateway, subnet, dns)) {
        Serial.println("WiFi.config failed. Falling back to DHCP.");
      }
    } else {
      Serial.println("Invalid static IP settings. Falling back to DHCP.");
    }
  } else {
    Serial.println("Using DHCP.");
  }

  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected.");
  Serial.println("IP: " + WiFi.localIP().toString());
}

// =====================================================
// Setup / Loop
// =====================================================

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("====================================");
  Serial.println(APP_NAME);
  Serial.print("Application Version: ");
  Serial.println(APP_VERSION);
  Serial.println("Static IP + OTA + SVG Settings Button");
  Serial.println("====================================");

  for (int i = 0; i < 4; i++) {
    pinMode(relayPins[i], OUTPUT);
    digitalWrite(relayPins[i], HIGH);
  }

  loadPreferences();

  int savedRelay = prefs.getInt("lastRelay", -1);

  if (savedRelay >= 0 && savedRelay < 4) {
    relayState[savedRelay] = true;
    digitalWrite(relayPins[savedRelay], LOW);
  }

  connectWiFi();

  ws.onEvent(onWsEvent);
  server.addHandler(&ws);

  server.on("/", HTTP_GET, onRoot);
  server.on("/settings", HTTP_GET, onSettings);
  server.on("/app-info", HTTP_GET, onAppInfo);
  server.on("/get-names", HTTP_GET, onGetNames);
  server.on("/get-config", HTTP_GET, onGetConfig);
  server.on("/save-names", HTTP_POST, onSaveNames);
  server.on("/save-network", HTTP_POST, onSaveNetwork);

  setupOTA();

  server.begin();

  Serial.println("HTTP server started.");
  Serial.println("Control page: http://" + WiFi.localIP().toString() + "/");
  Serial.println("Settings page: http://" + WiFi.localIP().toString() + "/settings");
  Serial.println("OTA page: http://" + WiFi.localIP().toString() + "/update");
  Serial.println("App info: http://" + WiFi.localIP().toString() + "/app-info");
}

void loop() {
  ws.cleanupClients();
}