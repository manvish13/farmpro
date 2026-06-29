#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <DHT.h>

// ─── DHT22 Sensor Pins ───────────────────────────────────────────────────────
#define DHTPIN1 4
#define DHTTYPE DHT22
DHT dht1(DHTPIN1, DHTTYPE);

// ─── Wi-Fi: ESP32 Hotspot (AP mode) ──────────────────────────────────────────
const char* AP_SSID     = "FarmPro_ESP";
const char* AP_PASSWORD = "12345678";

// ─── Wi-Fi: Your Home Router (STA mode — for internet/cloud) ─────────────────
const char* HOME_SSID     = "vivo T2x 5G";
const char* HOME_PASSWORD = "12345678";

// ─── dweet.io Cloud Relay ─────────────────────────────────────────────────────
// This unique name links your ESP32 to your GitHub Pages dashboard
const char* DWEET_THING = "farmpro-manvish13";

// ─── Timing ───────────────────────────────────────────────────────────────────
const unsigned long DWEET_INTERVAL = 5000; // Push to cloud every 5 seconds
unsigned long lastDweetTime = 0;

WebServer server(80);

// ─────────────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n========================================");
  Serial.println("   FarmPro ESP32 - Starting Up...");
  Serial.println("========================================\n");

  dht1.begin();

  // ── Step 1: Start in AP + STA dual mode ──────────────────────────────────
  WiFi.mode(WIFI_AP_STA);

  // ── Step 2: Launch own Wi-Fi hotspot ─────────────────────────────────────
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.println("✅ Hotspot Active!");
  Serial.print("   Network Name : "); Serial.println(AP_SSID);
  Serial.print("   Password     : "); Serial.println(AP_PASSWORD);
  Serial.print("   Local IP     : "); Serial.println(WiFi.softAPIP());

  // ── Step 3: Connect to home Wi-Fi for internet/cloud access ──────────────
  Serial.println("\n🔄 Connecting to home Wi-Fi...");
  WiFi.begin(HOME_SSID, HOME_PASSWORD);

  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500);
    Serial.print(".");
    tries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Home Wi-Fi Connected!");
    Serial.print("   Internet IP  : "); Serial.println(WiFi.localIP());
    Serial.println("   ☁️  Cloud sync to dweet.io is ENABLED");
  } else {
    Serial.println("\n⚠️  Could not reach home Wi-Fi.");
    Serial.println("   Hotspot still works. Cloud sync DISABLED.");
  }

  // ── Step 4: Start local web server ───────────────────────────────────────
  server.on("/api/data", HTTP_GET, handleSensorData);
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not Found");
  });

  server.begin();
  Serial.println("\n✅ Web Server Running at http://192.168.4.1/api/data");
  Serial.println("========================================\n");
}

// ─────────────────────────────────────────────────────────────────────────────
void loop() {
  server.handleClient();

  // Push live sensor data to dweet.io every 5 seconds (only if WiFi connected)
  if (WiFi.status() == WL_CONNECTED) {
    if (millis() - lastDweetTime >= DWEET_INTERVAL) {
      lastDweetTime = millis();
      pushToDweet();
    }
  }
}

// ─────────────────────────────────────────────────────────────────────────────
// Reads sensors and sends data to dweet.io via GET (URL parameters)
// dweet.io fully supports: GET /dweet/for/{thing}?key=value
// GitHub Pages fetches from: https://dweet.io/get/latest/dweet/for/farmpro-manvish13
// ─────────────────────────────────────────────────────────────────────────────
void pushToDweet() {
  float temp1 = dht1.readTemperature();
  float hum1  = dht1.readHumidity();

  if (isnan(temp1) || isnan(hum1)) {
    Serial.println("⚠️  Sensor read failed — skipping cloud push.");
    return;
  }

  // Build GET URL with sensor values as query parameters
  String url = "http://dweet.io/dweet/for/";
  url += String(DWEET_THING);
  url += "?temperature=" + String(temp1, 1);
  url += "&humidity="    + String(hum1, 1);

  HTTPClient http;
  http.begin(url);
  int code = http.GET();
  http.end();

  if (code == 200) {
    Serial.println("☁️  Cloud sync OK → temp=" + String(temp1, 1) + "°C  hum=" + String(hum1, 1) + "%");
  } else {
    Serial.println("⚠️  Cloud sync failed. HTTP code: " + String(code));
  }
}

// ─────────────────────────────────────────────────────────────────────────────
// Handles GET /api/data — returns live sensor JSON for local hotspot access
// ─────────────────────────────────────────────────────────────────────────────
void handleSensorData() {
  float temp1 = dht1.readTemperature();
  float hum1  = dht1.readHumidity();

  if (isnan(temp1) || isnan(hum1)) {
    server.send(500, "application/json", "{\"error\":\"Sensor reading failed\"}");
    return;
  }

  String json = "{";
  json += "\"sensor1\":{\"temperature\":" + String(temp1) + ",\"humidity\":" + String(hum1) + "}";
  json += "}";

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}
