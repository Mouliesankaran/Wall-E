#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

#include <Arduino.h>

// =============================================================================
// PHASE 1: Servo Motors (5 Total)
// Note: Avoid GPIO 6-11 (Flash), 1/3 (UART0), 12 (Boot strapping), 34-39 (Input-only)
// =============================================================================
constexpr uint8_t PIN_SERVO_HEAD        = 13;  // SG90 180° - Head (carries HC-SR04)
constexpr uint8_t PIN_SERVO_LEFT_HAND   = 14;  // SG90 180° - Left Hand
constexpr uint8_t PIN_SERVO_RIGHT_HAND  = 27;  // SG90 180° - Right Hand
constexpr uint8_t PIN_SERVO_LEFT_WHEEL  = 26;  // 360° Continuous - Left Wheel
constexpr uint8_t PIN_SERVO_RIGHT_WHEEL = 25;  // 360° Continuous - Right Wheel

// =============================================================================
// PHASE 1: Ultrasonic Sensor (HC-SR04)
// IMPORTANT: ECHO outputs 5V on standard HC-SR04!
// Use a voltage divider (1kOhm + 2kOhm) before connecting to GPIO 34 (3.3V max).
// =============================================================================
constexpr uint8_t PIN_ULTRASONIC_TRIG   = 32;  // Output
constexpr uint8_t PIN_ULTRASONIC_ECHO   = 34;  // Input-only GPIO (safe with divider)

// =============================================================================
// PHASE 2: 0.96" SSD1306 OLED Display (I2C)
// =============================================================================
constexpr uint8_t PIN_OLED_SDA       = 21;
constexpr uint8_t PIN_OLED_SCL       = 22;

// =============================================================================
// PHASE 3 (RESERVED): MAX98357A I2S Audio Amplifier (I2S0)
// =============================================================================
// constexpr uint8_t PIN_I2S_AMP_BCLK   = 18;
// constexpr uint8_t PIN_I2S_AMP_LRC    = 19;
// constexpr uint8_t PIN_I2S_AMP_DIN    = 23;

// =============================================================================
// PHASE 4 (RESERVED): INMP441 I2S Microphone (I2S1)
// =============================================================================
// constexpr uint8_t PIN_I2S_MIC_SCK    = 33;
// constexpr uint8_t PIN_I2S_MIC_WS     = 17;
// constexpr uint8_t PIN_I2S_MIC_SD     = 35;  // Input-only GPIO

#endif // PIN_CONFIG_H
