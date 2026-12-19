/**
 * @file icons.h
 * @brief Public descriptors for display bitmap icons.
 */

#pragma once

#include <stdint.h>

/**
 * @brief Bitmap data and dimensions for a display icon.
 */
struct Icon {
    const uint8_t *bitmap; /**< Bitmap bytes stored in program memory. */
    uint16_t width;        /**< Bitmap width in pixels. */
    uint16_t height;       /**< Bitmap height in pixels. */
};

/**
 * @brief HelioSense project logo core: a sun disc with an "H" cut-out, without rays.
 * @details The rays are drawn by DisplayService (Animation::ROTATING_RAYS) so they can rotate.
 */
extern const Icon heliosenseLogoIcon;

/**
 * @brief Thermometer icon.
 */
extern const Icon thermometerIcon;

/**
 * @brief Sun and thunderbolt icon.
 */
extern const Icon sunThunderboltIcon;

/**
 * @brief Air pressure icon.
 */
extern const Icon airPressureIcon;

/**
 * @brief Air humidity icon.
 */
extern const Icon airHumidityIcon;
