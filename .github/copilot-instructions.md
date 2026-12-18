# HelioSense Node Copilot Instructions

## Project Context

This is a university project. The code should be modular, clean, and well documented, while following production-oriented engineering practices where practical. Help achieve this goal by designing, implementing, debugging, reviewing, and documenting the firmware.

## ESP32-S3

- Target the ESP32-S3 as the primary production controller.
- Prefer standard ESP32 and PlatformIO-compatible libraries.

## Firmware

- Use PlatformIO with the Arduino framework and C++.
- The PlatformIO project is in `firmware/`; run `pio` commands from that directory, not the repository root.
- Use the PlatformIO (`pio`) terminal workflow for project initialization, dependency management, building, uploading, monitoring, testing, and static analysis.
- Use modern embedded C++ standards.
- Place the opening `{` on the same line as the function declaration.
- Document variables with trailing Doxygen comments in the form `/**< documentation */`.
- Document each source/header file, public API, private helper function, macro, and state variable with Doxygen where applicable.
- Organize firmware into clear modules or services, such as sensors, display, tracking, power, connectivity, and storage.
- Keep sensor, display, and control logic testable and independent from hardware setup where practical.
- Use ESP32 FreeRTOS APIs selectively when background tasks or timing isolation are useful.
- Avoid putting the complete application in one large `loop()` function.

## Final Concept

HelioSense Node is a 3D-printed weather node, solar-tracking unit, and ambient desk lamp for nighttime use. It should:

- Use a small solar panel with a rechargeable battery and conservative power handling.
- Provide two-axis solar tracking using light sensors and servo motors.
- Display temperature, humidity, pressure, and weather forecasts obtained from a REST API when network connectivity is available.
- Include an ambient lamp light using WS2812 LEDs.
- Support local user interaction through buttons.
- Support a BLE app for setup and configuration.
- Include safe mechanical limits, low-battery behavior, and fault-aware operation.

## Hardware Baseline

This is a planning reference for software work. The project's authoritative hardware documentation will be maintained in `README.md`.

- ESP32-S3 development board as the primary controller.
- Protected Li-Ion 18650 cell in an 18650 Battery Holder V3 powerbank/charger module.
- 6 V, 3.5 W solar panel connected to the V3 charging input through a Schottky diode to prevent reverse current into the panel.
- Ring of 12 WS2812 addressable LEDs.
- INA219 current and voltage monitor.
- AHT20 temperature/humidity sensor and BMP280 pressure sensor on the I2C bus.
- Four LDR light sensors with resistor voltage dividers connected to ADC inputs.
- Two MG90S servo motors for two-axis tracking.
- Schottky diode on the solar-panel positive lead, with suitable current and reverse-voltage ratings.

The V3 module provides regulated 5 V and approximately 3 V outputs for the system. The solar input must remain within the V3 charging-input voltage range; the panel may stop charging in weak sunlight when its voltage falls below the module threshold. Keep servo and WS2812 peak-current demands within the V3 output capability, and use appropriate decoupling and shared grounding.

## Hardware Wiring Summary

This is a high-level software-context summary for code writing, review, and debugging. It is not the source of truth for the project's hardware; the future `README.md` hardware documentation is authoritative.

- Connect the solar-panel positive lead to the V3 charging input through a correctly oriented Schottky diode; connect the panel negative lead directly to V3 IN−.
- Use the V3 regulated 5 V output for the ESP32-S3 board's 5 V/VIN input, the WS2812 ring, and the MG90S servo supply. Do not feed 5 V into an ESP32-S3 3.3 V pin.
- Power the INA219, AHT20, BMP280, and LDR voltage dividers from the ESP32-S3 3.3 V rail when their breakout boards support 3.3 V operation.
- Keep I2C pull-ups at 3.3 V and connect all grounds together.
- Route servos and WS2812 LEDs as high-current branches separate from the sensor wiring. Add local bulk decoupling, especially near the LED ring and servos.

## Data

- Do not add cloud services or remote data storage unless explicitly requested.
- Weather information may combine onboard measurements with internet weather data when Wi-Fi is available.
