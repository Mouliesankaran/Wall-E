#include "ObstacleAvoidance.h"

namespace {
constexpr int      AVOID_DRIVE_SPEED_PCT = 65;
constexpr int      AVOID_TURN_SPEED_PCT  = 70;
constexpr uint32_t AVOID_TURN_DURATION_MS = 550;
constexpr uint32_t AVOID_REVERSE_MS       = 400;
constexpr float    HYSTERESIS_CM          = 3.0f;
} // namespace

ObstacleAvoidance::ObstacleAvoidance(MotionControl& motion, const ServoCalibration& calibration)
    : _motion(motion), _calibration(calibration) {}

void ObstacleAvoidance::begin() {
    pinMode(PIN_ULTRASONIC_TRIG, OUTPUT);
    pinMode(PIN_ULTRASONIC_ECHO, INPUT);
    digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
}

void ObstacleAvoidance::setEnabled(bool enabled) {
    if (_enabled == enabled) {
        return;
    }
    _enabled = enabled;
    if (_enabled) {
        enterState(State::MOVING_FORWARD);
    } else {
        enterState(State::IDLE);
        _motion.stopWheels();
        _motion.setServoAngle(ServoId::HEAD, _calibration.getHomeAngle(ServoId::HEAD));
    }
}

void ObstacleAvoidance::setThresholdCm(float cm) {
    _thresholdCm = constrain(cm, 5.0f, 150.0f);
}

bool ObstacleAvoidance::isObstacleDetected() const {
    return _readingValid && _distanceCm > 0.0f && _distanceCm <= _thresholdCm;
}

float ObstacleAvoidance::measureDistanceCm() {
    digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_ULTRASONIC_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_ULTRASONIC_TRIG, LOW);

    unsigned long durationUs = pulseIn(PIN_ULTRASONIC_ECHO, HIGH, ULTRASONIC_TIMEOUT_US);
    if (durationUs == 0) {
        return -1.0f;
    }

    float cm = (static_cast<float>(durationUs) * 0.0343f) * 0.5f;
    if (cm < MIN_VALID_DISTANCE_CM || cm > MAX_VALID_DISTANCE_CM) {
        return -1.0f;
    }
    return cm;
}

void ObstacleAvoidance::enterState(State next) {
    _state = next;
    _stateStartMs = millis();
}

void ObstacleAvoidance::update() {
    uint32_t now = millis();

    if (now - _lastPingMs >= ULTRASONIC_INTERVAL_MS) {
        _lastPingMs = now;
        float measured = measureDistanceCm();
        if (measured > 0.0f) {
            _distanceCm = measured;
            _readingValid = true;
        } else {
            _readingValid = false;
        }
    }

    // Safety priority: block manual forward motion if obstacle is within threshold
    if (!_enabled) {
        if (isObstacleDetected() &&
            _motion.getLeftWheelSpeed() > 0 &&
            _motion.getRightWheelSpeed() > 0) {
            _motion.stopWheels();
        }
        return;
    }

    switch (_state) {
        case State::IDLE:
            enterState(State::MOVING_FORWARD);
            break;

        case State::MOVING_FORWARD:
            if (isObstacleDetected()) {
                _motion.stopWheels();
                _motion.setServoAngle(ServoId::HEAD, HEAD_SCAN_LEFT_ANGLE);
                enterState(State::SCAN_LEFT_WAIT);
            } else {
                _motion.moveForward(AVOID_DRIVE_SPEED_PCT);
            }
            break;

        case State::SCAN_LEFT_WAIT:
            if (now - _stateStartMs >= HEAD_SCAN_SETTLE_MS) {
                float d = measureDistanceCm();
                _leftScanCm = (d > 0.0f) ? d : MAX_VALID_DISTANCE_CM;
                _motion.setServoAngle(ServoId::HEAD, HEAD_SCAN_RIGHT_ANGLE);
                enterState(State::SCAN_RIGHT_WAIT);
            }
            break;

        case State::SCAN_RIGHT_WAIT:
            if (now - _stateStartMs >= HEAD_SCAN_SETTLE_MS) {
                float d = measureDistanceCm();
                _rightScanCm = (d > 0.0f) ? d : MAX_VALID_DISTANCE_CM;
                _motion.setServoAngle(ServoId::HEAD, _calibration.getHomeAngle(ServoId::HEAD));

                if (_leftScanCm <= _thresholdCm && _rightScanCm <= _thresholdCm) {
                    _motion.moveBackward(AVOID_DRIVE_SPEED_PCT);
                    enterState(State::REVERSE_WAIT);
                } else {
                    _turnDir = (_leftScanCm >= _rightScanCm) ? -1 : 1;
                    if (_turnDir < 0) {
                        _motion.turnLeft(AVOID_TURN_SPEED_PCT);
                    } else {
                        _motion.turnRight(AVOID_TURN_SPEED_PCT);
                    }
                    enterState(State::TURNING);
                }
            }
            break;

        case State::REVERSE_WAIT:
            if (now - _stateStartMs >= AVOID_REVERSE_MS) {
                _turnDir = (_leftScanCm >= _rightScanCm) ? -1 : 1;
                if (_turnDir < 0) {
                    _motion.turnLeft(AVOID_TURN_SPEED_PCT);
                } else {
                    _motion.turnRight(AVOID_TURN_SPEED_PCT);
                }
                enterState(State::TURNING);
            }
            break;

        case State::TURNING:
            if (now - _stateStartMs >= AVOID_TURN_DURATION_MS) {
                _motion.stopWheels();
                if (_readingValid && _distanceCm > (_thresholdCm + HYSTERESIS_CM)) {
                    enterState(State::MOVING_FORWARD);
                } else if (!_readingValid) {
                    enterState(State::MOVING_FORWARD);
                } else {
                    _motion.setServoAngle(ServoId::HEAD, HEAD_SCAN_LEFT_ANGLE);
                    enterState(State::SCAN_LEFT_WAIT);
                }
            }
            break;
    }
}
