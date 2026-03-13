#include "a_car-functions.h"

// Message throttling variables
unsigned long lastControlMessage = 0;
unsigned long lastStatusSent = 0;
const unsigned long CONTROL_THROTTLE = 50;  // 50ms between control messages
const unsigned long STATUS_THROTTLE = 200;  // 200ms between status updates

void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.printf("WebSocket client #%u connected\n", num);
      // Send initial battery status when client connects
      delay(500); // Brief delay to ensure connection is stable
      sendBatteryStatus();
      break;

    case WStype_DISCONNECTED:
      Serial.printf("WebSocket client #%u disconnected\n", num);
      stopMotors();
      break;

    case WStype_TEXT: {
      unsigned long now = millis();
      
      // Basic JSON parsing without full document allocation for simple messages
      String message = String((char*)payload);
      
      // Handle ping/pong efficiently
      if (message.indexOf("\"type\":\"pong\"") >= 0) {
        Serial.println("Received pong from client");
        return;
      }
      
      // Throttle control messages
      if (message.indexOf("\"type\":\"control\"") >= 0) {
        if (now - lastControlMessage < CONTROL_THROTTLE) {
          return; // Skip this message
        }
        lastControlMessage = now;
      }

      // Parse JSON only when needed
      StaticJsonDocument<256> doc; // Reduced size
      DeserializationError error = deserializeJson(doc, payload);

      if (error) {
        Serial.print(F("JSON parse error: "));
        Serial.println(error.c_str());
        // Send simple error response
        webSocket.sendTXT(num, "{\"type\":\"error\",\"message\":\"Invalid JSON\"}");
        return;
      }

      String msgType = doc["type"];

      if (msgType == "status_request") {
        // Send current status including battery (throttled)
        if (now - lastStatusSent > STATUS_THROTTLE) {
          sendMotorStatus(num);
          sendBatteryStatus();
          lastStatusSent = now;
        }
        return;
      }

      if (msgType == "battery_request") {
        sendBatteryStatus();
        return;
      }

      if (msgType == "control") {
        // Handle control commands
        int xAxis = doc["xAxis"] | 127;
        int yAxis = doc["yAxis"] | 127;
        int mode = doc["mode"] | 0;

        // Only log significant changes
        static int lastX = 127, lastY = 127, lastMode = 0;
        if (abs(xAxis - lastX) > 10 || abs(yAxis - lastY) > 10 || mode != lastMode) {
          Serial.printf("Control: X=%d, Y=%d, Mode=%d\n", xAxis, yAxis, mode);
          lastX = xAxis; lastY = yAxis; lastMode = mode;
        }

        if (mode != mecanumModeValue) {
          mecanumModeValue = mode;
          // Send simple mode acknowledgment
          String modeAck = "{\"type\":\"mode_ack\",\"mode\":" + String(mode) + "}";
          webSocket.sendTXT(num, modeAck);
        }

        // Execute motor control
        switch (mecanumModeValue) {
          case 0: motorControlMode0(xAxis, yAxis); break;
          case 1: motorControlMode1(yAxis); break;
          case 2: motorControlMode2(yAxis); break;
          case 3: motorControlMode3(yAxis); break;
          case 4: motorControlMode4(yAxis); break;
          case 5: motorControlMode5(yAxis); break;
          default:
            Serial.println("Invalid mode");
            stopMotors();
            break;
        }

        // Send throttled motor status
        if (now - lastStatusSent > STATUS_THROTTLE) {
          sendMotorStatus(num);
          lastStatusSent = now;
        }
      }
      break;
    }
    
    case WStype_BIN:
      // Handle binary data if needed
      break;
      
    case WStype_ERROR:
      Serial.printf("WebSocket error on client #%u\n", num);
      break;
      
    case WStype_FRAGMENT:
      // Handle fragmented messages
      break;
  }
}

// Optimized motor status sender
void sendMotorStatus(uint8_t clientNum) {
  // Check if client is still connected
  if (!webSocket.clientIsConnected(clientNum)) {
    return;
  }
  
  // Use StaticJsonDocument for better memory management
  StaticJsonDocument<256> doc;
  doc["type"] = "status";
  
  JsonObject motorStatus = doc.createNestedObject("motorStatus");
  
  JsonObject rf = motorStatus.createNestedObject("RF");
  rf["speed"] = abs(mtrRFpwmValue);
  rf["direction"] = mtrRFpwmValue >= 0 ? 1 : -1;
  
  JsonObject lf = motorStatus.createNestedObject("LF");
  lf["speed"] = abs(mtrLFpwmValue);
  lf["direction"] = mtrLFpwmValue >= 0 ? 1 : -1;
  
  JsonObject rr = motorStatus.createNestedObject("RR");
  rr["speed"] = abs(mtrRRpwmValue);
  rr["direction"] = mtrRRpwmValue >= 0 ? 1 : -1;
  
  JsonObject lr = motorStatus.createNestedObject("LR");
  lr["speed"] = abs(mtrLRpwmValue);
  lr["direction"] = mtrLRpwmValue >= 0 ? 1 : -1;
  
  doc["timestamp"] = millis();
  
  String output;
  serializeJson(doc, output);
  webSocket.sendTXT(clientNum, output);
}