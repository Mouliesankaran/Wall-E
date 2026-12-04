#ifndef OBSTACLE_AVOIDANCE_H
#define OBSTACLE_AVOIDANCE_H

#include <Arduino.h>
#include "Config.h"
#include "PinConfig.h"
#include "MotionControl.h"
#include "ServoCalibration.h"

/**
 * @brief Non-blocking HC-SR04 ultrasonic obstacle detection and autonomous avoidance.
 */
class ObstacleAvoidance {
public:
    enum class State : uint8_t {
        IDLE = 0,
        MOVING_FORWARD,
        SCAN_LEFT_WAIT,
        SCAN_RIGHT_WAIT,
        TURNING,
        REVERSE_WAIT
    };

    ObstacleAvoidance(MotionControl& motion, const ServoCalibration& calibration);

    void begin();
    void update();

    void setEnabled(bool enabled);
    bool isEnabled() const { return _enabled; }

    void setThresholdCm(float cm);
    float getThresholdCm() const { return _thresholdCm; }

    float getDistanceCm() const { return _distanceCm; }
    bool isObstacleDetected() const;
    bool isReadingValid() const { return _readingValid; }
    State getState() const { return _state; }

private:
    MotionControl& _motion;
    const ServoCalibration& _calibration;

    bool _enabled = false;
    float _thresholdCm = DEFAULT_OBSTACLE_CM;
    float _distanceCm = 0.0f;
    bool _readingValid = false;

    State _state = State::IDLE;
    uint32_t _lastPingMs = 0;
    uint32_t _stateStartMs = 0;

    float _leftScanCm = 0.0f;
    float _rightScanCm = 0.0f;
    int8_t _turnDir = 1; // -1 = left, +1 = right

    float measureDistanceCm();
    void enterState(State next);
};

#endif // OBSTACLE_AVOIDANCE_H
