#include "MotionControl.h"

namespace {
constexpr uint16_t WHEEL_PULSE_RANGE_US = 450; // 1500 +/- 450 => 1050..1950 us
constexpr int      WHEEL_DEADBAND_PCT   = 4;
} // namespace

MotionControl::MotionControl(const ServoCalibration& calibration)
    : _calibration(calibration) {}

void MotionControl::begin() {
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);

    _headServo.setPeriodHertz(50);
    _leftHandServo.setPeriodHertz(50);
    _rightHandServo.setPeriodHertz(50);
    _leftWheelServo.setPeriodHertz(50);
    _rightWheelServo.setPeriodHertz(50);

    _headServo.attach(PIN_SERVO_HEAD, SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
    _leftHandServo.attach(PIN_SERVO_LEFT_HAND, SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
    _rightHandServo.attach(PIN_SERVO_RIGHT_HAND, SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
    _leftWheelServo.attach(PIN_SERVO_LEFT_WHEEL, SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);
    _rightWheelServo.attach(PIN_SERVO_RIGHT_WHEEL, SERVO_MIN_PULSE_US, SERVO_MAX_PULSE_US);

    stopWheels();
    centerAllServos();
}

void MotionControl::setWheelSpeeds(int leftPercent, int rightPercent) {
    _leftWheelSpeed = constrain(leftPercent, -100, 100);
    _rightWheelSpeed = constrain(rightPercent, -100, 100);

    _leftWheelServo.writeMicroseconds(speedPercentToPulseUs(_leftWheelSpeed, LEFT_WHEEL_INVERTED));
    _rightWheelServo.writeMicroseconds(speedPercentToPulseUs(_rightWheelSpeed, RIGHT_WHEEL_INVERTED));
}

void MotionControl::moveForward(int speedPercent) {
    int s = constrain(speedPercent, 0, 100);
    setWheelSpeeds(s, s);
}

void MotionControl::moveBackward(int speedPercent) {
    int s = constrain(speedPercent, 0, 100);
    setWheelSpeeds(-s, -s);
}

void MotionControl::turnLeft(int speedPercent) {
    int s = constrain(speedPercent, 0, 100);
    setWheelSpeeds(-s, s);
}

void MotionControl::turnRight(int speedPercent) {
    int s = constrain(speedPercent, 0, 100);
    setWheelSpeeds(s, -s);
}

void MotionControl::stopWheels() {
    setWheelSpeeds(0, 0);
}

void MotionControl::emergencyStop() {
    stopWheels();
}

void MotionControl::setServoAngle(ServoId id, int angle) {
    Servo* servo = getPositionalServo(id);
    if (!servo) {
        return;
    }
    uint8_t safeAngle = _calibration.clampAngle(id, angle);
    _servoAngles[static_cast<uint8_t>(id)] = safeAngle;
    servo->write(safeAngle);
}

void MotionControl::setServoTestAngle(ServoId id, int angle) {
    Servo* servo = getPositionalServo(id);
    if (!servo) {
        return;
    }
    uint8_t safeAngle = static_cast<uint8_t>(constrain(angle, 0, 180));
    _servoAngles[static_cast<uint8_t>(id)] = safeAngle;
    servo->write(safeAngle);
}

void MotionControl::centerAllServos() {
    setServoAngle(ServoId::HEAD, _calibration.getHomeAngle(ServoId::HEAD));
    setServoAngle(ServoId::LEFT_HAND, _calibration.getHomeAngle(ServoId::LEFT_HAND));
    setServoAngle(ServoId::RIGHT_HAND, _calibration.getHomeAngle(ServoId::RIGHT_HAND));
}

uint8_t MotionControl::getServoAngle(ServoId id) const {
    uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= 3) {
        return DEFAULT_HOME_ANGLE;
    }
    return _servoAngles[idx];
}

Servo* MotionControl::getPositionalServo(ServoId id) {
    switch (id) {
        case ServoId::HEAD:       return &_headServo;
        case ServoId::LEFT_HAND:  return &_leftHandServo;
        case ServoId::RIGHT_HAND: return &_rightHandServo;
        default:                  return nullptr;
    }
}

uint16_t MotionControl::speedPercentToPulseUs(int percent, bool inverted) const {
    if (abs(percent) <= WHEEL_DEADBAND_PCT) {
        return SERVO_NEUTRAL_PULSE_US;
    }
    int effective = inverted ? -percent : percent;
    long delta = (static_cast<long>(effective) * WHEEL_PULSE_RANGE_US) / 100L;
    return static_cast<uint16_t>(SERVO_NEUTRAL_PULSE_US + delta);
}
