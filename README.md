# WALL-E Interactive Robot

A modular, ESP32-based interactive WALL-E-inspired robot built with PlatformIO and the ESP32 Arduino framework.

## Project Overview

The robot supports:
- Web-based differential-drive motion control & individual servo control
- Persistent NVS servo calibration (Head, Left Hand, Right Hand)
- Non-blocking ultrasonic obstacle detection & avoidance
- OLED eye animations (Phase 2)
- I2S audio playback (Phase 3)
- Offline voice command recognition (Phase 4)

## Hardware Requirements

- **Controller:** ESP32 DevKit + GPIO Expansion Board
- **Servos (5 total):**
  - 3x SG90 180° (Head, Left Hand, Right Hand)
  - 2x 360° Continuous Rotation (Left Wheel, Right Wheel)
- **Sensors & Peripherals:**
  - HC-SR04 Ultrasonic Sensor (head-mounted, with 5V → 3.3V divider on `ECHO`)
  - 0.96" SSD1306 OLED Display (I2C)
  - MAX98357A I2S Amplifier + 8Ω 0.5W Speaker
  - INMP441 I2S Microphone
- **Power:** 3S 12V 6000mAh Li-ion battery with dual regulated 5V DC-DC buck converters (separate rails for servos and ESP32 logic, common GND).

## Software Requirements

- VS Code + PlatformIO
- ESP32 Arduino Framework

## Folder Structure

```text
WALL-E/
├── platformio.ini
├── README.md
├── sound/                     # Pre-recorded MP3 audio assets
├── src/
│   └── main.cpp               # Module initialization & coordination only
├── include/
│   ├── Config.h               # System & tuning constants
│   └── PinConfig.h            # GPIO pin definitions
├── lib/
│   ├── MotionControl/         # Phase 1: Differential drive & servo control
│   ├── ServoCalibration/      # Phase 1: NVS calibration & angle limits
│   ├── ObstacleAvoidance/     # Phase 1: Non-blocking HC-SR04 avoidance
│   ├── WebServer/             # Phase 1: LittleFS + AsyncWebServer/WebSocket
│   ├── EyeAnimation/          # Phase 2: SSD1306 OLED expressions
│   ├── AudioControl/          # Phase 3: MAX98357A I2S playback
│   └── VoiceControl/          # Phase 4: INMP441 voice commands
├── data/                      # Frontend (HTML, CSS, JS) served via LittleFS
└── test/                      # Unit / module tests
```

## GPIO Configuration

| Component | Signal | GPIO | Phase | Notes |
|---|---|---|---|---|
| Head Servo | PWM | `13` | 1 | SG90 180° |
| Left Hand Servo | PWM | `14` | 1 | SG90 180° |
| Right Hand Servo | PWM | `27` | 1 | SG90 180° |
| Left Wheel Servo | PWM | `26` | 1 | 360° Continuous |
| Right Wheel Servo | PWM | `25` | 1 | 360° Continuous |
| HC-SR04 | `TRIG` | `32` | 1 | 3.3V Output |
| HC-SR04 | `ECHO` | `34` | 1 | Input-only (requires 5V → 3.3V divider) |
| SSD1306 OLED | `SDA` / `SCL` | `21` / `22` | 2 (Reserved) | I2C |
| MAX98357A Amp | `BCLK` / `LRC` / `DIN` | `18` / `19` / `23` | 3 (Reserved) | I2S0 |
| INMP441 Mic | `SCK` / `WS` / `SD` | `33` / `17` / `35` | 4 (Reserved) | I2S1 |

## Build & Upload Commands

```bash
# Build firmware
pio run

# Upload firmware to ESP32
pio run --target upload

# Upload LittleFS web files (data/)
pio run --target uploadfs

# Open serial monitor
pio device monitor
```

## Development Status

### Completed Modules
- **Phase 1 (Simulation Verified):**
  - `ServoCalibration` (NVS persistent min/max/home limits)
  - `MotionControl` (5-servo differential drive & clamped positional control)
  - `ObstacleAvoidance` (non-blocking HC-SR04 state machine & forward safety override)
  - `WebServer` (LittleFS + AsyncWebSocket server)
  - `data/` (`index.html`, `style.css`, `script.js` responsive control UI)
- **Phase 2 (Implemented):**
  - `EyeAnimation` (0.96" SSD1306 OLED non-blocking expressions: Normal, Happy, Sad, Excited, Sleep, Hello, Bye, Thinking)

### Remaining Tasks
- **Phase 2 Simulation/Hardware Test:** Verify all 8 OLED expressions on `oled1` in Wokwi / hardware
- **Phase 3:** `AudioControl`
- **Phase 4:** `VoiceControl`
- **Integration:** Emotion & Action coordination
