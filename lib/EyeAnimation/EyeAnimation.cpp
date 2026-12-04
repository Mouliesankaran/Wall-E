#include "EyeAnimation.h"
#include <cstring>

namespace {
constexpr int16_t LEFT_EYE_X  = 38;
constexpr int16_t RIGHT_EYE_X = 90;
constexpr int16_t EYE_CENTER_Y = 32;
constexpr int16_t EYE_W = 34;
constexpr int16_t EYE_H = 34;
constexpr int16_t EYE_RADIUS = 8;
constexpr int16_t PUPIL_R = 5;
} // namespace

EyeAnimation::EyeAnimation()
    : _display(OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT, &Wire, -1) {}

bool EyeAnimation::begin() {
    Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
    if (!_display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
        Serial.println("[EyeAnimation] SSD1306 init failed!");
        _ready = false;
        return false;
    }

    _ready = true;
    _stateStartMs = millis();
    _nextBlinkMs = _stateStartMs + 2500;
    _display.clearDisplay();
    _display.display();
    Serial.println("[EyeAnimation] SSD1306 ready.");
    return true;
}

void EyeAnimation::setExpression(EyeExpression expr) {
    if (_expr == expr) {
        return;
    }
    _expr = expr;
    _stateStartMs = millis();
    _blinkPhase = 0;
    _nextBlinkMs = _stateStartMs + 2500;
}

void EyeAnimation::update() {
    if (!_ready) {
        return;
    }
    uint32_t now = millis();
    if (now - _lastFrameMs < OLED_FRAME_INTERVAL_MS) {
        return;
    }
    _lastFrameMs = now;
    _frameCount++;
    renderFrame(now);
}

void EyeAnimation::renderFrame(uint32_t now) {
    uint32_t elapsed = now - _stateStartMs;
    _display.clearDisplay();

    switch (_expr) {
        case EyeExpression::NORMAL:   drawNormal(now); break;
        case EyeExpression::HAPPY:    drawHappy(elapsed); break;
        case EyeExpression::SAD:      drawSad(elapsed); break;
        case EyeExpression::EXCITED:  drawExcited(elapsed); break;
        case EyeExpression::SLEEP:    drawSleep(elapsed); break;
        case EyeExpression::HELLO:    drawHello(elapsed); break;
        case EyeExpression::BYE:      drawBye(elapsed); break;
        case EyeExpression::THINKING: drawThinking(elapsed); break;
    }

    _display.display();
}

void EyeAnimation::drawEyePair(int16_t lx, int16_t ly, int16_t lw, int16_t lh,
                               int16_t rx, int16_t ry, int16_t rw, int16_t rh,
                               int8_t pupilDx, int8_t pupilDy) {
    if (lh <= 4) {
        _display.fillRoundRect(lx - lw / 2, ly - 2, lw, 4, 2, SSD1306_WHITE);
    } else {
        _display.fillRoundRect(lx - lw / 2, ly - lh / 2, lw, lh, EYE_RADIUS, SSD1306_WHITE);
        _display.fillCircle(lx + pupilDx, ly + pupilDy, PUPIL_R, SSD1306_BLACK);
        _display.fillCircle(lx + pupilDx - 2, ly + pupilDy - 2, 2, SSD1306_WHITE);
    }

    if (rh <= 4) {
        _display.fillRoundRect(rx - rw / 2, ry - 2, rw, 4, 2, SSD1306_WHITE);
    } else {
        _display.fillRoundRect(rx - rw / 2, ry - rh / 2, rw, rh, EYE_RADIUS, SSD1306_WHITE);
        _display.fillCircle(rx + pupilDx, ry + pupilDy, PUPIL_R, SSD1306_BLACK);
        _display.fillCircle(rx + pupilDx - 2, ry + pupilDy - 2, 2, SSD1306_WHITE);
    }
}

void EyeAnimation::drawNormal(uint32_t now) {
    int16_t h = EYE_H;

    if (_blinkPhase == 0 && now >= _nextBlinkMs) {
        _blinkPhase = 1;
    } else if (_blinkPhase == 1) {
        h = 14;
        _blinkPhase = 2;
    } else if (_blinkPhase == 2) {
        h = 4;
        _blinkPhase = 3;
    } else if (_blinkPhase == 3) {
        h = 18;
        _blinkPhase = 0;
        _nextBlinkMs = now + 2800 + (now % 1500);
    }

    // Subtle idle gaze shift
    int8_t dx = 0;
    uint32_t cycle = (_frameCount / 40) % 4;
    if (cycle == 1) dx = -3;
    else if (cycle == 3) dx = 3;

    drawEyePair(LEFT_EYE_X, EYE_CENTER_Y, EYE_W, h,
                RIGHT_EYE_X, EYE_CENTER_Y, EYE_W, h, dx, 0);
}

void EyeAnimation::drawHappy(uint32_t elapsed) {
    int16_t bounce = ((elapsed / 250) % 2 == 0) ? -2 : 2;
    int16_t y = EYE_CENTER_Y + bounce;

    // Thick upward-curved smiling eyes
    for (int16_t r = 13; r <= 17; ++r) {
        _display.drawCircle(LEFT_EYE_X, y + 6, r, SSD1306_WHITE);
        _display.drawCircle(RIGHT_EYE_X, y + 6, r, SSD1306_WHITE);
    }
    _display.fillRect(0, y + 7, OLED_SCREEN_WIDTH, OLED_SCREEN_HEIGHT - (y + 7), SSD1306_BLACK);
}

void EyeAnimation::drawSad(uint32_t elapsed) {
    int16_t drop = ((elapsed / 400) % 2 == 0) ? 1 : 2;
    drawEyePair(LEFT_EYE_X, EYE_CENTER_Y + 4, EYE_W, 24,
                RIGHT_EYE_X, EYE_CENTER_Y + 4, EYE_W, 24, 0, 3 + drop);

    // Inner-drooping eyebrows (cut off outer top corners for sad slant)
    _display.fillTriangle(LEFT_EYE_X - 20, EYE_CENTER_Y - 14,
                          LEFT_EYE_X + 20, EYE_CENTER_Y - 14,
                          LEFT_EYE_X - 20, EYE_CENTER_Y - 2, SSD1306_BLACK);
    _display.fillTriangle(RIGHT_EYE_X - 20, EYE_CENTER_Y - 14,
                          RIGHT_EYE_X + 20, EYE_CENTER_Y - 14,
                          RIGHT_EYE_X + 20, EYE_CENTER_Y - 2, SSD1306_BLACK);
}

void EyeAnimation::drawExcited(uint32_t elapsed) {
    int16_t pulse = ((elapsed / 120) % 2 == 0) ? 4 : 0;
    int16_t w = EYE_W + 4 + pulse;
    int16_t h = EYE_H + 6 + pulse;
    int8_t jx = ((elapsed / 150) % 2 == 0) ? -2 : 2;

    drawEyePair(LEFT_EYE_X, EYE_CENTER_Y, w, h,
                RIGHT_EYE_X, EYE_CENTER_Y, w, h, jx, -1);
}

void EyeAnimation::drawSleep(uint32_t elapsed) {
    // Closed peaceful eyes
    _display.fillRoundRect(LEFT_EYE_X - 16, EYE_CENTER_Y + 4, 32, 4, 2, SSD1306_WHITE);
    _display.fillRoundRect(RIGHT_EYE_X - 16, EYE_CENTER_Y + 4, 32, 4, 2, SSD1306_WHITE);

    // Floating Zzz
    int16_t step = (elapsed / 350) % 3;
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);
    _display.setCursor(98, 18 - step * 3);
    _display.print("z");
    if (step >= 1) {
        _display.setCursor(108, 12 - step * 2);
        _display.print("Z");
    }
    if (step >= 2) {
        _display.setTextSize(2);
        _display.setCursor(114, 2);
        _display.print("Z");
    }
}

void EyeAnimation::drawHello(uint32_t elapsed) {
    bool wink = ((elapsed / 450) % 3) == 1;
    int16_t bounce = ((elapsed / 200) % 2 == 0) ? -2 : 1;

    drawEyePair(LEFT_EYE_X, EYE_CENTER_Y + bounce, EYE_W, EYE_H,
                RIGHT_EYE_X, EYE_CENTER_Y + bounce, EYE_W, wink ? 4 : EYE_H,
                2, -2);
}

void EyeAnimation::drawBye(uint32_t elapsed) {
    bool wink = ((elapsed / 500) % 2) == 1;
    drawEyePair(LEFT_EYE_X, EYE_CENTER_Y, EYE_W, wink ? 4 : 28,
                RIGHT_EYE_X, EYE_CENTER_Y, EYE_W, 28,
                -2, 0);
}

void EyeAnimation::drawThinking(uint32_t elapsed) {
    uint8_t phase = (elapsed / 400) % 4;
    int8_t dx = (phase == 0) ? -5 : (phase == 2 ? 5 : 0);
    int8_t dy = -4;

    drawEyePair(LEFT_EYE_X, EYE_CENTER_Y - 4, EYE_W, 28,
                RIGHT_EYE_X, EYE_CENTER_Y - 4, EYE_W, 28,
                dx, dy);

    // Animated "..." dots at bottom
    uint8_t dots = (elapsed / 300) % 4;
    for (uint8_t i = 0; i < dots; ++i) {
        _display.fillCircle(54 + i * 10, 56, 2, SSD1306_WHITE);
    }
}

bool EyeAnimation::parseExpression(const char* name, EyeExpression& outExpr) {
    if (!name) return false;
    if (strcmp(name, "normal") == 0)   { outExpr = EyeExpression::NORMAL;   return true; }
    if (strcmp(name, "happy") == 0)    { outExpr = EyeExpression::HAPPY;    return true; }
    if (strcmp(name, "sad") == 0)      { outExpr = EyeExpression::SAD;      return true; }
    if (strcmp(name, "excited") == 0)  { outExpr = EyeExpression::EXCITED;  return true; }
    if (strcmp(name, "sleep") == 0)    { outExpr = EyeExpression::SLEEP;    return true; }
    if (strcmp(name, "hello") == 0)    { outExpr = EyeExpression::HELLO;    return true; }
    if (strcmp(name, "bye") == 0)      { outExpr = EyeExpression::BYE;      return true; }
    if (strcmp(name, "thinking") == 0) { outExpr = EyeExpression::THINKING; return true; }
    return false;
}

const char* EyeAnimation::expressionName(EyeExpression expr) {
    switch (expr) {
        case EyeExpression::NORMAL:   return "normal";
        case EyeExpression::HAPPY:    return "happy";
        case EyeExpression::SAD:      return "sad";
        case EyeExpression::EXCITED:  return "excited";
        case EyeExpression::SLEEP:    return "sleep";
        case EyeExpression::HELLO:    return "hello";
        case EyeExpression::BYE:      return "bye";
        case EyeExpression::THINKING: return "thinking";
        default:                      return "normal";
    }
}
