#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// =============================================================================
// System & Serial Configuration
// =============================================================================
constexpr uint32_t SERIAL_BAUD_RATE = 115200;

// =============================================================================
// Wi-Fi Configuration (Phase 1 - SoftAP Default)
// =============================================================================
constexpr const char* WIFI_AP_SSID     = "WALL-E";
constexpr const char* WIFI_AP_PASSWORD = "walle1234";  // Minimum 8 chars
constexpr uint8_t     WIFI_AP_CHANNEL  = 1;
constexpr uint8_t     WIFI_AP_MAX_CONN = 4;

// =============================================================================
// Web Server & WebSocket Configuration
// =============================================================================
constexpr uint16_t WEB_SERVER_PORT         = 80;
constexpr const char* WS_PATH              = "/ws";
constexpr uint32_t WS_CLIENT_TIMEOUT_MS    = 2000;  // Stop wheels if heartbeat lost

// =============================================================================
// Servo Configuration
// =============================================================================
constexpr uint16_t SERVO_MIN_PULSE_US      = 500;
constexpr uint16_t SERVO_MAX_PULSE_US      = 2400;
constexpr uint16_t SERVO_NEUTRAL_PULSE_US  = 1500;  // Stop pulse for 360° servos

// Default 180° Servo Limits
constexpr uint8_t DEFAULT_MIN_ANGLE        = 0;
constexpr uint8_t DEFAULT_MAX_ANGLE        = 180;
constexpr uint8_t DEFAULT_HOME_ANGLE       = 90;

// Wheel direction inversion (adjust if mounted mirrored)
constexpr bool LEFT_WHEEL_INVERTED         = false;
constexpr bool RIGHT_WHEEL_INVERTED        = true;

// =============================================================================
// NVS / Preferences Storage
// =============================================================================
constexpr const char* NVS_CALIBRATION_NS   = "servo_cal";

// =============================================================================
// Ultrasonic Obstacle Avoidance Configuration
// =============================================================================
constexpr float    DEFAULT_OBSTACLE_CM     = 20.0f;
constexpr float    MIN_VALID_DISTANCE_CM   = 2.0f;
constexpr float    MAX_VALID_DISTANCE_CM   = 400.0f;
constexpr uint32_t ULTRASONIC_INTERVAL_MS  = 60;    // Ping interval (non-blocking)
constexpr uint32_t ULTRASONIC_TIMEOUT_US   = 25000; // ~430 cm max echo wait
constexpr uint32_t HEAD_SCAN_SETTLE_MS     = 350;   // Wait for head servo to settle
constexpr uint8_t  HEAD_SCAN_LEFT_ANGLE    = 150;
constexpr uint8_t  HEAD_SCAN_RIGHT_ANGLE   = 30;

// =============================================================================
// PHASE 2: OLED Display Configuration (0.96" SSD1306 128x64)
// =============================================================================
constexpr uint8_t  OLED_SCREEN_WIDTH       = 128;
constexpr uint8_t  OLED_SCREEN_HEIGHT      = 64;
constexpr uint8_t  OLED_I2C_ADDR           = 0x3C;
constexpr uint32_t OLED_FRAME_INTERVAL_MS  = 40;  // ~25 FPS non-blocking updates

#endif // CONFIG_H
