#ifndef EYE_ANIMATION_H
#define EYE_ANIMATION_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Config.h"
#include "PinConfig.h"

/**
 * @brief Supported WALL-E OLED eye expressions.
 */
enum class EyeExpression : uint8_t {
    NORMAL = 0,
    HAPPY,
    SAD,
    EXCITED,
    SLEEP,
    HELLO,
    BYE,
    THINKING
};

/**
 * @brief Non-blocking 0.96" SSD1306 OLED eye animation controller.
 */
class EyeAnimation {
public:
    EyeAnimation();

    /**
     * @brief Initializes I2C and the SSD1306 OLED display.
     * @return true if display initialized successfully.
     */
    bool begin();

    /**
     * @brief Non-blocking frame update; call in loop().
     */
    void update();

    void setExpression(EyeExpression expr);
    EyeExpression getExpression() const { return _expr; }
    bool isReady() const { return _ready; }

    static bool parseExpression(const char* name, EyeExpression& outExpr);
    static const char* expressionName(EyeExpression expr);

private:
    Adafruit_SSD1306 _display;
    bool _ready = false;
    EyeExpression _expr = EyeExpression::NORMAL;

    uint32_t _lastFrameMs = 0;
    uint32_t _stateStartMs = 0;
    uint32_t _nextBlinkMs = 0;
    uint8_t  _blinkPhase = 0; // 0 = open, 1 = closing, 2 = closed, 3 = opening
    uint32_t _frameCount = 0;

    void renderFrame(uint32_t now);
    void drawEyePair(int16_t lx, int16_t ly, int16_t lw, int16_t lh,
                     int16_t rx, int16_t ry, int16_t rw, int16_t rh,
                     int8_t pupilDx, int8_t pupilDy);
    void drawNormal(uint32_t now);
    void drawHappy(uint32_t elapsed);
    void drawSad(uint32_t elapsed);
    void drawExcited(uint32_t elapsed);
    void drawSleep(uint32_t elapsed);
    void drawHello(uint32_t elapsed);
    void drawBye(uint32_t elapsed);
    void drawThinking(uint32_t elapsed);
};

#endif // EYE_ANIMATION_H
