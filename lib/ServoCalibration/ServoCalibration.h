#ifndef SERVO_CALIBRATION_H
#define SERVO_CALIBRATION_H

#include <Arduino.h>
#include <Preferences.h>
#include "Config.h"

/**
 * @brief Identifiers for positional 180-degree servos that require calibration.
 */
enum class ServoId : uint8_t {
    HEAD = 0,
    LEFT_HAND = 1,
    RIGHT_HAND = 2,
    COUNT = 3
};

/**
 * @brief Safe angle bounds and resting home angle for a positional servo.
 */
struct ServoLimits {
    uint8_t minAngle;
    uint8_t maxAngle;
    uint8_t homeAngle;
};

/**
 * @brief Manages persistent NVS servo calibration and enforces safe angle limits.
 */
class ServoCalibration {
public:
    ServoCalibration() = default;

    /**
     * @brief Loads saved calibration from ESP32 NVS, or initializes defaults.
     */
    void begin();

    /**
     * @brief Sets all limits for a servo after validating 0 <= min < max <= 180 and min <= home <= max.
     */
    bool setLimits(ServoId id, uint8_t minAngle, uint8_t maxAngle, uint8_t homeAngle);

    bool setMin(ServoId id, uint8_t minAngle);
    bool setMax(ServoId id, uint8_t maxAngle);
    bool setHome(ServoId id, uint8_t homeAngle);

    ServoLimits getLimits(ServoId id) const;
    uint8_t getHomeAngle(ServoId id) const;

    /**
     * @brief Clamps any target angle to the servo's calibrated [minAngle, maxAngle] range.
     */
    uint8_t clampAngle(ServoId id, int targetAngle) const;

    /**
     * @brief Persists all current calibration limits to ESP32 NVS.
     */
    bool save();

    void reset(ServoId id);
    void resetAll();

    static bool parseServoId(const char* name, ServoId& outId);
    static const char* servoName(ServoId id);

private:
    static constexpr uint8_t SERVO_COUNT = static_cast<uint8_t>(ServoId::COUNT);

    ServoLimits _limits[SERVO_COUNT] = {
        {DEFAULT_MIN_ANGLE, DEFAULT_MAX_ANGLE, DEFAULT_HOME_ANGLE},
        {DEFAULT_MIN_ANGLE, DEFAULT_MAX_ANGLE, DEFAULT_HOME_ANGLE},
        {DEFAULT_MIN_ANGLE, DEFAULT_MAX_ANGLE, DEFAULT_HOME_ANGLE}
    };

    Preferences _prefs;

    bool isValidId(ServoId id) const;
    bool validateLimits(uint8_t minAngle, uint8_t maxAngle, uint8_t homeAngle) const;
    void loadFromNvs();
};

#endif // SERVO_CALIBRATION_H
