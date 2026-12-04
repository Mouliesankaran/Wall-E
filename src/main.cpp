#include <Arduino.h>
#include "Config.h"
#include "PinConfig.h"
#include "ServoCalibration.h"
#include "MotionControl.h"
#include "ObstacleAvoidance.h"
#include "EyeAnimation.h"
#include "WebServer.h"

static ServoCalibration  gCalibration;
static MotionControl     gMotion(gCalibration);
static ObstacleAvoidance gAvoidance(gMotion, gCalibration);
static EyeAnimation      gEyes;
static RobotWebServer    gWebServer(gCalibration, gMotion, gAvoidance, gEyes);

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    Serial.println("\n[WALL-E] System booting...");

    gCalibration.begin();
    gMotion.begin();
    gAvoidance.begin();
    gEyes.begin();
    gWebServer.begin();

    Serial.println("[WALL-E] Phase 1 & 2 ready.");
}

void loop() {
    gAvoidance.update();
    gEyes.update();
    gWebServer.update();
    delay(2);  // Yield to FreeRTOS Wi-Fi/TCP tasks and speed up Wokwi simulation
}
