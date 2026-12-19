/**
 * @file OledDisplay.cpp
 * @brief OLED display driver implementation.
 */

#include "display/OledDisplay.h"

#include <Wire.h>

namespace {
constexpr uint8_t kI2cSdaPin = 8;
constexpr uint8_t kI2cSclPin = 9;
constexpr uint32_t kI2cFrequency = 400000;
constexpr uint8_t kDisplayAddress = 0x3C;
constexpr int8_t kDisplayResetPin = -1;
constexpr uint8_t kDisplayWidth = 128;
constexpr uint8_t kDisplayHeight = 64;
} // namespace

OledDisplay::OledDisplay()
    : display_(
          kDisplayWidth,
          kDisplayHeight,
          &Wire,
          kDisplayResetPin),
      initialized_(false) {
}

bool OledDisplay::begin() {
    Wire.begin(kI2cSdaPin, kI2cSclPin, kI2cFrequency);

    initialized_ = display_.begin(
        SSD1306_SWITCHCAPVCC,
        kDisplayAddress);

    return initialized_;
}

void OledDisplay::clear() {
    if (!initialized_) {
        return;
    }

    display_.clearDisplay();
}

bool OledDisplay::isReady() const {
    return initialized_;
}

void OledDisplay::drawBitmap(
    int16_t x,
    int16_t y,
    const uint8_t *bitmap,
    int16_t width,
    int16_t height) {
    if (!initialized_ || bitmap == nullptr) {
        return;
    }

    display_.drawBitmap(
        x,
        y,
        bitmap,
        width,
        height,
        SSD1306_WHITE);
}

void OledDisplay::drawCircle(int16_t x, int16_t y, int16_t radius) {
    if (!initialized_) {
        return;
    }

    display_.drawCircle(x, y, radius, SSD1306_WHITE);
}

void OledDisplay::fillTriangle(
    int16_t x0,
    int16_t y0,
    int16_t x1,
    int16_t y1,
    int16_t x2,
    int16_t y2) {
    if (!initialized_) {
        return;
    }

    display_.fillTriangle(x0, y0, x1, y1, x2, y2, SSD1306_WHITE);
}

void OledDisplay::drawText(
    int16_t x,
    int16_t y,
    TextSize textSize,
    const char *text) {
    if (!initialized_ || text == nullptr) {
        return;
    }

    const uint8_t textSizeValue = static_cast<uint8_t>(textSize);
    if (textSizeValue < static_cast<uint8_t>(TextSize::TEXT_SIZE_SMALL) ||
        textSizeValue > static_cast<uint8_t>(TextSize::TEXT_SIZE_LARGE)) {
        return;
    }

    display_.setTextColor(SSD1306_WHITE);
    display_.setTextSize(textSizeValue);
    display_.setTextWrap(false); // Overflow is clipped instead of wrapping onto other content.
    display_.setCursor(x, y);
    display_.print(text);
}

void OledDisplay::refresh() {
    if (!initialized_) {
        return;
    }

    display_.display();
}
