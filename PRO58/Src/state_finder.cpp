#include "state_finder.h"

#include "settings.h"
#include "state.h"
#include "buttons.h"
#include "ui.h"
#include "receiver.h"
#include "channels.h"
#ifdef USE_BUZZER
    #include "beeper.h"
#endif

using StateMachine::FinderStateHandler;

#define CHAR_ADVANCE (CHAR_WIDTH + 1)

#define BIG_TEXT_SIZE 4
#define BIG_Y 11

#define BAR_X 10
#define BAR_W (SCREEN_WIDTH - BAR_X)
#define BAR_H 7
#define BAR_A_Y 46
#define BAR_B_Y 56


static uint8_t digitCount(uint8_t value) {
    return value >= 100 ? 3 : (value >= 10 ? 2 : 1);
}

static void drawBar(const char *label, int16_t y, uint8_t percent) {
    Ui::display.setCursor(0, y);
    Ui::display.print(label);
    Ui::display.drawRect(BAR_X, y, BAR_W, BAR_H, WHITE);
    Ui::display.fillRect(BAR_X, y, BAR_W * percent / 100, BAR_H, WHITE);
}


void FinderStateHandler::onUpdate() {
    if (!Receiver::isRssiStable())
        return;

    this->rssi = Receiver::bestRssi();
    if (this->rssi > this->peak)
        this->peak = this->rssi;

    #ifdef USE_BUZZER
        if (!this->muted) {
            const uint32_t now = HAL_GetTick();
            const uint16_t period = FINDER_SLOW_PERIOD
                    - (uint32_t) (FINDER_SLOW_PERIOD - FINDER_FAST_PERIOD) * this->rssi / 100;

            if (now - this->lastBeep >= period) {
                this->lastBeep = now;
                Beeper::beepFreq(FINDER_BEEP_TIME, FINDER_LOW_FREQ
                        + (uint32_t) (FINDER_HIGH_FREQ - FINDER_LOW_FREQ) * this->rssi / 100);
            }
        }
    #endif

    Ui::needUpdate();
}

void FinderStateHandler::onButtonChange(
    Button button,
    Buttons::PressType pressType
) {
    if (pressType != Buttons::PressType::SHORT)
        return;

    switch (button) {
        case Button::UP:
            this->peak = this->rssi;
            break;

        case Button::DOWN:
            this->muted = !this->muted;
            break;

        case Button::MODE:
            StateMachine::switchState(StateMachine::State::MENU);
            return;

        default:
            return;
    }
    Ui::needUpdate();
}

void FinderStateHandler::onInitialDraw() {
    this->onUpdateDraw();
}

void FinderStateHandler::onUpdateDraw() {
    Ui::clear();
    Ui::display.setTextColor(WHITE);
    Ui::display.setTextSize(1);

    // Channel, and the peak on the right.
    Ui::display.setCursor(0, 0);
    Ui::display.print(Channels::getName(Receiver::activeChannel));
    Ui::display.print(' ');
    Ui::display.print(Channels::getFrequency(Receiver::activeChannel));

    Ui::display.setCursor(SCREEN_WIDTH - (6 + digitCount(this->peak)) * CHAR_ADVANCE, 0);
    Ui::display.print("PEAK ");
    Ui::display.print(this->peak);
    Ui::display.print('%');

    // Between channel and peak: they take at most 7 and 9 characters.
    if (this->muted) {
        Ui::display.setCursor(8 * CHAR_ADVANCE, 0);
        Ui::display.print("MUTE");
    }

    // RSSI, large.
    Ui::display.setTextSize(BIG_TEXT_SIZE);
    Ui::display.setCursor(
        (SCREEN_WIDTH - (digitCount(this->rssi) + 1) * CHAR_ADVANCE * BIG_TEXT_SIZE) / 2,
        BIG_Y);
    Ui::display.print(this->rssi);
    Ui::display.print('%');
    Ui::display.setTextSize(1);

    // Both receivers, with the peak marked.
    #ifdef USE_DIVERSITY
        drawBar("A", BAR_A_Y, Receiver::rssiA);
        drawBar("B", BAR_B_Y, Receiver::rssiB);
        const int16_t markHeight = BAR_B_Y + BAR_H - BAR_A_Y + 2;
    #else
        drawBar("A", BAR_A_Y, Receiver::rssiA);
        const int16_t markHeight = BAR_H + 2;
    #endif
    const int16_t peakX = BAR_X + BAR_W * this->peak / 100 - 1;
    Ui::display.drawFastVLine(peakX < BAR_X ? BAR_X : peakX, BAR_A_Y - 1, markHeight,
            INVERSE);

    Ui::needDisplay();
}
