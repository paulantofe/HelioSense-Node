# HelioSense Node Copilot Instructions

## Repository scope

- This repository currently contains the `firmware/` PlatformIO project for an ESP32-S3 DevKitC-1 using the Arduino framework and C++.
- The project is a university weather node, solar tracker, and ambient lamp. Planned hardware includes an OLED/display, AHT20/BMP280 sensors, INA219 power monitor, LDRs, two servos, WS2812 LEDs, buttons, Wi-Fi weather access, and BLE configuration.
- Keep firmware modular: separate device drivers from application/services and tasks. Do not grow `setup()`/`loop()` into the entire application.
- Do not add cloud storage or other remote services unless explicitly requested.

## Build, test, and analysis

Run PlatformIO commands from `firmware\`, not the repository root:

```powershell
cd firmware
pio run -e esp32-s3
pio run -e esp32-s3 -t upload
pio device monitor -e esp32-s3
pio check -e esp32-s3
pio test -e esp32-s3
pio test -e esp32-s3 -f <test-name>
```

`esp32-s3` is the only configured environment in `platformio.ini`; it targets `esp32-s3-devkitc-1` at 115200 baud and currently depends on `adafruit/Adafruit SSD1306`. The repository does not yet contain test cases or a separate formatter/linter configuration. When tests are added under `firmware\test\`, use the `-f` form above to run one PlatformIO test filter.

## Architecture

- `firmware\src\main.cpp` is the application entry point. It initializes serial output and the display, renders the current demo bitmap, then yields with FreeRTOS.
- `firmware\include\display\` contains public display-facing headers and bitmap assets; `firmware\src\display\` contains the corresponding implementation.
- The current `OledDisplay` class is a hardware abstraction around Adafruit SSD1306. It owns the display buffer, initializes the shared I2C bus, exposes drawing operations, and only sends pixels to the controller on `refresh()`.
- The OLED implementation currently owns the board-specific I2C settings: SDA GPIO 8, SCL GPIO 9, 400 kHz, address `0x3C`, 128x64 display, and no reset pin. Preserve this dependency direction: higher-level code should use the wrapper rather than directly coupling to Adafruit SSD1306.
- The empty `app`, `board`, `devices`, `services`, and `tasks` directories indicate the intended decomposition for future features; add code to the narrowest appropriate module rather than centralizing unrelated hardware logic.

## Code conventions

- Document source/header files, public APIs, private helpers, macros, and state variables with Doxygen. Use trailing comments such as `/**< ... */` for member/state variables.
- Keep hardware-specific constants local to the driver that owns the hardware. Expose behavior through small, testable interfaces.
- Guard hardware operations when initialization has failed and validate nullable pointers and enum-like inputs, following the defensive checks in `OledDisplay`.
- Keep display drawing separate from display transfer: update the local buffer through drawing methods and call `refresh()` explicitly.
- Use standard ESP32/PlatformIO-compatible libraries and modern embedded C++. Use FreeRTOS APIs selectively for timing isolation or background tasks.

## Hardware constraints

- The ESP32-S3 and all sensor I2C pull-ups operate at 3.3 V; do not feed 5 V into an ESP32-S3 3.3 V pin.
- The regulated 5 V rail supplies the ESP32-S3 VIN/5 V input, WS2812 ring, and servo motors. Keep servo/LED peak current separate from sensor wiring and provide local bulk decoupling.
- The solar panel feeds the charger input through a correctly oriented Schottky diode. Preserve safe mechanical limits, low-battery behavior, and fault-aware handling when implementing tracking or power features.
- Weather data may combine local measurements with internet data when Wi-Fi is available; local operation should remain meaningful when connectivity is unavailable.
