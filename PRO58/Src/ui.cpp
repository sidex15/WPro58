
#include "ui.h"
#include "logo.h"
#include "settings_eeprom.h"
#include "OSD.h"
#include "animlogo.h"

extern uint8_t buffer[];

namespace Ui {
    SSD1306 display;
    bool shouldDrawUpdate = false;
    bool shouldDisplay = false;
    bool shouldFullRedraw = false;


    void setup(I2C_HandleTypeDef *i2c_handle) {
        display.begin(i2c_handle, OLED_RESET, SSD1306_SWITCHCAPVCC, 0x78);
        //display.begin(i2c_handle, OLED_RESET, SSD1306_SWITCHCAPVCC, 0x3D);

        display.setTextColor(WHITE);
        display.setTextSize(1);
        display.setTextWrap(false);
        display.setRotation(EepromSettings.screenFlip ? 2 : 0);
        display.clearDisplay();
    }

    void update() {
        if (shouldDisplay) {
        	if(display.display())
        		shouldDisplay = false;
        }
    }

    void drawLogo(){
    	display.drawBitmap(0, 0, logo,
    	SCREEN_WIDTH,
    	SCREEN_HEIGHT,
    	WHITE);
    	display.display();
    }

    void drawBootAnimation(){
        display.clearDisplay();
        for (uint8_t f = 0; f < ANIM_FRAME_COUNT; f++) {
            const uint8_t *p = anim_data + anim_offsets[f];
            const uint8_t *end = anim_data + anim_offsets[f + 1];
            uint16_t i = 0;
            while (p < end) {
                uint8_t b = *p++;
                if (b == 0x00) i += *p++;
                else buffer[i++] ^= b;
            }
            display.display();
            HAL_Delay(ANIM_FRAME_MS);
        }
    }

    void drawGraph(
        const uint8_t data[],
        const uint8_t dataSize,
        const uint8_t dataScale,
        const uint8_t x,
        const uint8_t y,
        const uint8_t w,
        const uint8_t h
    ) {
        #define SCALE_DATAPOINT(p) (p * h / dataScale)
        #define CLAMP_DATAPOINT(p) \
            (p > dataScale) ? dataScale : ((p < 0) ? 0 : p);

        Ui::clearRect(x, y, w - 1, h + 1);

        const uint8_t xScaler = w / (dataSize - 1);
        const uint8_t xScalarMissing = w - (xScaler * (dataSize - 1));

        uint8_t xNext = x;

        for (uint8_t i = 0; i < dataSize - 1; i++) {
            const uint8_t dataPoint = CLAMP_DATAPOINT(data[i]);
            const uint8_t dataPointNext = CLAMP_DATAPOINT(data[i + 1]);

            // Need to invert the heights so it shows the right way on the
            // screen.
            const uint8_t dataPointHeight = h - SCALE_DATAPOINT(dataPoint);
            const uint8_t dataPointNextHeight =
                h - SCALE_DATAPOINT(dataPointNext);

            const uint8_t xEnd = xNext + xScaler
                    + (i == 0 || i == dataSize - 2 ? (xScalarMissing + 1) / 2 : 0);

            Ui::display.drawLine(
                xNext,
                y + dataPointHeight,
                xEnd,
                y + dataPointNextHeight,
                WHITE
            );

            xNext = xEnd;
        }

        #undef SCALE_DATAPOINT
        #undef CLAMP_DATAPOINT
    }


    void drawDashedHLine(
        const int x,
        const int y,
        const int w,
        const int step
    ) {
        for (int i = 0; i <= w; i += step) {
            Ui::display.drawFastHLine(x + i, y, step / 2, WHITE);
        }
    }

    void drawDashedVLine(
        const int x,
        const int y,
        const int h,
        const int step
    ) {
        for (int i = 0; i <= h; i += step) {
            Ui::display.drawFastVLine(x, y + i, step / 2, INVERSE);
        }
    }

    void clear() {
        display.clearDisplay();
    }

    void clearRect(const int x, const int y, const int w, const int h) {
        display.fillRect(x, y, w, h, BLACK);
    }


    void needUpdate() {
        shouldDrawUpdate = true;
    }

    void needDisplay() {
        shouldDisplay = true;
    }

    void needFullRedraw() {
        shouldFullRedraw = true;
    }

    #define ANIM_MIN_STEP 2

    int16_t approach(int16_t current, int16_t target) {
        if (!EepromSettings.animations)
            return target;

        int16_t step = (target - current) / 2;
        if (step > -ANIM_MIN_STEP && step < ANIM_MIN_STEP)
            step = target > current ? ANIM_MIN_STEP : -ANIM_MIN_STEP;

        const int16_t next = current + step;
        // Do not overshoot.
        if ((step > 0 && next > target) || (step < 0 && next < target) || current == target)
            return target;
        return next;
    }
}
