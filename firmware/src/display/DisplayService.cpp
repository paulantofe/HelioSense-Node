/**
 * @file DisplayService.cpp
 * @brief Display service implementation: frame list, rendering and the frame-cycle task.
 */

#include "display/DisplayService.h"
#include "display/icons.h"

#include <Arduino.h>
#include <math.h>
#include <stdio.h>

namespace {
constexpr const char *kTaskName = "DisplayService"; /**< FreeRTOS task name. */
constexpr uint32_t kTaskStackSize = 4096;           /**< Task stack size in bytes. */
constexpr UBaseType_t kTaskPriority = 1;            /**< Task priority. */
constexpr TickType_t kMinWaitTicks = 1;             /**< Prevents a busy loop when a frame duration is 0. */
constexpr uint32_t kFrameDurationMs = 5000;         /**< Time every frame, including the boot frame, stays on screen. */
constexpr size_t kFirstCycleFrameIndex = 1;         /**< First frame after the boot frame; the cycle wraps back here. */
constexpr uint8_t kNextFrameButtonPin = 0;          /**< DevKitC-1 BOOT button, active low. */
constexpr uint32_t kButtonDebounceMs = 200;         /**< Minimum time between accepted button presses. */
constexpr uint16_t kGlyphHeightPx = 8;              /**< Glyph height at text size 1; scales with the text size. */
constexpr uint16_t kRowGapPx = 2;                   /**< Vertical gap between the two label rows. */
constexpr uint32_t kReadingsRefreshMs = 1000;       /**< Period between refreshes of the cached readings. */
constexpr size_t kRowBufferSize = 8;                /**< Capacity of a formatted label row, including the terminator. */
constexpr const char *kNoValueText = "--";          /**< Shown for a reading that is not available (NAN). */
constexpr uint32_t kAnimationIntervalMs = 50;       /**< Minimum time between redraws of an animated frame (~20 fps). */
constexpr uint32_t kRaysRotationPeriodMs = 8000;    /**< Time for the logo rays to make one full turn. */
constexpr uint8_t kRayCount = 8;                    /**< Number of rays around the logo. */
constexpr float kRayCenter = 31.5f;                 /**< Rays center, in pixels from the icon origin (64x64 icon). */
constexpr float kRayInnerRadius = 23.0f;            /**< Distance from the center to the base of a ray. */
constexpr float kRayOuterRadius = 31.5f;            /**< Distance from the center to the tip of a ray. */
constexpr float kRayHalfWidth = 2.0f;               /**< Half the width of a ray at its base. */

/* ----------- Display Frames ----------- */

/** @brief Project logo splash frame. */
const DisplayFrame kLogoFrame = {
    Metric::NONE,
    "Helio",
    "Sense",
    TextSize::TEXT_SIZE_MEDIUM,
    65,
    14,
    &heliosenseLogoIcon,
    0,
    0,
    Animation::ROTATING_RAYS,
    kFrameDurationMs
};

/** @brief Temperature frame. */
const DisplayFrame kTemperatureFrame = {
    Metric::TEMPERATURE,
    nullptr,
    nullptr,
    TextSize::TEXT_SIZE_MEDIUM,
    65,
    18,
    &thermometerIcon,
    0,
    0,
    Animation::NONE,
    kFrameDurationMs
};

/** @brief Air humidity frame. */
const DisplayFrame kHumidityFrame = {
    Metric::HUMIDITY,
    nullptr,
    nullptr,
    TextSize::TEXT_SIZE_MEDIUM,
    65,
    18,
    &airHumidityIcon,
    0,
    0,
    Animation::NONE,
    kFrameDurationMs
};

/** @brief Air pressure frame; the unit is added as the second row. */
const DisplayFrame kPressureFrame = {
    Metric::PRESSURE,
    nullptr,
    nullptr,
    TextSize::TEXT_SIZE_MEDIUM,
    65,
    14,
    &airPressureIcon,
    0,
    0,
    Animation::NONE,
    kFrameDurationMs
};

/** @brief Solar power frame. */
const DisplayFrame kSunPowerFrame = {
    Metric::SUN_POWER,
    nullptr,
    nullptr,
    TextSize::TEXT_SIZE_MEDIUM,
    65,
    18,
    &sunThunderboltIcon,
    0,
    0,
    Animation::NONE,
    kFrameDurationMs
};

/* -------------------------------------- */

} // namespace

SensorReadings DisplayService::latestReadings_ = {NAN, NAN, NAN, NAN};

DisplayService::DisplayService()
    : active_(false),
      taskHandle_(nullptr),
      currentFrameIndex_(0),
      frameStartTime_(0),
      lastRenderMs_(0),
      lastReadingsRefreshMs_(0),
      lastButtonPressMs_(0) {
        frames_.push_back(kLogoFrame);
        frames_.push_back(kTemperatureFrame);
        frames_.push_back(kHumidityFrame);
        frames_.push_back(kPressureFrame);
        frames_.push_back(kSunPowerFrame);
}

bool DisplayService::start()  {
    if (taskHandle_ != nullptr) {
        return true;
    }

    if (frames_.empty() || !display_.begin()) { 
        active_ = false;
        return false;
    }

    active_ = true;

    refreshReadings();
    lastReadingsRefreshMs_ = millis();
    frameStartTime_ = millis();
    renderCurrentFrame();

    if (xTaskCreate(taskEntry, kTaskName, kTaskStackSize, this, kTaskPriority, &taskHandle_) != pdPASS) {
        taskHandle_ = nullptr;
        active_ = false;
        return false;
    }

    pinMode(kNextFrameButtonPin, INPUT_PULLUP);
    attachInterruptArg(digitalPinToInterrupt(kNextFrameButtonPin), onButtonInterrupt, this, FALLING);

    return true;
}

void IRAM_ATTR DisplayService::onButtonInterrupt(void *parameter) {
    DisplayService *service = static_cast<DisplayService *>(parameter);

    const uint32_t now = millis();
    if (now - service->lastButtonPressMs_ < kButtonDebounceMs) {
        return;
    }

    service->lastButtonPressMs_ = now;
    service->nextFrame();
}

void DisplayService::taskEntry(void *parameter) {
    static_cast<DisplayService *>(parameter)->run();
}

void DisplayService::run() {
    for (;;) {
        const uint32_t now = millis();
        const uint32_t frameElapsedMs = now - frameStartTime_;
        const uint32_t durationMs = frames_[currentFrameIndex_].duration;
        const uint32_t readingsElapsedMs = now - lastReadingsRefreshMs_;

        // Sleep until the earliest of: frame end, next readings refresh, next animation redraw.
        uint32_t waitMs = frameElapsedMs < durationMs ? durationMs - frameElapsedMs : 0;
        const uint32_t readingsWaitMs = readingsElapsedMs < kReadingsRefreshMs ? kReadingsRefreshMs - readingsElapsedMs : 0;
        if (readingsWaitMs < waitMs) {
            waitMs = readingsWaitMs;
        }

        const bool animated = frames_[currentFrameIndex_].animation != Animation::NONE;
        if (animated) {
            const uint32_t renderElapsedMs = now - lastRenderMs_;
            const uint32_t animationWaitMs = renderElapsedMs < kAnimationIntervalMs ? kAnimationIntervalMs - renderElapsedMs : 0;
            if (animationWaitMs < waitMs) {
                waitMs = animationWaitMs;
            }
        }

        TickType_t waitTicks = pdMS_TO_TICKS(waitMs);
        if (waitTicks < kMinWaitTicks) {
            waitTicks = kMinWaitTicks;
        }

        // Returns early with a non-zero count when nextFrame() notified the task.
        const bool requested = ulTaskNotifyTake(pdTRUE, waitTicks) > 0;

        if (requested || (millis() - frameStartTime_) >= durationMs) {
            advanceFrame();
        }

        if ((millis() - lastReadingsRefreshMs_) >= kReadingsRefreshMs) {
            refreshReadings();
            lastReadingsRefreshMs_ = millis();

            // Redraw so a visible measurement frame shows the new value.
            if (frames_[currentFrameIndex_].metric != Metric::NONE) {
                renderCurrentFrame();
            }
        }

        // Frame advance and readings redraws already render; only redraw if the animation is due.
        if (frames_[currentFrameIndex_].animation != Animation::NONE &&
            (millis() - lastRenderMs_) >= kAnimationIntervalMs) {
            renderCurrentFrame();
        }
    }
}

void DisplayService::refreshReadings() {
    // Placeholder values until the sensor service provides real measurements.
    latestReadings_.temperatureC = 23.5f;
    latestReadings_.humidityPct = 48.0f;
    latestReadings_.pressureHpa = 1013.0f;
    latestReadings_.sunPowerW = 2.0f;
}

void DisplayService::formatRows(const DisplayFrame &frame, char *first, char *second, size_t size) {
    first[0] = '\0';
    second[0] = '\0';

    float value = NAN;
    const char *format = "";
    const char *unitRow = nullptr;

    switch (frame.metric) {
    case Metric::TEMPERATURE:
        value = latestReadings_.temperatureC;
        format = "%.1fC";
        break;
    case Metric::HUMIDITY:
        value = latestReadings_.humidityPct;
        format = "%.0f%%";
        break;
    case Metric::PRESSURE:
        value = latestReadings_.pressureHpa;
        format = "%.0f";
        unitRow = "hPa";
        break;
    case Metric::SUN_POWER:
        value = latestReadings_.sunPowerW;
        format = "%.1fW";
        break;
    case Metric::NONE:
    default:
        if (frame.firstRow != nullptr) { snprintf(first, size, "%s", frame.firstRow); }
        if (frame.secondRow != nullptr) { snprintf(second, size, "%s", frame.secondRow); }
        return;
    }

    if (isnan(value)) {
        snprintf(first, size, "%s", kNoValueText);
    } else {
        snprintf(first, size, format, static_cast<double>(value));
    }

    if (unitRow != nullptr) {
        snprintf(second, size, "%s", unitRow);
    }
}

void DisplayService::renderCurrentFrame() {
    if (!active_) { return; }
    
    display_.clear();
    const DisplayFrame &frame = frames_[currentFrameIndex_];

    char firstRow[kRowBufferSize];
    char secondRow[kRowBufferSize];
    formatRows(frame, firstRow, secondRow, kRowBufferSize);

    display_.drawText(frame.textX, frame.textY, frame.textSize, firstRow);
    if (secondRow[0] != '\0') {
        const uint16_t rowHeight = kGlyphHeightPx * static_cast<uint8_t>(frame.textSize) + kRowGapPx;
        display_.drawText(frame.textX, frame.textY + rowHeight, frame.textSize, secondRow);
    }
    display_.drawBitmap(frame.iconX, frame.iconY, frame.icon->bitmap, frame.icon->width, frame.icon->height);
    drawAnimation(frame);
    display_.refresh();
    lastRenderMs_ = millis();
}

void DisplayService::drawAnimation(const DisplayFrame &frame) {
    if (frame.animation != Animation::ROTATING_RAYS) { return; }

    const float phase = static_cast<float>((millis() - frameStartTime_) % kRaysRotationPeriodMs) /
                        static_cast<float>(kRaysRotationPeriodMs);
    const float baseAngle = phase * 2.0f * static_cast<float>(M_PI);
    const float cx = frame.iconX + kRayCenter;
    const float cy = frame.iconY + kRayCenter;

    for (uint8_t i = 0; i < kRayCount; ++i) {
        const float angle = baseAngle + (2.0f * static_cast<float>(M_PI) * i) / kRayCount;
        const float dx = cosf(angle);
        const float dy = sinf(angle);

        // Triangle: base of width 2 * kRayHalfWidth at the inner radius, tip at the outer radius.
        display_.fillTriangle(
            lroundf(cx + dx * kRayInnerRadius - dy * kRayHalfWidth),
            lroundf(cy + dy * kRayInnerRadius + dx * kRayHalfWidth),
            lroundf(cx + dx * kRayInnerRadius + dy * kRayHalfWidth),
            lroundf(cy + dy * kRayInnerRadius - dx * kRayHalfWidth),
            lroundf(cx + dx * kRayOuterRadius),
            lroundf(cy + dy * kRayOuterRadius));
    }
}

void DisplayService::nextFrame() {
    if (!active_ || taskHandle_ == nullptr) { return; }

    if (xPortInIsrContext()) {
        BaseType_t higherPriorityTaskWoken = pdFALSE;
        vTaskNotifyGiveFromISR(taskHandle_, &higherPriorityTaskWoken);
        if (higherPriorityTaskWoken == pdTRUE) {
            portYIELD_FROM_ISR();
        }
    } else {
        xTaskNotifyGive(taskHandle_);
    }
}

void DisplayService::advanceFrame() {
    size_t nextIndex = currentFrameIndex_ + 1;
    if (nextIndex >= frames_.size()) {
        // Wrap to the first cycling frame so the boot frame is never shown again.
        nextIndex = kFirstCycleFrameIndex < frames_.size() ? kFirstCycleFrameIndex : 0;
    }

    currentFrameIndex_ = nextIndex;
    frameStartTime_ = millis(); // Set before rendering so animations start at phase zero.
    renderCurrentFrame();
}

bool DisplayService::isActive() const {
    return active_;
}


