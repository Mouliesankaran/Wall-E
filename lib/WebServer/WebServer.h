#ifndef ROBOT_WEB_SERVER_H
#define ROBOT_WEB_SERVER_H

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include "Config.h"
#include "ServoCalibration.h"
#include "MotionControl.h"
#include "ObstacleAvoidance.h"
#include "EyeAnimation.h"

/**
 * @brief Hosts the LittleFS web app and handles real-time WebSocket control & telemetry.
 */
class RobotWebServer {
public:
    RobotWebServer(ServoCalibration& calibration,
                   MotionControl& motion,
                   ObstacleAvoidance& avoidance,
                   EyeAnimation& eyes);

    /**
     * @brief Starts Wi-Fi SoftAP, mounts LittleFS, and launches HTTP + WebSocket server.
     */
    void begin();

    /**
     * @brief Periodic non-blocking update: cleans up WS clients, checks comms timeout, sends telemetry.
     */
    void update();

private:
    ServoCalibration& _calibration;
    MotionControl& _motion;
    ObstacleAvoidance& _avoidance;
    EyeAnimation& _eyes;

    AsyncWebServer _server;
    AsyncWebSocket _ws;

    uint32_t _lastActivityMs = 0;
    uint32_t _lastTelemetryMs = 0;
    bool _hasClient = false;

    void onWsEvent(AsyncWebSocket* server,
                   AsyncWebSocketClient* client,
                   AwsEventType type,
                   void* arg,
                   uint8_t* data,
                   size_t len);

    void handleMessage(AsyncWebSocketClient* client, const char* json);
    void sendCalibration(AsyncWebSocketClient* client = nullptr);
    void sendTelemetry();
};

#endif // ROBOT_WEB_SERVER_H
