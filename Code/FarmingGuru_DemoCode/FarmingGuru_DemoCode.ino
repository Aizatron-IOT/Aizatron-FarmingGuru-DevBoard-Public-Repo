#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <Wire.h>
#include <RTClib.h>
#include <U8g2lib.h>
#include <ArduinoJson.h>

#include <Preferences.h> // config

// Serial logging helper functions
#define LOG(x) Serial.println(String("[LOG] ") + x)
#define LOG2(x,y) Serial.println(String("[LOG] ") + x + ": " + String(y))

// Flash storage for config
Preferences prefs;
String dhtType = "DHT11";
int timezoneOffset = 0; // offset in hours (e.g. +2, -6)

// WiFI AP config
const char* apSSID = "Aizatron_FarmingGuru_Demo";
const char* apPassword = "FarmingGuru"; // minimum 8 chars, or none

// OLED Display Configuration
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE); // Using hardware I2C, orientation, no reset pin
// Simple bouncing line animation for OLED
int xPos = 0;
int direction = 1;  // 1 for moving right, -1 for moving left

// DHT Temperature Humidity sensor setup
#define DHTPIN 18
// #define DHTTYPE DHT11
DHT dht(DHTPIN, DHT11);
bool useDHT22 = false;

// Real-Time Clock object
RTC_DS3231 rtc;

// GPIO Config as per board
const int gpioPins[] = {19, 33, 26, 27, 23, 17, 16, 4};
const int lightPin = 34;
const int moisturePin = 35;
const int orientationPin = 15;

WebServer server(80);

void setup() {
  Serial.begin(115200);
  LOG("===== BOOT START =====");

  // Flash get config
  prefs.begin("garden", false);
  // Load dht config
  dhtType = prefs.getString("dht", "DHT11");
  useDHT22 = (dhtType == "DHT22");
  if (useDHT22) {
    dht = DHT(DHTPIN, DHT22);
  } else {
    dht = DHT(DHTPIN, DHT11);
  }
  // Load timezone config
  timezoneOffset = prefs.getInt("tz", 0); // default = 0 (UTC)
  // Print loaded config settings
  LOG2("Loaded DHT type", dhtType);
  String tzStr = (timezoneOffset >= 0 ? "+" : "") + String(timezoneOffset);
  LOG2("Loaded timezone offset", tzStr);
  
  // Initialize OLED Display
  LOG("Initializing OLED...");
  if (!u8g2.begin()) {
    LOG("OLED INIT FAILED!");
  } else {
    LOG("OLED INIT OK");
  }
  
  // Clear the display and write the demo text
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB08_tr);
  // Calculate positions to center each line
  int16_t x1 = (128 - u8g2.getStrWidth("AIZATRON")) / 2;    // Center "AIZATRON"
  int16_t x2 = (128 - u8g2.getStrWidth("FarmingGuru")) / 2; // Center "FarmingGuru"
  int16_t x3 = (128 - u8g2.getStrWidth("Demo")) / 2;        // Center "Demo"

  // Display the three lines of text at the correct positions
  u8g2.drawStr(x1, 16, "AIZATRON");     // Line 1
  u8g2.drawStr(x2, 32, "FarmingGuru");  // Line 2
  u8g2.drawStr(x3, 48, "Demo");         // Line 3
  u8g2.sendBuffer();                    // Transfer to the display
  
  // Initialize GPIOs
  for (int pin : gpioPins) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  pinMode(lightPin, INPUT);
  pinMode(moisturePin, INPUT);
  pinMode(orientationPin, INPUT);

  // Initialize sensors and RTC
  dht.begin();
  if (!rtc.begin()) {
    LOG("RTC INIT FAILED!");
  } else {
    LOG("RTC INIT OK");
  }

  // Start WiFi AP
  LOG("Starting WiFi AP...");
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apSSID, apPassword);

  IPAddress IP = WiFi.softAPIP();

  LOG2("SSID", apSSID);
  LOG2("IP", WiFi.softAPIP().toString());

  delay(3000); // show splash screen

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB08_tr);

  u8g2.drawStr(0, 15, "SSID:");
  u8g2.drawStr(50, 15, apSSID);

  u8g2.drawStr(0, 30, "IP:");
  u8g2.drawStr(50, 30, WiFi.softAPIP().toString().c_str());

  u8g2.sendBuffer();

  // Define web server routes
  LOG("INIT SERVER...");
  server.on("/", handleRoot);
  server.on("/toggle-gpio", handleToggleGPIO);
  server.on("/gpio-status", handleGPIOStatus);
  server.on("/all-off", handleAllOff);
  server.on("/sensor-data", handleSensorData);
  server.on("/get-rtc-time", handleGetRTC);
  server.on("/set-rtc-time", handleSetRTC);
  server.on("/set-timezone", handleSetTimezone);
  server.on("/set-dht", handleSetDHT);
  server.on("/get-config", handleGetConfig);

  server.begin();
  LOG("INIT SERVER COMPLETE");
  LOG("===== BOOT COMPLETE =====");
}

void loop() {
  server.handleClient();
  
  // Clear the display buffer
  u8g2.clearBuffer();
  
  // Draw the vertical line animation
  u8g2.drawVLine(xPos, 0, 64);
  xPos += direction;
  if (xPos >= 127) {
    direction = -1;
  } else if (xPos <= 0) {
    direction = 1;
  }
  u8g2.sendBuffer();
  delay(10); // Add a small delay to control the speed of the movement
}

// Serve the HTML Webpage
void handleRoot() {
  LOG2("HTTP Request", server.uri());
  server.send(200, "text/html; charset=utf-8", R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0"/>
  <title>AIZATRON | FarmingGuru</title>

  <style>
    :root {
      --primary: #4CAF50;
      --primary-dark: #43a047;
      --bg: linear-gradient(135deg, #f4f6f9, #e9eef5);
      --card: #ffffff;
      --text: #333;
      --border: #ddd;
    }

    * {
      box-sizing: border-box;
    }

    body {
      margin: 0;
      font-family: system-ui, -apple-system, Arial, sans-serif;
      background: var(--bg);
      color: var(--text);
      display: flex;
      flex-direction: column;
      align-items: center;
      padding: 20px 10px;
    }

    h1 {
      margin: 5px 0;
      text-align: center;
    }

    .panel {
      background: var(--card);
      border-radius: 16px;
      padding: 20px;
      margin: 15px 0;
      width: 100%;
      max-width: 800px;
      box-shadow: 0 6px 18px rgba(0,0,0,0.08);
      transition: 0.2s ease;
    }

    .panel:hover {
      transform: translateY(-2px);
      box-shadow: 0 10px 25px rgba(0,0,0,0.12);
    }

    .panel h2 {
      text-align: center;
      margin-top: 0;
    }

    .panel p {
      text-align: center;
      margin-bottom: 15px;
      font-size: 0.95em;
      color: #555;
    }

    .grid {
      display: flex;
      flex-wrap: wrap;
      justify-content: center;
      gap: 8px;
    }

    button, select, input {
      padding: 10px 14px;
      border-radius: 10px;
      border: 1px solid var(--border);
      font-size: 0.95em;
      background: white;
      cursor: pointer;
      transition: 0.2s;
    }

    button:hover, select:hover, input:hover {
      border-color: var(--primary);
      box-shadow: 0 2px 8px rgba(0,0,0,0.08);
    }

    button.primary {
      background: var(--primary);
      color: white;
      border: none;
    }

    button.primary:hover {
      background: var(--primary-dark);
    }

    button.active {
      background: var(--primary);
      color: white;
      border-color: var(--primary);
    }

    .data-row {
      text-align: center;
      margin: 8px 0;
      font-size: 1.1em;
    }

    .label {
      font-weight: bold;
    }

    .status {
      text-align: center;
      font-size: 0.85em;
      margin-top: 10px;
      color: #666;
    }

    .divider {
      margin: 15px 0;
      border-top: 1px solid #eee;
    }

    @media (max-width: 500px) {
      .grid {
        flex-direction: column;
      }
    }
  </style>
</head>

<body>

  <h1>AIZATRON</h1>
  <h1>FarmingGuru Demo</h1>

  <!-- GPIO -->
  <div class="panel">
    <h2>GPIO Control</h2>
    <p>Control 8 outputs by toggling them</p>

    <div class="grid" id="gpio-buttons"></div>
    <div class="grid" style="margin-top:10px;">
      <button id="all-off">Turn OFF All</button>
    </div>
  </div>

  <!-- DHT -->
  <div class="panel">
    <h2>DHT Sensor</h2>
    <p>Select DHT sensor type and store config in flash memory</p>

    <div class="grid">
      <select id="dht-select">
        <option value="DHT11">DHT11</option>
        <option value="DHT22">DHT22</option>
      </select>
      <button id="save-dht" class="primary">Save</button>
    </div>

    <div id="dht-status" class="status"></div>
  </div>

  <!-- Sensors -->
  <div class="panel">
    <h2>Sensor Data</h2>
    <p>View DHT and analogue sensor measurements</p>

    <div class="data-row"><span class="label">Temperature:</span> <span id="temp">--</span> °C</div>
    <div class="data-row"><span class="label">Humidity:</span> <span id="humidity">--</span> %</div>
    <div class="data-row"><span class="label">Analogue 1 (Light):</span> <span id="light">--</span></div>
    <div class="data-row"><span class="label">Analogue 2 (Moisture):</span> <span id="moisture">--</span></div>
  </div>

  <!-- RTC -->
  <div class="panel">
    <h2>RTC</h2>
    <p>Test Real-Time-Clock by setting and retrieving time</p>

    <div class="data-row">
      <span class="label">Time:</span> <span id="rtc-time">Loading...</span>
    </div>

    <div class="grid">
      <button id="get-rtc">Refresh</button>
      <button id="set-rtc">Sync System Time</button>
    </div>

    <div class="divider"></div>
    <p>Enter custom time</p>
    <div class="grid">
      <input type="datetime-local" id="custom-time">
      <button id="set-custom">Set Custom Time</button>
    </div>

    <div class="divider"></div>
    <div class="grid">
      <select id="timezone-select"></select>
      <button id="save-timezone" class="primary">Save TZ</button>
    </div>

    <div id="tz-status" class="status"></div>
  </div>

<script>
(() => {
  "use strict";

  const GPIO_PINS = [19,33,26,27,23,17,16,4];
  const REFRESH_INTERVAL = 5000;

  const el = id => document.getElementById(id);

  async function api(url, timeout = 4000) {
    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), timeout);

    try {
      const res = await fetch(url, { signal: controller.signal });
      if (!res.ok) throw new Error(res.status);
      return res;
    } finally {
      clearTimeout(timer);
    }
  }

  function initGPIO() {
    const container = el("gpio-buttons");

    GPIO_PINS.forEach(pin => {
      const btn = document.createElement("button");
      btn.textContent = `Zone ${GPIO_PINS.indexOf(pin)+1}`;
      btn.dataset.pin = pin;

      btn.addEventListener("click", async () => {
        try {
          const res = await api(`/toggle-gpio?pin=${encodeURIComponent(pin)}`);
          const state = await res.text();
          btn.classList.toggle("active", state === "on");
        } catch (e) {
          console.error(e);
        }
      });

      container.appendChild(btn);
    });

    el("all-off").onclick = async () => {
      try {
        await api("/all-off");
        document.querySelectorAll("[data-pin]").forEach(b => b.classList.remove("active"));
      } catch(e){ console.error(e); }
    };
  }

  async function fetchGPIO() {
    try {
      const res = await api("/gpio-status");
      const data = await res.json();

      document.querySelectorAll("[data-pin]").forEach(btn => {
        btn.classList.toggle("active", data[btn.dataset.pin] == 1);
      });
    } catch(e){ console.error(e); }
  }

  async function fetchSensors() {
    try {
      const res = await api("/sensor-data");
      const d = await res.json();

      el("temp").textContent = d.temperature ?? "--";
      el("humidity").textContent = d.humidity ?? "--";
      el("light").textContent = d.light ?? "--";
      el("moisture").textContent = d.moisture ?? "--";

    } catch(e){ console.error(e); }
  }

  async function fetchRTC() {
    try {
      const res = await api("/get-rtc-time");
      el("rtc-time").textContent = await res.text();
    } catch(e){ console.error(e); }
  }

  function formatNow() {
    const n = new Date();
    const pad = (x) => x.toString().padStart(2, "0");
    return `${n.getFullYear()}-${pad(n.getMonth()+1)}-${pad(n.getDate())}T${pad(n.getHours())}:${pad(n.getMinutes())}:${pad(n.getSeconds())}`;
  }

  function initRTC() {
    el("get-rtc").onclick = fetchRTC;

    el("set-rtc").onclick = async () => {
      try {
        await api(`/set-rtc-time?time=${formatNow()}`);
        fetchRTC();
      } catch(e){ console.error(e); }
    };

    el("set-custom").onclick = async () => {
      const val = el("custom-time").value;
      if (!val) return;

      try {
        await api(`/set-rtc-time?time=${encodeURIComponent(val+":00")}`);
        fetchRTC();
      } catch(e){ console.error(e); }
    };
  }

  function initTimezone() {
    const select = el("timezone-select");

    for (let i = -12; i <= 14; i++) {
      const opt = document.createElement("option");
      opt.value = i;
      opt.textContent = `UTC ${i >= 0 ? "+" + i : i}`;
      select.appendChild(opt);
    }

    el("save-timezone").onclick = async () => {
      const val = select.value;
      const status = el("tz-status");

      status.textContent = "Saving...";

      try {
        await api(`/set-timezone?offset=${encodeURIComponent(val)}`);
        status.textContent = "Saved";
      } catch (e) {
        status.textContent = "Error saving";
      }
    };
  }

  async function loadConfig() {
    try {
      const res = await api("/get-config");
      const d = await res.json();

      el("dht-select").value = d.dht || "DHT11";
      el("timezone-select").value = d.timezone ?? 0;

    } catch(e){ console.error(e); }
  }

  function initDHT() {
    el("save-dht").onclick = async () => {
      const type = el("dht-select").value;
      const status = el("dht-status");

      status.textContent = "Saving...";

      try {
        await api(`/set-dht?type=${encodeURIComponent(type)}`);
        status.textContent = "Saved. Restarting...";
      } catch(e){
        status.textContent = "Error saving";
      }
    };
  }

  function init() {
    initGPIO();
    initRTC();
    initDHT();
    initTimezone();
    loadConfig();

    fetchGPIO();
    fetchSensors();
    fetchRTC();

    setInterval(fetchSensors, REFRESH_INTERVAL);
  }

  document.addEventListener("DOMContentLoaded", init);

})();
</script>

</body>
</html>
  )rawliteral");
}

bool isValidPin(int pin) {
  for (int p : gpioPins) {
    if (p == pin) return true;
  }
  return false;
}

// HTML callbacks
void handleToggleGPIO() {
  LOG2("HTTP Request", server.uri());
  for (int i = 0; i < server.args(); i++) {
    LOG2("Arg " + server.argName(i), server.arg(i));
  }
  int pin = server.arg("pin").toInt();

  if (!isValidPin(pin)) {
    server.send(400, "text/plain", "Invalid pin");
    return;
  }

  if (digitalRead(pin) == LOW) {
    digitalWrite(pin, HIGH);
    server.send(200, "text/plain", "on");
  } else {
    digitalWrite(pin, LOW);
    server.send(200, "text/plain", "off");
  }

  // LOG("---- GPIO TOGGLE ----");
  LOG2("GPIO TOGGLE", pin);
  LOG2("New state", digitalRead(pin) == HIGH ? "ON" : "OFF");
}

void handleGPIOStatus() {
  LOG2("HTTP Request", server.uri());
  for (int i = 0; i < server.args(); i++) {
    LOG2("Arg " + server.argName(i), server.arg(i));
  }
  StaticJsonDocument<200> jsonDoc;

  for (int pin : gpioPins) {
    jsonDoc[String(pin)] = digitalRead(pin);
  }

  String response;
  serializeJson(jsonDoc, response);

  server.send(200, "application/json", response);
}

void handleAllOff() {
  LOG2("HTTP Request", server.uri());
  for (int i = 0; i < server.args(); i++) {
    LOG2("Arg " + server.argName(i), server.arg(i));
  }
  for (int pin : gpioPins) {
    digitalWrite(pin, LOW);
  }

  server.send(200, "text/plain", "All GPIOs turned off");
}

void handleSensorData() {
  LOG2("HTTP Request", server.uri());
  for (int i = 0; i < server.args(); i++) {
    LOG2("Arg " + server.argName(i), server.arg(i));
  }
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  int lightLevel = analogRead(lightPin);
  int moistureLevel = analogRead(moisturePin);
  // LOG("---- SENSOR READ ----");
  // LOG2("Temperature", temperature);
  // LOG2("Humidity", humidity);
  // LOG2("Light", lightLevel);
  // LOG2("Moisture", moistureLevel);


  // Check for invalid sensor readings
  if (isnan(temperature)) {
    temperature = -999;  // Use a placeholder value for invalid readings
  }

  if (isnan(humidity)) {
    humidity = -999;  // Use a placeholder value for invalid readings
  }

  // Create a JSON document
  StaticJsonDocument<200> jsonDoc;

  // Add sensor data to JSON
  jsonDoc["temperature"] = isnan(temperature) ? -999 : roundf(temperature * 10) / 10.0;
  jsonDoc["humidity"] = isnan(humidity) ? -999 : roundf(humidity * 10) / 10.0;
  jsonDoc["light"] = lightLevel;
  jsonDoc["moisture"] = moistureLevel;

  // Convert JSON document to string
  String jsonResponse;
  serializeJson(jsonDoc, jsonResponse);

  // Send JSON response
  server.send(200, "application/json; charset=utf-8", jsonResponse);
}

String twoDigits(int number) {
  if (number < 10) return "0" + String(number);
  return String(number);
}

void handleGetRTC() {
  LOG2("HTTP Request", server.uri());
  for (int i = 0; i < server.args(); i++) {
    LOG2("Arg " + server.argName(i), server.arg(i));
  }

  DateTime utc = rtc.now();

  LOG2("RTC raw UTC", String(utc.year()) + "-" + utc.month() + "-" + utc.day() + " " + utc.hour() + ":" + utc.minute() + ":" + utc.second());
  LOG2("Timezone offset (hours)", timezoneOffset);

  DateTime now = utc + TimeSpan(timezoneOffset * 3600);

  LOG2("Computed LOCAL", String(now.year()) + "-" + now.month() + "-" + now.day() + " " + now.hour() + ":" + now.minute() + ":" + now.second());

  String timeStr =
    twoDigits(now.day()) + "/" +
    twoDigits(now.month()) + "/" +
    String(now.year()) + " " +
    twoDigits(now.hour()) + ":" +
    twoDigits(now.minute()) + ":" +
    twoDigits(now.second());

  LOG2("Returned string", timeStr);

  server.send(200, "text/plain", timeStr);
}

void handleSetRTC() {
  LOG2("HTTP Request", server.uri());
  for (int i = 0; i < server.args(); i++) {
    LOG2("Arg " + server.argName(i), server.arg(i));
  }
  String t = server.arg("time");
  LOG2("Raw incoming time", t);
  LOG2("Timezone offset (hours)", timezoneOffset);

  int year = t.substring(0,4).toInt();
  int month = t.substring(5,7).toInt();
  int day = t.substring(8,10).toInt();
  int hour = t.substring(11,13).toInt();
  int minute = t.substring(14,16).toInt();
  int second = t.substring(17,19).toInt();

  LOG("Parsed values:");
  LOG2("Year", year);
  LOG2("Month", month);
  LOG2("Day", day);
  LOG2("Hour", hour);
  LOG2("Minute", minute);
  LOG2("Second", second);

  DateTime local(year, month, day, hour, minute, second);

  LOG2("Local time interpreted", String(year)+"-"+month+"-"+day+" "+hour+":"+minute+":"+second);

  DateTime utc = local - TimeSpan(timezoneOffset * 3600);

  LOG2("Converted UTC", String(utc.year()) + "-" + utc.month() + "-" + utc.day() + " " + utc.hour() + ":" + utc.minute() + ":" + utc.second());

  rtc.adjust(utc);

  LOG("RTC UPDATED");

  server.send(200, "text/plain", "RTC updated");
}

void handleSetTimezone() {
  LOG2("HTTP Request", server.uri());
  for (int i = 0; i < server.args(); i++) {
    LOG2("Arg " + server.argName(i), server.arg(i));
  }

  if (!server.hasArg("offset")) {
    LOG("Missing offset!");
    server.send(400, "text/plain", "Missing offset");
    return;
  }

  int offset = server.arg("offset").toInt();

  LOG2("Received offset", offset);

  if (offset < -12 || offset > 14) {
    LOG("Invalid offset!");
    server.send(400, "text/plain", "Invalid offset");
    return;
  }

  prefs.putInt("tz", offset);
  timezoneOffset = offset;

  LOG2("Saved to prefs", offset);
  LOG2("Updated runtime TZ", timezoneOffset);

  server.send(200, "text/plain", "Timezone saved");
}

void handleSetDHT() {
  LOG2("HTTP Request", server.uri());
  for (int i = 0; i < server.args(); i++) {
    LOG2("Arg " + server.argName(i), server.arg(i));
  }
  if (!server.hasArg("type")) {
    server.send(400, "text/plain", "Missing type");
    return;
  }

  String type = server.arg("type");

  if (type != "DHT11" && type != "DHT22") {
    server.send(400, "text/plain", "Invalid type");
    return;
  }

  prefs.putString("dht", type);
  server.send(200, "text/plain", "Saved. Rebooting...");

  delay(500);
  ESP.restart();
}

void handleGetConfig() {
  LOG2("HTTP Request", server.uri());
  for (int i = 0; i < server.args(); i++) {
    LOG2("Arg " + server.argName(i), server.arg(i));
  }
  StaticJsonDocument<150> doc;

  doc["dht"] = prefs.getString("dht", "DHT11");
  doc["timezone"] = prefs.getInt("tz", 0);

  String out;
  serializeJson(doc, out);

  server.send(200, "application/json", out);
}
