#include <WiFi.h>
const char* SSID = "COWORK";
const char* PASSWORD = "Cowork2024";
const char* SERVER_HOST = "192.168.30.86"; 
const int SERVER_PORT = 5000;               
const unsigned long SEND_INTERVAL_MS = 1000;  

class DistanceSensor {
 private:
  int trig_pin_;
  int echo_pin_;

 public:
  DistanceSensor(int trig_pin, int echo_pin)
      : trig_pin_(trig_pin), echo_pin_(echo_pin) {
    pinMode(trig_pin_, OUTPUT);
    pinMode(echo_pin_, INPUT);
    digitalWrite(trig_pin_, LOW);
  }

  float readDistanceCm() {

    digitalWrite(trig_pin_, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig_pin_, LOW);

    long duration = pulseIn(echo_pin_, HIGH, 30000);
    if (duration == 0) return -1.0;

    float distance = duration * 0.0343f / 2.0f;
    if (distance < 2 || distance > 400) return -1.0;
    return distance;
  }
};
WiFiClient client;
DistanceSensor sensor(5, 18);

unsigned long lastSendTime = 0;
unsigned long lastReconnectAttempt = 0;
bool wifiConnected = false;
void connectWiFiNonBlocking() {
  if (wifiConnected) return;
  static unsigned long lastAttempt = 0;
  static bool trying = false;
  if (!trying) {
    Serial.printf("Connecting to Wi-Fi: %s\n", SSID);
    WiFi.begin(SSID, PASSWORD);
    trying = true;
    lastAttempt = millis();
  }
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    trying = false;
    Serial.printf("Wi-Fi connected! IP: %s\n", WiFi.localIP().toString().c_str());
  } else if (millis() - lastAttempt > 10000) {
    Serial.println("[WARN] Wi-Fi reconnect timeout. Retrying...");
    trying = false;
  }
}
bool connectServer() {
  if (client.connected()) return true;

  Serial.printf("Connecting to server %s:%d...\n", SERVER_HOST, SERVER_PORT);
  if (client.connect(SERVER_HOST, SERVER_PORT)) {
    client.println("ROLE:SENSOR");
    Serial.println("[INFO] Connected to server.");
    return true;
  }

  Serial.println("[WARN] Server connection failed.");
  return false;
}
void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  connectWiFiNonBlocking();
}
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    wifiConnected = false;
    connectWiFiNonBlocking();
    return;
  }
  if (!client.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > 5000) {  
      lastReconnectAttempt = now;
      connectServer();
    }
    return;
  }
  unsigned long now = millis();
  if (now - lastSendTime >= SEND_INTERVAL_MS) {
    lastSendTime = now;

    float distance = sensor.readDistanceCm();
    if (distance > 0) {
      client.println(distance, 2);
      Serial.printf("[SENSOR] Sent distance: %.2f cm\n", distance);
    } else {
      Serial.println("[SENSOR] Invalid reading (ignored).");
    }
  }
}