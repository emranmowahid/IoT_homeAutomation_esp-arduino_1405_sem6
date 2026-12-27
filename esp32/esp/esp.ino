#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <SoftwareSerial.h>
#include <ArduinoJson.h>

const char* ssid1 = "tplink";
const char* ssid2 = "Emran";
const char* password1 = "How are you today";
const char* password2 = "How are you today";

ESP8266WebServer server(80);
#define WATER_RELAY D0
#define LIGHT_RELAY D1
#define INVERTER_RELAY D2
SoftwareSerial arduinoSerial(D5, D6); // RX, TX
bool lightState = false;
bool inverterState = false;
bool waterState = false;
bool gasState = false;
bool alarmState = false;
bool waterTimeRunning = false;
unsigned long waterOffTime = 0;
bool lightTimeRunning = false;
unsigned long lightOffTime = 0;
bool inverterTimeRunning = false;
unsigned long inverterOffTime = 0;
bool gasTimeRunning = false;
unsigned long gasOffTime = 0;
bool alarmTimeRunning = false;
unsigned long alarmOffTime = 0;

void setup() {
  Serial.begin(9600);
  arduinoSerial.begin(9600);

  pinMode(WATER_RELAY, OUTPUT);
  pinMode(LIGHT_RELAY, OUTPUT);
  pinMode(INVERTER_RELAY, OUTPUT);

  // Relays OFF initially
  digitalWrite(WATER_RELAY, LOW);
  digitalWrite(LIGHT_RELAY, HIGH);
  digitalWrite(INVERTER_RELAY, HIGH);

  // LittleFS
  if (!LittleFS.begin()) {
    Serial.println("LittleFS failed!");
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid1, password1);
  Serial.print("Connecting to AP1");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
      delay(500);
      Serial.print(".");
  }
  if (WiFi.status() != WL_CONNECTED) {
      Serial.println("\nAP1 failed. Trying AP2...");
      WiFi.begin(ssid2, password2);
      start = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
          delay(500);
          Serial.print(".");
      }
  }
  if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\nConnected!");
      Serial.println(WiFi.localIP());
  } else {
      Serial.println("\nBoth WiFi networks failed.");
  }

  Serial.println();
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // Serve files from LittleFS
  server.serveStatic("/", LittleFS, "/index.html");
  server.serveStatic("/style.css", LittleFS, "/style.css");
  server.serveStatic("/frontend.js", LittleFS, "/frontend.js");

  // Serve SVG icons
  server.serveStatic("/icons/alarm.svg", LittleFS, "/icons/alarm.svg");
  server.serveStatic("/icons/battery.svg", LittleFS, "/icons/battery.svg");
  server.serveStatic("/icons/bulb.svg", LittleFS, "/icons/bulb.svg");
  server.serveStatic("/icons/gas.svg", LittleFS, "/icons/gas.svg");
  server.serveStatic("/icons/water-pump.svg", LittleFS, "/icons/water-pump.svg");

    server.on("/control", []() {
    String device = server.arg("device");
    String state = server.arg("state");
    String num = server.arg("num");
    unsigned long duration = num.toInt();

    Serial.println("device: " + device);
    Serial.println("state: " + state);
    Serial.println("num: " + num);


    if (device == "light") {
        lightState = state.toInt();
        if (lightState) {
          digitalWrite(LIGHT_RELAY, LOW);   // active LOW
          lightTimeRunning = true;
          lightOffTime = millis() + duration * 3600000UL;
        } else {
          digitalWrite(LIGHT_RELAY, HIGH);
          lightTimeRunning = false;
        }
    }
    else if (device == "inverter") {
        inverterState = state.toInt();
            if (inverterState) {
              digitalWrite(INVERTER_RELAY, LOW);   // active LOW
              inverterTimeRunning = true;
              // num = hours
              inverterOffTime = millis() + duration * 3600000UL;
            } else {
              digitalWrite(INVERTER_RELAY, HIGH);
              inverterTimeRunning = false;
            }
    }
    else if (device == "water") {
        waterState = state.toInt();

        if (waterState) {
          digitalWrite(WATER_RELAY, HIGH);    // or !waterState if active LOW
          waterTimeRunning = true;
          waterOffTime = millis() + duration * 60000UL;
        } else {
          digitalWrite(WATER_RELAY, LOW);
          waterTimeRunning = false;
        }

    }
    else if (device == "gas") {
      gasState = !state.toInt();
      JsonDocument doc;
      doc["device"] = "gas";
      doc["state"] = gasState;
      serializeJson(doc, arduinoSerial);
      arduinoSerial.println();
      if (gasState) {
        gasTimeRunning = true;
        gasOffTime = millis() + duration * 3600000UL;
      } else {
        gasTimeRunning = false;
      }
    }
    else if (device == "alarm") {
      alarmState = state.toInt();
      int hours = num.toInt();
      JsonDocument doc;
      doc["device"] = "alarm";
      doc["state"] = alarmState;
      serializeJson(doc, arduinoSerial);
      arduinoSerial.println();
    }

    server.send(200, "text/plain", "OK");
  });

  server.on("/status", []() {
    String json = "{";
    json += "\"light\":" + String(lightState) + ",";
    json += "\"inverter\":" + String(inverterState) + ",";
    json += "\"water\":" + String(waterState) + ",";
    json += "\"gas\":" + String(!gasState) + ",";
    json += "\"alarm\":" + String(alarmState);
    json += "}";

    server.send(200, "application/json", json);
  });

  server.begin();
}

void loop() {
  server.handleClient();
   unsigned long now = millis();

  // ---------------- WATER ----------------
  if (waterTimeRunning && (long)(now - waterOffTime) >= 0) {

    waterTimeRunning = false;
    waterState = false;

    digitalWrite(WATER_RELAY, LOW);

    Serial.println("Water pump off");
  }


  // ---------------- LIGHT ----------------
  if (lightTimeRunning && (long)(now - lightOffTime) >= 0) {

    lightTimeRunning = false;
    lightState = false;

    digitalWrite(LIGHT_RELAY, HIGH);

    Serial.println("Light off");
  }


  // ---------------- INVERTER ----------------
  if (inverterTimeRunning && (long)(now - inverterOffTime) >= 0) {

    inverterTimeRunning = false;
    inverterState = false;

    digitalWrite(INVERTER_RELAY, HIGH);

    Serial.println("Inverter off");
  }


  // ---------------- GAS ----------------
  if (gasTimeRunning && (long)(now - gasOffTime) >= 0) {

    gasTimeRunning = false;
    gasState = false;

    JsonDocument doc;

    doc["device"] = "gas";
    doc["state"] = false;

    serializeJson(doc, arduinoSerial);
    arduinoSerial.println();

    Serial.println("Gas off");
  }

  if (arduinoSerial.available()) {

  String data = arduinoSerial.readStringUntil('\n');

  Serial.print("Received: ");
  Serial.println(data);

  JsonDocument doc;

  DeserializationError error = deserializeJson(doc, data);

  if (!error) {
    alarmState = doc["alarm"];
    gasState = doc["gas"];
  } else {
    Serial.print("JSON error: ");
    Serial.println(error.c_str());
  }
}
}


