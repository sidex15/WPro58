#include "state_diagnostics.h"

#include "state.h"
#include "buttons.h"
#include "ui.h"
#include "channels.h"
#include "settings_eeprom.h"

using StateMachine::DiagnosticsStateHandler;

#define DRAW_PERIOD 200
#define CHAR_ADVANCE (CHAR_WIDTH + 1)

// Column right edges of the receiver table.
#define COL_RAW 48
#define COL_RSSI 84
#define COL_USED 122

#define ROW_TITLE 0
#define ROW_HEADER 11
#define ROW_A 21
#define ROW_B 31
#define ROW_SWITCHES 43
#define ROW_STATUS 55


static uint8_t digitCount(uint32_t value) {
    uint8_t count = 1;
    while (value >= 10) {
        value /= 10;
        count++;
    }
    return count;
}

// Prints value and suffix so they end at x.
static void printRight(int16_t x, int16_t y, uint32_t value, const char *suffix = "") {
    uint8_t length = digitCount(value);
    for (const char *c = suffix; *c; c++)
        length++;

    Ui::display.setCursor(x - length * CHAR_ADVANCE, y);
    Ui::display.print(value);
    Ui::display.print(suffix);
}

static void printTextRight(int16_t x, int16_t y, const char *text) {
    uint8_t length = 0;
    for (const char *c = text; *c; c++)
        length++;

    Ui::display.setCursor(x - length * CHAR_ADVANCE, y);
    Ui::display.print(text);
}

// part of total in percent, without 64-bit maths.
static uint8_t percentOf(uint32_t part, uint32_t total) {
    while (total > 0xFFFFFFFFUL / 100) {
        part >>= 1;
        total >>= 1;
    }
    return total ? part * 100 / total : 0;
}


void DiagnosticsStateHandler::onEnter() {
    this->resetCounters();
}

void DiagnosticsStateHandler::resetCounters() {
    #ifdef USE_DIVERSITY
        Receiver::getDiversityStats(this->start);
        this->second = this->start;
        this->switchesLastSecond = 0;
    #endif
    this->secondTick = HAL_GetTick();
}

void DiagnosticsStateHandler::onUpdate() {
    const uint32_t now = HAL_GetTick();

    #ifdef USE_DIVERSITY
        if (now - this->secondTick >= 1000) {
            Receiver::DiversityStats stats;
            Receiver::getDiversityStats(stats);
            this->switchesLastSecond = stats.switches - this->second.switches;
            this->second = stats;
            this->secondTick += 1000;
        }
    #endif

    if (now - this->drawTick >= DRAW_PERIOD) {
        this->drawTick = now;
        Ui::needUpdate();
    }
}

void DiagnosticsStateHandler::onButtonChange(
    Button button,
    Buttons::PressType pressType
) {
    if (pressType != Buttons::PressType::SHORT)
        return;

    switch (button) {
        case Button::UP:
            this->resetCounters();
            Ui::needUpdate();
            break;

        case Button::MODE:
            StateMachine::switchState(StateMachine::State::SETTINGS_ADVANCED);
            break;

        default:
            break;
    }
}

void DiagnosticsStateHandler::onInitialDraw() {
    this->onUpdateDraw();
}

void DiagnosticsStateHandler::onUpdateDraw() {
    Ui::clear();
    Ui::display.setTextSize(1);
    Ui::display.setTextColor(WHITE);

    // Title and channel.
    Ui::display.setCursor(0, ROW_TITLE);
    Ui::display.print("DIAGNOSTICS");
    printRight(SCREEN_WIDTH, ROW_TITLE, Channels::getFrequency(Receiver::activeChannel));
    printTextRight(SCREEN_WIDTH - 5 * CHAR_ADVANCE, ROW_TITLE,
            Channels::getName(Receiver::activeChannel));
    Ui::display.drawFastHLine(0, ROW_HEADER - 2, SCREEN_WIDTH, WHITE);

    // Receiver table.
    printTextRight(COL_RAW, ROW_HEADER, "RAW");
    printTextRight(COL_RSSI, ROW_HEADER, "RSSI");
    printTextRight(COL_USED, ROW_HEADER, "USED");

    const bool activeA = Receiver::activeReceiver == Receiver::ReceiverId::A;

    Ui::display.setCursor(0, ROW_A);
    Ui::display.print(activeA ? ">A" : " A");
    printRight(COL_RAW, ROW_A, Receiver::rssiARaw);
    printRight(COL_RSSI, ROW_A, Receiver::rssiA, "%");

    #ifdef USE_DIVERSITY
        Receiver::DiversityStats stats;
        Receiver::getDiversityStats(stats);
        const uint32_t onA = stats.blocksOnA - this->start.blocksOnA;
        const uint32_t onB = stats.blocksOnB - this->start.blocksOnB;

        printRight(COL_USED, ROW_A, percentOf(onA, onA + onB), "%");

        Ui::display.setCursor(0, ROW_B);
        Ui::display.print(activeA ? " B" : ">B");
        printRight(COL_RAW, ROW_B, Receiver::rssiBRaw);
        printRight(COL_RSSI, ROW_B, Receiver::rssiB, "%");
        printRight(COL_USED, ROW_B, percentOf(onB, onA + onB), "%");

        // Switching.
        Ui::display.setCursor(0, ROW_SWITCHES);
        Ui::display.print("Switch/s");
        printRight(72, ROW_SWITCHES, this->switchesLastSecond);
        Ui::display.setCursor(80, ROW_SWITCHES);
        Ui::display.print("all");
        printRight(SCREEN_WIDTH, ROW_SWITCHES, stats.switches - this->start.switches);

        // Status.
        Ui::display.setCursor(0, ROW_STATUS);
        switch (EepromSettings.diversityMode) {
            case Receiver::DiversityMode::FORCE_A:
                Ui::display.print("FORCE A");
                break;
            case Receiver::DiversityMode::FORCE_B:
                Ui::display.print("FORCE B");
                break;
            default:
                Ui::display.print("AUTO");
                break;
        }
    #endif

    #ifdef DIVERSITY_SYNC_SWITCH
        printTextRight(SCREEN_WIDTH, ROW_STATUS, Receiver::hasVsync() ? "VSYNC OK" : "NO VSYNC");
    #endif

    Ui::needDisplay();
}
