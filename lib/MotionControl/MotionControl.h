#ifndef MOTION_CONTROL_H
#define MOTION_CONTROL_H

#include <Arduino.h>
#include <ESP32Servo.h>
#include "Config.h"
#include "PinConfig.h"
#include "ServoCalibration.h"

/**
 * @brief Controls all 5 servos: 3 positional 180° servos and 2 continuous-rotation wheel servos.
 */
class MotionControl {
public:
    explicit MotionControl(const ServoCalibration& calibration);

    /**
     * @brief Attaches all 5 servos and moves positional servos to calibrated home angles.
     */
    void begin();

    /**
     * @brief Differential-drive wheel control (-100 to +100% per wheel).
     */
    void setWheelSpeeds(int leftPercent, int rightPercent);

    void moveForward(int speedPercent);
    void moveBackward(int speedPercent);
    void turnLeft(int speedPercent);
    void turnRight(int speedPercent);
    void stopWheels();

    /**
     * @brief Immediately halts all wheel motion.
     */
    void emergencyStop();

    /**
     * @brief Moves a positional servo using calibrated [minAngle, maxAngle] limits.
     */
    void setServoAngle(ServoId id, int angle);

    /**
     * @brief Moves a positional servo within [0, 180] for live calibration testing.
     */
    void setServoTestAngle(ServoId id, int angle);

    void centerAllServos();

    int getLeftWheelSpeed() const { return _leftWheelSpeed; }
    int getRightWheelSpeed() const { return _rightWheelSpeed; }
    uint8_t getServoAngle(ServoId id) const;

private:
    const ServoCalibration& _calibration;

    Servo _headServo;
    Servo _leftHandServo;
    Servo _rightHandServo;
    Servo _leftWheelServo;
    Servo _rightWheelServo;

    int _leftWheelSpeed = 0;
    int _rightWheelSpeed = 0;
    uint8_t _servoAngles[3] = {DEFAULT_HOME_ANGLE, DEFAULT_HOME_ANGLE, DEFAULT_HOME_ANGLE};

    Servo* getPositionalServo(ServoId id);
    uint16_t speedPercentToPulseUs(int percent, bool inverted) const;
};

#endif // MOTION_CONTROL_H
