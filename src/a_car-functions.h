#ifndef A_CAR_FUNCTIONS_H
#define A_CAR_FUNCTIONS_H

#include <Adafruit_NeoPixel.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>

extern Adafruit_NeoPixel strip;
extern WebSocketsServer webSocket;

// Define NeoPixel colors
extern uint32_t red;
extern uint32_t green;
extern uint32_t blue;
extern uint32_t yellow;
extern uint32_t violet;
extern uint32_t cyan;
extern uint32_t orange;
extern uint32_t lightblue;
extern uint32_t lightgreen;
extern uint32_t black;

// Motor speed variables (updated by WebSocket)
extern int mtrRFpwmValue;
extern int mtrLFpwmValue;
extern int mtrRRpwmValue;
extern int mtrLRpwmValue;
extern int mecanumModeValue;
extern byte motorModeValue;

// Battery monitoring configuration for 7.2V battery
#define BATTERY_PIN 34 // ADC pin for battery voltage sensing
#define VOLTAGE_DIVIDER_RATIO 3.0 // 3:1 ratio for 7.2V battery (22kΩ + 10kΩ : 10kΩ)

// Motor Control Mode Constants
#define MEC_STRAIGHT_FORWARD       B00000010 
#define MEC_STRAIGHT_BACKWARD      B00000001 
#define MEC_SIDEWAYS_RIGHT         B00000100 
#define MEC_SIDEWAYS_LEFT          B00001000 
#define MEC_DIAGONAL_45            B00010000 
#define MEC_DIAGONAL_135           B00100000 
#define MEC_DIAGONAL_225           B01000000 
#define MEC_DIAGONAL_315           B10000000 
#define MEC_ROTATE_CLOCKWISE       B00000011 
#define MEC_ROTATE_COUNTERCLOCKWISE B00000110 

// Pivot Modes
#define MEC_PIVOT_RIGHT_FORWARD   B00011000 
#define MEC_PIVOT_RIGHT_BACKWARD  B00010001 
#define MEC_PIVOT_LEFT_FORWARD    B00100010 
#define MEC_PIVOT_LEFT_BACKWARD   B01000101 
#define MEC_PIVOT_SIDEWAYS_FRONT_RIGHT B10000010 
#define MEC_PIVOT_SIDEWAYS_FRONT_LEFT B10000101 
#define MEC_PIVOT_SIDEWAYS_REAR_RIGHT B10001000 
#define MEC_PIVOT_SIDEWAYS_REAR_LEFT B10010001 

// Motor Pins and NeoPixel setup
#define MF_PWMA 19  // Right Front
#define MF_AI1  32
#define MF_AI2  23
#define MF_PWMB 26  // Left Front
#define MF_BI1  33
#define MF_BI2  25
#define MR_PWMA 27  // Right Rear
#define MR_AI1  12
#define MR_AI2  14
#define MR_PWMB 4   // Left Rear
#define MR_BI1  13
#define MR_BI2  2

// NeoPixel setup
#define PixelCount 4
#define PixelPin  15

// Function prototypes
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length);
void moveMotors(int rf_speed, int lf_speed, int rr_speed, int lr_speed, byte motorCtlMode);
void ledMotorStatus(byte motorCtlMode);
void stopMotors();
void setup_car_functions();
void motorControlMode0(int xAxis, int yAxis);
void motorControlMode1(int yAxis);
void motorControlMode2(int yAxis);
void motorControlMode3(int yAxis);
void motorControlMode4(int yAxis);
void motorControlMode5(int yAxis);

// Battery monitoring functions 
float readBatteryVoltage();
int getBatteryPercentage(float voltage);
void sendBatteryStatus();

// New optimized callback functions
void sendMotorStatus(uint8_t clientNum);

#endif