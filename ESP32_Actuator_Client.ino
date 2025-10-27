
#include <WiFi.h>
#include <ESP32Servo.h>
#include <ArduinoJson.h>
const char* SSID = "COWORK";
const char* PASSWORD = "Cowork2024";
const char* SERVER_HOST = "192.168.30.86";  
const int SERVER_PORT = 5000;

const int SERVO_PIN = 13;
WiFiClient client;
Servo servo;
void setup() {
  Serial.begin(115200);
  servo.attach(SERVO_PIN);

  WiFi.begin(SSID, PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nConnected! IP: %s\n", WiFi.localIP().toString().c_str());

  if (client.connect(SERVER_HOST, SERVER_PORT)) {
    Serial.println("Connected to TCP server.");
    client.println("ROLE:ACTUATOR");
  } else {
    Serial.println("Connection failed.");
  }
}
void loop() {
  if (client.connected() && client.available()) {
    String data = client.readStringUntil('\n');
    data.trim();

    if (data.length() > 0) {
      StaticJsonDocument<128> doc;
      DeserializationError error = deserializeJson(doc, data);

      if (!error && doc.containsKey("angle")) {
        float angle = doc["angle"];
        servo.write(angle);
        Serial.printf("[ACTUATOR] Servo moved to %.1f°\n", angle);
      } else {
        Serial.printf("[ACTUATOR] JSON error or missing key: %s\n", data.c_str());
      }
    }
  }
}