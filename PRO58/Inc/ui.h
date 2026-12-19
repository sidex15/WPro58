#ifndef UI_H
#define UI_H

#include <Adafruit_GFX_AS.h>
#include "SSD1306_STM32.h"
#include "animlogo.h"

#define OLED_RESET -1

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define SCREEN_WIDTH_MID ((SCREEN_WIDTH / 2) - 1)
#define SCREEN_HEIGHT_MID ((SCREEN_HEIGHT / 2) - 1)

#define CHAR_WIDTH 5
#define CHAR_HEIGHT 7

namespace Ui {
    extern SSD1306 display;
    extern bool shouldDrawUpdate;
    extern bool shouldDisplay;
    extern bool shouldFullRedraw;

    void setup(I2C_HandleTypeDef *i2c_handle);
    void update();

    void drawBootAnimation();
    void drawLogo();

    void drawGraph(
        const uint8_t data[],
        const uint8_t dataSize,
        const uint8_t dataScale,
        const uint8_t x,
        const uint8_t y,
        const uint8_t w,
        const uint8_t h
    );

    void drawDashedHLine(const int x, const int y, const int w, const int step);
    void drawDashedVLine(const int x, const int y, const int w, const int step);

    void clear();
    void clearRect(const int x, const int y, const int w, const int h);

    void needUpdate();
    void needDisplay();
    void needFullRedraw();

    // Animations (Settings > Animations). Moves an animated position one
    // frame closer to target: half the way, at least 2 pixels, so it eases
    // out in a few frames. Returns target at once when animations are off.
    // A draw function that is not at its target yet calls needUpdate() to
    // get the next frame.
    int16_t approach(int16_t current, int16_t target);
}

#endif // file_defined


