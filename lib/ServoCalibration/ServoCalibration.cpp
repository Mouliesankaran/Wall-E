#include "ServoCalibration.h"
#include <cstring>

namespace {
constexpr const char* NVS_KEYS[3][3] = {
    {"h_min", "h_max", "h_home"},
    {"l_min", "l_max", "l_home"},
    {"r_min", "r_max", "r_home"}
};
} // namespace

void ServoCalibration::begin() {
    resetAll();
    loadFromNvs();
}

bool ServoCalibration::isValidId(ServoId id) const {
    return static_cast<uint8_t>(id) < SERVO_COUNT;
}

bool ServoCalibration::validateLimits(uint8_t minAngle, uint8_t maxAngle, uint8_t homeAngle) const {
    if (maxAngle > 180 || minAngle >= maxAngle) {
        return false;
    }
    if (homeAngle < minAngle || homeAngle > maxAngle) {
        return false;
    }
    return true;
}

void ServoCalibration::loadFromNvs() {
    if (!_prefs.begin(NVS_CALIBRATION_NS, true)) {
        return;
    }

    for (uint8_t i = 0; i < SERVO_COUNT; ++i) {
        uint8_t minA = _prefs.getUChar(NVS_KEYS[i][0], DEFAULT_MIN_ANGLE);
        uint8_t maxA = _prefs.getUChar(NVS_KEYS[i][1], DEFAULT_MAX_ANGLE);
        uint8_t homeA = _prefs.getUChar(NVS_KEYS[i][2], DEFAULT_HOME_ANGLE);
        if (validateLimits(minA, maxA, homeA)) {
            _limits[i] = {minA, maxA, homeA};
        }
    }

    _prefs.end();
}

bool ServoCalibration::save() {
    if (!_prefs.begin(NVS_CALIBRATION_NS, false)) {
        return false;
    }

    for (uint8_t i = 0; i < SERVO_COUNT; ++i) {
        _prefs.putUChar(NVS_KEYS[i][0], _limits[i].minAngle);
        _prefs.putUChar(NVS_KEYS[i][1], _limits[i].maxAngle);
        _prefs.putUChar(NVS_KEYS[i][2], _limits[i].homeAngle);
    }

    _prefs.end();
    return true;
}

bool ServoCalibration::setLimits(ServoId id, uint8_t minAngle, uint8_t maxAngle, uint8_t homeAngle) {
    if (!isValidId(id) || !validateLimits(minAngle, maxAngle, homeAngle)) {
        return false;
    }
    _limits[static_cast<uint8_t>(id)] = {minAngle, maxAngle, homeAngle};
    return true;
}

bool ServoCalibration::setMin(ServoId id, uint8_t minAngle) {
    if (!isValidId(id)) {
        return false;
    }
    ServoLimits cur = _limits[static_cast<uint8_t>(id)];
    uint8_t home = (cur.homeAngle < minAngle) ? minAngle : cur.homeAngle;
    return setLimits(id, minAngle, cur.maxAngle, home);
}

bool ServoCalibration::setMax(ServoId id, uint8_t maxAngle) {
    if (!isValidId(id)) {
        return false;
    }
    ServoLimits cur = _limits[static_cast<uint8_t>(id)];
    uint8_t home = (cur.homeAngle > maxAngle) ? maxAngle : cur.homeAngle;
    return setLimits(id, cur.minAngle, maxAngle, home);
}

bool ServoCalibration::setHome(ServoId id, uint8_t homeAngle) {
    if (!isValidId(id)) {
        return false;
    }
    ServoLimits cur = _limits[static_cast<uint8_t>(id)];
    return setLimits(id, cur.minAngle, cur.maxAngle, homeAngle);
}

ServoLimits ServoCalibration::getLimits(ServoId id) const {
    if (!isValidId(id)) {
        return {DEFAULT_MIN_ANGLE, DEFAULT_MAX_ANGLE, DEFAULT_HOME_ANGLE};
    }
    return _limits[static_cast<uint8_t>(id)];
}

uint8_t ServoCalibration::getHomeAngle(ServoId id) const {
    return getLimits(id).homeAngle;
}

uint8_t ServoCalibration::clampAngle(ServoId id, int targetAngle) const {
    ServoLimits lim = getLimits(id);
    if (targetAngle < static_cast<int>(lim.minAngle)) {
        return lim.minAngle;
    }
    if (targetAngle > static_cast<int>(lim.maxAngle)) {
        return lim.maxAngle;
    }
    return static_cast<uint8_t>(targetAngle);
}

void ServoCalibration::reset(ServoId id) {
    if (!isValidId(id)) {
        return;
    }
    _limits[static_cast<uint8_t>(id)] = {DEFAULT_MIN_ANGLE, DEFAULT_MAX_ANGLE, DEFAULT_HOME_ANGLE};
}

void ServoCalibration::resetAll() {
    for (uint8_t i = 0; i < SERVO_COUNT; ++i) {
        _limits[i] = {DEFAULT_MIN_ANGLE, DEFAULT_MAX_ANGLE, DEFAULT_HOME_ANGLE};
    }
}

bool ServoCalibration::parseServoId(const char* name, ServoId& outId) {
    if (!name) {
        return false;
    }
    if (strcmp(name, "head") == 0) {
        outId = ServoId::HEAD;
        return true;
    }
    if (strcmp(name, "left_hand") == 0) {
        outId = ServoId::LEFT_HAND;
        return true;
    }
    if (strcmp(name, "right_hand") == 0) {
        outId = ServoId::RIGHT_HAND;
        return true;
    }
    return false;
}

const char* ServoCalibration::servoName(ServoId id) {
    switch (id) {
        case ServoId::HEAD:       return "head";
        case ServoId::LEFT_HAND:  return "left_hand";
        case ServoId::RIGHT_HAND: return "right_hand";
        default:                  return "unknown";
    }
}
