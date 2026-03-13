#include "a_car-functions.h"

void motorControlMode0(int xjoystick, int yjoystick) {
  static unsigned long lastUpdate = 0;
  static int lastXAxis = 127, lastYAxis = 127;
  const unsigned long UPDATE_INTERVAL = 30; // Reduced from 50ms to 30ms for more responsive control

  byte motorCtlMode = B00000000;
  int rf_speed = 0;
  int lf_speed = 0;
  int rr_speed = 0;
  int lr_speed = 0;

  int xaxis = map(xjoystick, 0, 254, -255, 255);
  int yaxis = map(yjoystick, 0, 254, -255, 255);

  // Optimized dead zone with better sensitivity
  if (abs(xaxis) < 40) xaxis = 0;  // Reduced dead zone for better control
  if (abs(yaxis) < 40) yaxis = 0;

  unsigned long now = millis();
  
  // Skip update if values haven't changed significantly and within debounce period
  if (now - lastUpdate < UPDATE_INTERVAL && 
      abs(xaxis - lastXAxis) < 20 && abs(yaxis - lastYAxis) < 20) {
    return;
  }
  
  lastUpdate = now;
  lastXAxis = xaxis;
  lastYAxis = yaxis;

  // Movement logic (optimized for clarity and performance)
  if (xaxis == 0 && yaxis > 0) {
    // Forward
    motorCtlMode = MEC_STRAIGHT_FORWARD;
    rf_speed = lf_speed = rr_speed = lr_speed = yaxis;
  } 
  else if (xaxis == 0 && yaxis < 0) {
    // Backward
    motorCtlMode = MEC_STRAIGHT_BACKWARD;
    rf_speed = lf_speed = rr_speed = lr_speed = yaxis;
  } 
  else if (xaxis > 0 && yaxis == 0) {
    // Right
    motorCtlMode = MEC_SIDEWAYS_RIGHT;
    rf_speed = -xaxis; lf_speed = xaxis; rr_speed = xaxis; lr_speed = -xaxis;
  } 
  else if (xaxis < 0 && yaxis == 0) {
    // Left
    motorCtlMode = MEC_SIDEWAYS_LEFT;
    rf_speed = xaxis; lf_speed = -xaxis; rr_speed = -xaxis; lr_speed = xaxis;
  } 
  else if (xaxis > 0 && yaxis > 0) {
    // Diagonal forward-right
    motorCtlMode = MEC_DIAGONAL_45;
    rf_speed = 0; lf_speed = yaxis; rr_speed = yaxis; lr_speed = 0;
  } 
  else if (xaxis < 0 && yaxis > 0) {
    // Diagonal forward-left
    motorCtlMode = MEC_DIAGONAL_135;
    rf_speed = yaxis; lf_speed = 0; rr_speed = 0; lr_speed = yaxis;
  } 
  else if (xaxis < 0 && yaxis < 0) {
    // Diagonal backward-left
    motorCtlMode = MEC_DIAGONAL_225;
    rf_speed = 0; lf_speed = yaxis; rr_speed = yaxis; lr_speed = 0;
  } 
  else if (xaxis > 0 && yaxis < 0) {
    // Diagonal backward-right
    motorCtlMode = MEC_DIAGONAL_315;
    rf_speed = yaxis; lf_speed = 0; rr_speed = 0; lr_speed = yaxis;
  } 
  else {
    // Stop
    motorCtlMode = B00000000;
    rf_speed = lf_speed = rr_speed = lr_speed = 0;
  }

  // Optimized speed scaling with better power curve
  auto scaleSpeed = [](int speed) -> int {
    if (speed == 0) return 0;
    // Use a more linear power curve for better control
    int absSpeed = abs(speed);
    int scaledSpeed = map(absSpeed, 0, 255, 80, 220); // Minimum 80, maximum 220
    return (speed > 0) ? scaledSpeed : -scaledSpeed;
  };

  rf_speed = scaleSpeed(rf_speed);
  lf_speed = scaleSpeed(lf_speed);
  rr_speed = scaleSpeed(rr_speed);
  lr_speed = scaleSpeed(lr_speed);

  // Execute motor control
  moveMotors(rf_speed, lf_speed, rr_speed, lr_speed, motorCtlMode);
  ledMotorStatus(motorCtlMode);

  // Update global variables
  motorModeValue = motorCtlMode;
  mtrRFpwmValue = rf_speed;
  mtrLFpwmValue = lf_speed;
  mtrRRpwmValue = rr_speed;
  mtrLRpwmValue = lr_speed;

  // Log only significant changes
  static byte lastLoggedMode = 0xFF;
  if (motorCtlMode != lastLoggedMode) {
    Serial.printf("Mode0: 0x%02X, Speeds [RF:%d LF:%d RR:%d LR:%d]\n",
                  motorCtlMode, rf_speed, lf_speed, rr_speed, lr_speed);
    lastLoggedMode = motorCtlMode;
  }
}