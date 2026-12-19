/**
 * @file DisplayService.h
 * @brief Display service that cycles through icon-and-text frames on the OLED.
 */

#pragma once

#include "display/OledDisplay.h"
#include "display/icons.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stddef.h>
#include <stdint.h>
#include <vector>

/**
 * @brief Measurement a frame can display; selects which cached reading feeds the label.
 */
enum class Metric : uint8_t {
    NONE,        /**< Static label: firstRow and secondRow are drawn as given. */
    TEMPERATURE, /**< Air temperature in degrees Celsius. */
    HUMIDITY,    /**< Relative humidity in percent. */
    PRESSURE,    /**< Air pressure in hPa. */
    SUN_POWER    /**< Solar panel power in watts. */
};

/**
 * @brief Procedural animation drawn on top of a frame's icon.
 */
enum class Animation : uint8_t {
    NONE,         /**< Static frame; redrawn only when its content changes. */
    ROTATING_RAYS /**< Sun rays rotating around the icon center. */
};

/**
 * @brief Latest known value of every displayed measurement; NAN means "not read yet".
 */
struct SensorReadings {
    float temperatureC; /**< Air temperature in degrees Celsius. */
    float humidityPct;  /**< Relative humidity in percent. */
    float pressureHpa;  /**< Air pressure in hPa. */
    float sunPowerW;    /**< Solar panel power in watts. */
};

/**
 * @brief One screen of the frame cycle: a text label and an icon.
 */
struct DisplayFrame {
    Metric metric;         /**< Measurement shown by this frame; NONE for a static label. */
    const char *firstRow;  /**< Static first label row (used when metric is NONE); must outlive the service. */
    const char *secondRow; /**< Optional static second row, drawn under the first; nullptr for none. */
    TextSize textSize;     /**< Size used to draw both label rows. */
    uint16_t textX;        /**< Horizontal pixel coordinate of both rows' origin. */
    uint16_t textY;        /**< Vertical pixel coordinate of the first row; the second row follows below it. */
    const Icon *icon;      /**< Icon drawn with the label; must outlive the service. */
    uint16_t iconX;        /**< Horizontal pixel coordinate of the icon origin. */
    uint16_t iconY;        /**< Vertical pixel coordinate of the icon origin. */
    Animation animation;   /**< Procedural animation drawn over the icon; NONE for a static frame. */
    uint32_t duration;     /**< Time in milliseconds the frame stays on screen. */
};

/**
 * @brief Cycles through a fixed set of display frames in a dedicated FreeRTOS task.
 *
 * @details The frame list is populated by the constructor. The first frame is a boot frame
 *          shown once after start(); the remaining frames cycle in order and wrap back to the
 *          second frame, so the boot frame is never shown again. After start(), a background
 *          task advances to the next frame when the current frame's duration elapses or when
 *          nextFrame() is called. The service also owns the "next frame" button and calls
 *          nextFrame() from its interrupt. The task is the only code that touches the display
 *          and the frame state.
 *
 *          Measurement frames show the latest cached values in latestReadings_, which the task
 *          refreshes periodically via refreshReadings() and redraws when the visible frame
 *          depends on them. latestReadings_ is static (one display service per device) and is
 *          only accessed from the task.
 *
 *          Frames with an Animation are redrawn about every 50 ms; the animation phase is derived
 *          from the time since the frame appeared, so it needs no extra state.
 */
class DisplayService {
public:
    /**
     * @brief Construct the service and populate the frame list without touching hardware.
     * @note The display is only initialized by start(), so a global instance is safe.
     */
    DisplayService();

    /**
     * @brief Initialize the display, render the boot frame, start the frame-cycle task and
     *        attach the next-frame button interrupt.
     * @return true when the display and the task are running; otherwise false.
     */
    bool start();

    /**
     * @brief Request an immediate switch to the next frame.
     * @details Only notifies the frame-cycle task, so it is safe to call from any task or ISR.
     */
    void nextFrame();

    /**
     * @brief Check if the display is initialized and the frame cycle is running.
     * @return true if the service is active; otherwise false.
     */
    bool isActive() const;

private:
    /**
     * @brief Button interrupt handler that debounces presses and calls nextFrame().
     * @param parameter Pointer to the owning DisplayService.
     */
    static void onButtonInterrupt(void *parameter);

    /**
     * @brief FreeRTOS task entry point.
     * @param parameter Pointer to the owning DisplayService.
     */
    static void taskEntry(void *parameter);

    /**
     * @brief Task loop: advances frames on duration elapsed or nextFrame(), and refreshes the
     *        cached readings periodically.
     */
    void run();

    /**
     * @brief Update latestReadings_ from the sensor service.
     * @note Placeholder: fills fictive values until the sensor service exists. Replace the
     *       body with the sensor service calls; keep NAN for a value that could not be read.
     */
    static void refreshReadings();

    /**
     * @brief Format the label rows of a frame, using cached readings for measurement frames.
     * @param frame Frame to format.
     * @param first Output buffer for the first row.
     * @param second Output buffer for the second row; empty when the frame has none.
     * @param size Capacity of each output buffer.
     */
    static void formatRows(const DisplayFrame &frame, char *first, char *second, size_t size);

    /**
     * @brief Switch to the next frame and render it. Must only be called from the task.
     * @details Wraps from the last frame to the first cycling frame, skipping the boot frame.
     */
    void advanceFrame();

    /**
     * @brief Draw the animation layer of a frame over its icon, based on the time since the frame appeared.
     * @param frame Frame whose animation is drawn.
     */
    void drawAnimation(const DisplayFrame &frame);

    /**
     * @brief Draw the current frame into the display buffer and send it to the OLED.
     */
    void renderCurrentFrame();

    static SensorReadings latestReadings_; /**< Latest cached measurements shown by measurement frames. */

    OledDisplay display_;              /**< OLED driver used to draw frames. */
    volatile bool active_;             /**< True while the display and task are running. */
    TaskHandle_t taskHandle_;          /**< Frame-cycle task handle; null until the task is created. */

    std::vector<DisplayFrame> frames_; /**< Boot frame at index 0, followed by the cycling frames. */
    size_t currentFrameIndex_;         /**< Index into frames_ of the frame on screen. */
    uint32_t frameStartTime_;          /**< millis() timestamp when the current frame was shown. */
    uint32_t lastRenderMs_;            /**< millis() timestamp of the last render; paces animation. */
    uint32_t lastReadingsRefreshMs_;   /**< millis() timestamp of the last readings refresh. */
    volatile uint32_t lastButtonPressMs_; /**< millis() timestamp of the last accepted button press. */
};
