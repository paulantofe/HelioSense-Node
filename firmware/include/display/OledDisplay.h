/**
 * @file OledDisplay.h
 * @brief Public hardware-driver interface for the OLED display.
 */

#pragma once

#include <Adafruit_SSD1306.h>
#include <stdint.h>

/**
 * @brief Supported OLED text sizes.
 */
enum class TextSize : uint8_t {
    TEXT_SIZE_SMALL = 1,
    TEXT_SIZE_MEDIUM = 2,
    TEXT_SIZE_LARGE = 3
};

/**
 * @brief Hardware abstraction for an I2C monochrome OLED display.
 *
 * @details This class wraps the underlying OLED library and exposes drawing operations
 *          for higher-level display services.
 */
class OledDisplay {
public:
    /**
     * @brief Construct an uninitialized OLED display driver.
     */
    OledDisplay();

    /**
     * @brief Initialize the I2C bus and OLED controller.
     * @return true when the OLED initializes successfully; otherwise false.
     */
    bool begin();

    /**
     * @brief Clear the local display buffer.
     */
    void clear();

    /**
     * @brief Check if the OLED display is initialized and ready.
     * @return true if the display is ready; otherwise false.
     */
    bool isReady() const;

    /**
     * @brief Draw a monochrome bitmap into the local display buffer.
     * @param x Horizontal pixel coordinate of the bitmap origin.
     * @param y Vertical pixel coordinate of the bitmap origin.
     * @param bitmap Pointer to the bitmap byte data.
     * @param width Bitmap width in pixels.
     * @param height Bitmap height in pixels.
     */
    void drawBitmap(
        int16_t x,
        int16_t y,
        const uint8_t *bitmap,
        int16_t width,
        int16_t height);

    /**
     * @brief Draw a circle into the local display buffer.
     * @param x Horizontal pixel coordinate of the circle center.
     * @param y Vertical pixel coordinate of the circle center.
     * @param radius Radius of the circle in pixels.
     */
    void drawCircle(int16_t x, int16_t y, int16_t radius);

    /**
     * @brief Draw text into the local display buffer.
     * @param x Horizontal pixel coordinate of the text origin.
     * @param y Vertical pixel coordinate of the text origin.
     * @param textSize Size of the text to draw.
     * @param text Null-terminated text to draw.
     */
    void drawText(
        int16_t x, 
        int16_t y, 
        TextSize textSize, 
        const char *text);

    /**
     * @brief Send the local display buffer to the OLED controller.
     */
    void refresh();
    
private: 
    Adafruit_SSD1306 display_; /**< Adafruit OLED driver instance. */
    bool initialized_;         /**< Indicates whether the OLED initialized successfully. */
};
