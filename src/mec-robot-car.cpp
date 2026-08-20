#include <WiFi.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
#include "a_car-functions.h"

// Global variables
int mecanumModeValue = 0;
byte motorModeValue = 0;
int mtrRFpwmValue = 0;
int mtrLFpwmValue = 0;
int mtrRRpwmValue = 0;
int mtrLRpwmValue = 0;

// Create WebSocket server
WebSocketsServer webSocket = WebSocketsServer(81);

// Timing variables for reduced ping frequency
const unsigned long PING_INTERVAL = 15000; // 15 seconds (reduced frequency)
const unsigned long BATTERY_BROADCAST_INTERVAL = 60000; // 60 seconds
const unsigned long WIFI_CHECK_INTERVAL = 30000; // Check WiFi every 30 seconds
unsigned long lastPing = 0;
unsigned long lastBatteryBroadcast = 0;
unsigned long lastWiFiCheck = 0;

// Connection management
bool websocketStarted = false;
int wifiReconnectAttempts = 0;
const int MAX_WIFI_RECONNECT_ATTEMPTS = 3;

void onWiFiEvent(WiFiEvent_t event) {
  switch (event) {
    case SYSTEM_EVENT_STA_DISCONNECTED:
      Serial.println("WiFi disconnected. Stopping motors for safety.");
      stopMotors();
      websocketStarted = false;
      if (wifiReconnectAttempts < MAX_WIFI_RECONNECT_ATTEMPTS) {
        Serial.println("Attempting WiFi reconnection...");
        wifiReconnectAttempts++;
        delay(2000);
        WiFi.reconnect();
      } else {
        Serial.println("Max WiFi reconnect attempts reached. Manual intervention required.");
      }
      break;
      
    case SYSTEM_EVENT_STA_GOT_IP:
      Serial.println("WiFi connected");
      Serial.print("IP address: ");
      Serial.println(WiFi.localIP());
      Serial.print("RSSI: ");
      Serial.println(WiFi.RSSI());
      wifiReconnectAttempts = 0; // Reset counter on successful connection
      
      if (!websocketStarted) {
        webSocket.begin();
        webSocket.onEvent(webSocketEvent);
        Serial.println("WebSocket server started on port 81");
        websocketStarted = true;
      }
      break;
      
    case SYSTEM_EVENT_STA_CONNECTED:
      Serial.println("WiFi station connected");
      break;
      
    default:
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Starting Mecanum Wheel Car v2.0...");

  // Initialize NeoPixel and motor pins
  setup_car_functions();

  // Motor pins setup
  pinMode(MF_PWMA, OUTPUT); pinMode(MF_AI1, OUTPUT); pinMode(MF_AI2, OUTPUT);
  pinMode(MF_PWMB, OUTPUT); pinMode(MF_BI1, OUTPUT); pinMode(MF_BI2, OUTPUT);
  pinMode(MR_PWMA, OUTPUT); pinMode(MR_AI1, OUTPUT); pinMode(MR_AI2, OUTPUT);
  pinMode(MR_PWMB, OUTPUT); pinMode(MR_BI1, OUTPUT); pinMode(MR_BI2, OUTPUT);

  // Configure PWM with optimized settings
  ledcSetup(4, 2000, 8); // Increased frequency for smoother operation
  ledcSetup(5, 2000, 8);
  ledcSetup(6, 2000, 8);
  ledcSetup(7, 2000, 8);

  ledcAttachPin(MF_PWMA, 4); // RF
  ledcAttachPin(MF_PWMB, 5); // LF
  ledcAttachPin(MR_PWMA, 6); // RR
  ledcAttachPin(MR_PWMB, 7); // LR

  // Stop motors initially
  stopMotors();

  // Configure WiFi with optimized settings
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);
  
  // Register WiFi event handler
  WiFi.onEvent(onWiFiEvent);

  // Connect to WiFi
  Serial.println("Connecting to WiFi (SSID: Vaibhav Gents Hostel Act07) ");
  WiFi.begin("vivo Y300 5G", "11223344");
  
  // Wait for connection with timeout
  int wifiAttempts = 0;
  while (WiFi.status() != WL_CONNECTED && wifiAttempts < 40) { // 20 second timeout
    delay(500);
    Serial.print(".");
    wifiAttempts++;
    
    // Show progress every 5 seconds
    if (wifiAttempts % 10 == 0) {
      Serial.println("");
      Serial.printf("WiFi connection attempt %d/40...\n", wifiAttempts);
    }
  }
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nFailed to connect to WiFi. Starting AP mode...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP("MecanumCar", "password123");
    Serial.print("AP IP address: ");
    Serial.println(WiFi.softAPIP());
    
    webSocket.begin();
    webSocket.onEvent(webSocketEvent);
    websocketStarted = true;
    Serial.println("WebSocket server started on port 81 (AP mode)");
  }

  // Initial system check
  delay(2000);
  Serial.println("Performing system initialization checks...");
  float voltage = readBatteryVoltage();
  int percentage = getBatteryPercentage(voltage);
  Serial.printf("Initial battery status: %d%% (%.2fV)\n", percentage, voltage);
  
  if (percentage <= 20) {
    Serial.println("WARNING: Low battery detected on startup!");
  }
  
  Serial.println("System ready for WebSocket connections.");
}

void loop() {
  unsigned long now = millis();
  
  // Handle WebSocket events
  if (websocketStarted) {
    webSocket.loop();
  }
  
  // Check WiFi connection periodically
  if (now - lastWiFiCheck >= WIFI_CHECK_INTERVAL) {
    if (WiFi.status() != WL_CONNECTED && WiFi.getMode() != WIFI_AP) {
      Serial.println("WiFi connection lost, stopping motors");
      stopMotors();
    }
    lastWiFiCheck = now;
  }
  
  // Send periodic ping only if we have clients connected
  if (websocketStarted && webSocket.connectedClients() > 0) {
    if (now - lastPing >= PING_INTERVAL) {
      // Send lightweight ping
      String ping = "{\"type\":\"ping\",\"timestamp\":" + String(now) + "}";
      webSocket.broadcastTXT(ping);
      Serial.println("Sent WebSocket ping to clients");
      lastPing = now;
    }

    // Send periodic battery status broadcast (less frequent)
    if (now - lastBatteryBroadcast >= BATTERY_BROADCAST_INTERVAL) {
      sendBatteryStatus();
      lastBatteryBroadcast = now;
    }
  }

  // Safety timeout - stop motors if no WebSocket clients
  if (websocketStarted && webSocket.connectedClients() == 0) {
    static unsigned long lastClientCheck = 0;
    if (now - lastClientCheck > 5000) { // Check every 5 seconds
      stopMotors();
      lastClientCheck = now;
    }
  }

  // Minimal delay to prevent watchdog issues
  delay(10);
}