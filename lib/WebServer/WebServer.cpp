#include "WebServer.h"
#include <WiFi.h>
#include <LittleFS.h>

namespace {
constexpr uint32_t TELEMETRY_INTERVAL_MS = 150;
} // namespace

RobotWebServer::RobotWebServer(ServoCalibration& calibration,
                               MotionControl& motion,
                               ObstacleAvoidance& avoidance,
                               EyeAnimation& eyes)
    : _calibration(calibration),
      _motion(motion),
      _avoidance(avoidance),
      _eyes(eyes),
      _server(WEB_SERVER_PORT),
      _ws(WS_PATH) {}

void RobotWebServer::begin() {
#ifdef WOKWI_SIM
    WiFi.mode(WIFI_STA);
    WiFi.begin("Wokwi-GUEST", "", 6);
    Serial.print("[WebServer] Connecting to Wokwi-GUEST");
    uint32_t startMs = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - startMs < 10000)) {
        delay(100);
        Serial.print(".");
    }
    Serial.print("\n[WebServer] Wokwi STA IP: ");
    Serial.println(WiFi.localIP());
    Serial.println("[WebServer] Open http://localhost:8180 in your browser.");
#else
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASSWORD, WIFI_AP_CHANNEL, 0, WIFI_AP_MAX_CONN);
    Serial.print("[WebServer] SoftAP IP: ");
    Serial.println(WiFi.softAPIP());
#endif

    if (!LittleFS.begin(true)) {
        Serial.println("[WebServer] LittleFS mount failed!");
    } else {
        Serial.printf("[WebServer] LittleFS mounted. index.html=%s\n",
                      LittleFS.exists("/index.html") ? "OK" : "MISSING");
    }

    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");

    _ws.onEvent([this](AsyncWebSocket* server,
                       AsyncWebSocketClient* client,
                       AwsEventType type,
                       void* arg,
                       uint8_t* data,
                       size_t len) {
        onWsEvent(server, client, type, arg, data, len);
    });
    _server.addHandler(&_ws);

    _server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");
    _server.onNotFound([](AsyncWebServerRequest* request) {
        request->send(404, "text/plain", "Not Found");
    });

    _server.begin();
    _lastActivityMs = millis();
}

void RobotWebServer::update() {
    _ws.cleanupClients();
    uint32_t now = millis();

    // Stop wheels if communication is lost during manual driving
    if (_hasClient && !_avoidance.isEnabled() &&
        (now - _lastActivityMs > WS_CLIENT_TIMEOUT_MS)) {
        if (_motion.getLeftWheelSpeed() != 0 || _motion.getRightWheelSpeed() != 0) {
            _motion.stopWheels();
            Serial.println("[WebServer] Comms timeout - stopping wheels.");
        }
    }

    if (_ws.count() > 0 && (now - _lastTelemetryMs >= TELEMETRY_INTERVAL_MS)) {
        _lastTelemetryMs = now;
        sendTelemetry();
    }
}

void RobotWebServer::onWsEvent(AsyncWebSocket* server,
                               AsyncWebSocketClient* client,
                               AwsEventType type,
                               void* arg,
                               uint8_t* data,
                               size_t len) {
    (void)server;
    switch (type) {
        case WS_EVT_CONNECT:
            _hasClient = true;
            _lastActivityMs = millis();
            sendCalibration(client);
            sendTelemetry();
            break;

        case WS_EVT_DISCONNECT:
            if (_ws.count() == 0) {
                _hasClient = false;
                if (!_avoidance.isEnabled()) {
                    _motion.stopWheels();
                }
            }
            break;

        case WS_EVT_DATA: {
            AwsFrameInfo* info = static_cast<AwsFrameInfo*>(arg);
            if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
                _lastActivityMs = millis();
                String msg;
                msg.reserve(len + 1);
                for (size_t i = 0; i < len; ++i) {
                    msg += static_cast<char>(data[i]);
                }
                handleMessage(client, msg.c_str());
            }
            break;
        }

        default:
            break;
    }
}

void RobotWebServer::handleMessage(AsyncWebSocketClient* client, const char* json) {
    JsonDocument doc;
    if (deserializeJson(doc, json) != DeserializationError::Ok) {
        return;
    }

    const char* cmd = doc["cmd"] | "";
    if (strcmp(cmd, "ping") == 0) {
        return;
    }

    if (strcmp(cmd, "drive") == 0) {
        int left = doc["left"] | 0;
        int right = doc["right"] | 0;
        if (_avoidance.isEnabled()) {
            _avoidance.setEnabled(false);
        }
        if (_avoidance.isObstacleDetected() && left > 0 && right > 0) {
            _motion.stopWheels();
            return;
        }
        _motion.setWheelSpeeds(left, right);
    } else if (strcmp(cmd, "stop") == 0) {
        _avoidance.setEnabled(false);
        _motion.stopWheels();
    } else if (strcmp(cmd, "estop") == 0) {
        _avoidance.setEnabled(false);
        _motion.emergencyStop();
    } else if (strcmp(cmd, "servo") == 0) {
        ServoId id;
        if (ServoCalibration::parseServoId(doc["target"] | "", id)) {
            _motion.setServoAngle(id, doc["angle"] | DEFAULT_HOME_ANGLE);
        }
    } else if (strcmp(cmd, "avoid") == 0) {
        if (!doc["distance"].isNull()) {
            _avoidance.setThresholdCm(doc["distance"].as<float>());
        }
        if (!doc["enabled"].isNull()) {
            _avoidance.setEnabled(doc["enabled"].as<bool>());
        }
    } else if (strcmp(cmd, "cal_test") == 0) {
        ServoId id;
        if (ServoCalibration::parseServoId(doc["target"] | "", id)) {
            _motion.setServoTestAngle(id, doc["angle"] | DEFAULT_HOME_ANGLE);
        }
    } else if (strcmp(cmd, "cal_set") == 0) {
        ServoId id;
        if (ServoCalibration::parseServoId(doc["target"] | "", id)) {
            uint8_t minA = doc["min"] | DEFAULT_MIN_ANGLE;
            uint8_t maxA = doc["max"] | DEFAULT_MAX_ANGLE;
            uint8_t homeA = doc["home"] | DEFAULT_HOME_ANGLE;
            _calibration.setLimits(id, minA, maxA, homeA);
            sendCalibration();
        }
    } else if (strcmp(cmd, "cal_save") == 0) {
        _calibration.save();
        sendCalibration();
    } else if (strcmp(cmd, "cal_get") == 0) {
        sendCalibration(client);
    } else if (strcmp(cmd, "emotion") == 0) {
        const char* state = doc["state"] | "normal";
        EyeExpression expr;
        if (EyeAnimation::parseExpression(state, expr)) {
            _eyes.setExpression(expr);
        }
    }
}

void RobotWebServer::sendCalibration(AsyncWebSocketClient* client) {
    JsonDocument doc;
    JsonObject cal = doc["cal"].to<JsonObject>();

    const ServoId ids[3] = {ServoId::HEAD, ServoId::LEFT_HAND, ServoId::RIGHT_HAND};
    for (ServoId id : ids) {
        ServoLimits lim = _calibration.getLimits(id);
        JsonObject obj = cal[ServoCalibration::servoName(id)].to<JsonObject>();
        obj["min"] = lim.minAngle;
        obj["max"] = lim.maxAngle;
        obj["home"] = lim.homeAngle;
    }

    String out;
    serializeJson(doc, out);
    if (client) {
        client->text(out);
    } else {
        _ws.textAll(out);
    }
}

void RobotWebServer::sendTelemetry() {
    JsonDocument doc;
    doc["distance"] = _avoidance.isReadingValid() ? _avoidance.getDistanceCm() : -1.0f;
    doc["avoid"] = _avoidance.isEnabled();
    doc["threshold"] = _avoidance.getThresholdCm();
    doc["leftWheel"] = _motion.getLeftWheelSpeed();
    doc["rightWheel"] = _motion.getRightWheelSpeed();
    doc["emotion"] = EyeAnimation::expressionName(_eyes.getExpression());

    String out;
    serializeJson(doc, out);
    _ws.textAll(out);
}
