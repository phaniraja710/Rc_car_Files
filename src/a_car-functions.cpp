#include <Adafruit_NeoPixel.h>
#include "a_car-functions.h"

// Define NeoPixel colors
uint32_t red = Adafruit_NeoPixel::Color(255, 0, 0);
uint32_t green = Adafruit_NeoPixel::Color(0, 255, 0);
uint32_t blue = Adafruit_NeoPixel::Color(0, 0, 255);
uint32_t yellow = Adafruit_NeoPixel::Color(255, 191, 0);
uint32_t violet = Adafruit_NeoPixel::Color(255, 0, 255);
uint32_t cyan = Adafruit_NeoPixel::Color(0, 255, 255);
uint32_t orange = Adafruit_NeoPixel::Color(255, 69, 0);
uint32_t lightblue = Adafruit_NeoPixel::Color(173, 216, 230);
uint32_t lightgreen = Adafruit_NeoPixel::Color(144, 238, 144);
uint32_t black = Adafruit_NeoPixel::Color(0, 0, 0);

// Create NeoPixel strip object
Adafruit_NeoPixel strip(PixelCount, PixelPin, NEO_GRB + NEO_KHZ800);

// Battery monitoring variables
float lastBatteryVoltage = 0.0;
unsigned long lastBatteryCheck = 0;
const unsigned long BATTERY_CHECK_INTERVAL = 10000; // Check every 10 seconds (reduced frequency)

// Battery monitoring functions
float readBatteryVoltage() {
  int adcValue = analogRead(BATTERY_PIN);
  float voltage = (adcValue / 4095.0) * 3.3 * VOLTAGE_DIVIDER_RATIO;
  
  // Simple moving average for stability
  if (lastBatteryVoltage == 0.0) {
    lastBatteryVoltage = voltage;
  } else {
    lastBatteryVoltage = (lastBatteryVoltage * 0.8) + (voltage * 0.2);
  }
  
  return lastBatteryVoltage;
}

int getBatteryPercentage(float voltage) {
  // 7.2V NiMH battery pack voltage range (6 cells × 1.2V nominal)
  const float MIN_VOLTAGE = 6.0;  // Empty voltage (1.0V per cell)
  const float MAX_VOLTAGE = 8.4;  // Full voltage (1.4V per cell)
  
  // Clamp voltage to valid range
  voltage = constrain(voltage, MIN_VOLTAGE, MAX_VOLTAGE);
  
  // Convert to percentage
  int percentage = map(voltage * 100, MIN_VOLTAGE * 100, MAX_VOLTAGE * 100, 0, 100);
  return constrain(percentage, 0, 100);
}

void sendBatteryStatus() {
  unsigned long now = millis();
  if (now - lastBatteryCheck < BATTERY_CHECK_INTERVAL) {
    return; // Don't check too frequently
  }
  
  lastBatteryCheck = now;
  
  float voltage = readBatteryVoltage();
  int percentage = getBatteryPercentage(voltage);
  
  // Use StaticJsonDocument for proper memory management
  StaticJsonDocument<128> doc;
  doc["type"] = "battery_status";
  
  JsonObject battery = doc.createNestedObject("battery");
  battery["level"] = percentage;
  battery["voltage"] = round(voltage * 100) / 100.0; // Round to 2 decimal places
  battery["isLow"] = (percentage <= 20);
  
  doc["timestamp"] = now;
  
  String output;
  serializeJson(doc, output);
  webSocket.broadcastTXT(output);
  
  // Log battery status only on significant changes
  static int lastLoggedPercentage = -1;
  if (abs(percentage - lastLoggedPercentage) >= 5 || percentage <= 20) {
    Serial.printf("Battery: %d%% (%.2fV)\n", percentage, voltage);
    lastLoggedPercentage = percentage;
    
    if (percentage <= 20) {
      Serial.println("WARNING: Low battery! 7.2V battery needs charging.");
    }
    
    if (voltage < 6.5) {
      Serial.println("CRITICAL: Battery voltage very low! Stop operation immediately.");
    }
  }
}

void moveMotors(int speedRF, int speedLF, int speedRR, int speedLR, byte motorCtlMode) {
  // Set motor directions
  digitalWrite(MF_AI1, bitRead(motorCtlMode, 7));
  digitalWrite(MF_AI2, bitRead(motorCtlMode, 6));
  ledcWrite(4, abs(speedRF));

  digitalWrite(MF_BI1, bitRead(motorCtlMode, 5));
  digitalWrite(MF_BI2, bitRead(motorCtlMode, 4));
  ledcWrite(5, abs(speedLF));

  digitalWrite(MR_AI1, bitRead(motorCtlMode, 3));
  digitalWrite(MR_AI2, bitRead(motorCtlMode, 2));
  ledcWrite(6, abs(speedRR));

  digitalWrite(MR_BI1, bitRead(motorCtlMode, 1));
  digitalWrite(MR_BI2, bitRead(motorCtlMode, 0));
  ledcWrite(7, abs(speedLR));
}

void stopMotors() {
  // Stop all motors
  digitalWrite(MF_AI1, 0);
  digitalWrite(MF_AI2, 0);
  digitalWrite(MF_BI1, 0);
  digitalWrite(MF_BI2, 0);
  digitalWrite(MR_AI1, 0);
  digitalWrite(MR_AI2, 0);
  digitalWrite(MR_BI1, 0);
  digitalWrite(MR_BI2, 0);

  ledcWrite(4, 0);
  ledcWrite(5, 0);
  ledcWrite(6, 0);
  ledcWrite(7, 0);

  // Turn off LEDs
  for (int i = 0; i < PixelCount; i++) {
    strip.setPixelColor(i, black);
  }
  strip.show();
  
  // Reset motor values
  extern int mtrRFpwmValue, mtrLFpwmValue, mtrRRpwmValue, mtrLRpwmValue;
  mtrRFpwmValue = mtrLFpwmValue = mtrRRpwmValue = mtrLRpwmValue = 0;
}

void ledMotorStatus(byte motorCtlMode) {
  for (int i = 0; i < 4; i++) {
    int dirBits = (motorCtlMode >> (i * 2)) & 0x03;
    if (dirBits == 0b10) {
      strip.setPixelColor(i, blue);
    } else if (dirBits == 0b01) {
      strip.setPixelColor(i, green);
    } else {
      strip.setPixelColor(i, black);
    }
  }
  strip.show();
}

void setup_car_functions() {
  strip.begin();
  strip.show();
  
  // Initialize battery monitoring
  pinMode(BATTERY_PIN, INPUT);
  Serial.println("Car functions initialized: NeoPixels and battery monitoring ready");
  
  // Perform initial battery reading
  delay(100);
  float voltage = readBatteryVoltage();
  Serial.printf("Initial battery voltage: %.2fV\n", voltage);
}