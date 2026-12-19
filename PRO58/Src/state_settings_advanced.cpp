#include "state_settings_advanced.h"

#include "state.h"
#include "buttons.h"
#include "ui.h"
#include "settings_eeprom.h"
#include "receiver.h"
#include "rssi_alarm.h"

using StateMachine::SettingsAdvancedStateHandler;


// A setting steps through a fixed list of values. Diversity values are in
// 0.1 % steps, like EepromSettings.
struct AdvancedOption {
    uint16_t value;
    const char *label;
};

#define OPTION_COUNT(options) (sizeof(options) / sizeof(options[0]))

#ifdef USE_DIVERSITY
static const AdvancedOption marginOptions[] = {
    { 10, "1%" }, { 20, "2%" }, { 30, "3%" }, { 40, "4%" },
    { 60, "6%" }, { 80, "8%" }, { 100, "10%" }, { 150, "15%" }
};

static const AdvancedOption holdOptions[] = {
    { 0, "0ms" }, { 5, "5ms" }, { 10, "10ms" }, { 20, "20ms" },
    { 50, "50ms" }, { 100, "100ms" }
};

static const AdvancedOption fastOptions[] = {
    { 0, "OFF" }, { 100, "10%" }, { 150, "15%" }, { 200, "20%" }, { 300, "30%" }
};

static const AdvancedOption noiseOptions[] = {
    { 0, "OFF" }, { 30, "3%" }, { 50, "5%" }, { 80, "8%" }, { 100, "10%" },
    { 150, "15%" }
};
#endif

#ifdef USE_RSSI_ALARM
static const AdvancedOption alarmOptions[] = {
    { 0, "OFF" }, { 10, "10%" }, { 20, "20%" }, { 30, "30%" }, { 40, "40%" },
    { 50, "50%" }
};
#endif

// Label of value, "?" if it is not in the list.
static const char *optionLabel(const AdvancedOption *options, uint8_t count, uint16_t value) {
    for (uint8_t i = 0; i < count; i++) {
        if (options[i].value == value)
            return options[i].label;
    }
    return "?";
}

// Steps value to the next option (from the last, or a value not in the list,
// to the first) and shows it in item.
static uint16_t nextOption(
    const AdvancedOption *options,
    uint8_t count,
    uint16_t value,
    Ui::SettingsMenuItem *item
) {
    uint8_t next = 0;
    for (uint8_t i = 0; i < count; i++) {
        if (options[i].value == value) {
            next = i + 1 < count ? i + 1 : 0;
            break;
        }
    }

    item->value = options[next].label;
    EepromSettings.markDirty();
    return options[next].value;
}

static const char *onOff(bool value) {
    return value ? "ON" : "OFF";
}


#ifdef USE_DIVERSITY
static void marginHandler(Ui::SettingsMenuItem *item) {
    EepromSettings.divHysteresis = nextOption(marginOptions,
            OPTION_COUNT(marginOptions), EepromSettings.divHysteresis, item);
}

static void holdHandler(Ui::SettingsMenuItem *item) {
    EepromSettings.divHoldTime = nextOption(holdOptions,
            OPTION_COUNT(holdOptions), EepromSettings.divHoldTime, item);
}

static void fastHandler(Ui::SettingsMenuItem *item) {
    EepromSettings.divFastHysteresis = nextOption(fastOptions,
            OPTION_COUNT(fastOptions), EepromSettings.divFastHysteresis, item);
}

static void noiseHandler(Ui::SettingsMenuItem *item) {
    EepromSettings.divNoiseFloor = nextOption(noiseOptions,
            OPTION_COUNT(noiseOptions), EepromSettings.divNoiseFloor, item);
}
#endif

#ifdef DIVERSITY_SYNC_SWITCH
static void syncHandler(Ui::SettingsMenuItem *item) {
    EepromSettings.divSyncSwitch = !EepromSettings.divSyncSwitch;
    EepromSettings.markDirty();
    item->value = onOff(EepromSettings.divSyncSwitch);
}
#endif

#if defined(USE_BUZZER) && defined(USE_DIVERSITY)
static void switchBeepHandler(Ui::SettingsMenuItem *item) {
    EepromSettings.switchBeep = !EepromSettings.switchBeep;
    EepromSettings.markDirty();
    item->value = onOff(EepromSettings.switchBeep);
}
#endif

static void audioHandler(Ui::SettingsMenuItem *item) {
    EepromSettings.audioEnabled = !EepromSettings.audioEnabled;
    EepromSettings.markDirty();
    Receiver::setAudioEnabled(EepromSettings.audioEnabled);
    item->value = onOff(EepromSettings.audioEnabled);
}

#ifdef USE_RSSI_ALARM
static void alarmHandler(Ui::SettingsMenuItem *item) {
    EepromSettings.rssiAlarm = nextOption(alarmOptions,
            OPTION_COUNT(alarmOptions), EepromSettings.rssiAlarm, item);
}
#endif

#ifdef USE_DIVERSITY
static void diagnosticsHandler(Ui::SettingsMenuItem *item) {
    StateMachine::switchState(StateMachine::State::DIAGNOSTICS);
}
#endif

static void defaultsHandler(Ui::SettingsMenuItem *item) {
    if (!EepromSettings.audioEnabled)
        Receiver::setAudioEnabled(true);

    // Animations is set in the main settings menu: keep it.
    const uint8_t animations = EepromSettings.animations;
    EepromSettings.setAdvancedDefaults();
    EepromSettings.animations = animations;
    EepromSettings.markDirty();

    // Enter again to show the new values.
    StateMachine::switchState(StateMachine::State::SETTINGS_ADVANCED);
}

static void exitHandler(Ui::SettingsMenuItem *item) {
    StateMachine::switchState(StateMachine::State::SETTINGS);
}


void SettingsAdvancedStateHandler::onEnter() {
    this->menu.reset();

#ifdef USE_DIVERSITY
    this->menu.addItem("Switch margin", marginHandler, optionLabel(marginOptions,
            OPTION_COUNT(marginOptions), EepromSettings.divHysteresis));
    this->menu.addItem("Switch delay", holdHandler, optionLabel(holdOptions,
            OPTION_COUNT(holdOptions), EepromSettings.divHoldTime));
    this->menu.addItem("Fast switch", fastHandler, optionLabel(fastOptions,
            OPTION_COUNT(fastOptions), EepromSettings.divFastHysteresis));
    this->menu.addItem("Noise floor", noiseHandler, optionLabel(noiseOptions,
            OPTION_COUNT(noiseOptions), EepromSettings.divNoiseFloor));
#endif
#ifdef DIVERSITY_SYNC_SWITCH
    this->menu.addItem("Sync switch", syncHandler, onOff(EepromSettings.divSyncSwitch));
#endif
#if defined(USE_BUZZER) && defined(USE_DIVERSITY)
    this->menu.addItem("Switch beep", switchBeepHandler, onOff(EepromSettings.switchBeep));
#endif

    this->menu.addItem("Audio", audioHandler, onOff(EepromSettings.audioEnabled));

#ifdef USE_RSSI_ALARM
    this->menu.addItem("Low RSSI alarm", alarmHandler, optionLabel(alarmOptions,
            OPTION_COUNT(alarmOptions), EepromSettings.rssiAlarm));
#endif

#ifdef USE_DIVERSITY
    this->menu.addItem("Diagnostics", diagnosticsHandler);
#endif
    this->menu.addItem("Restore defaults", defaultsHandler);
    this->menu.addItem("Exit", exitHandler);
}

void SettingsAdvancedStateHandler::onButtonChange(
    Button button,
    Buttons::PressType pressType
) {
    if (pressType != Buttons::PressType::SHORT)
        return;

    switch (button) {
        case Button::UP:
            this->menu.selectPreviousItem();
            Ui::needUpdate();
            break;

        case Button::DOWN:
            this->menu.selectNextItem();
            Ui::needUpdate();
            break;

        case Button::MODE:
            this->menu.activateItem();
            Ui::needUpdate();
            break;

        default:
            break;
    }
}

void SettingsAdvancedStateHandler::onInitialDraw() {
    this->menu.drawMenu();
    Ui::needDisplay();
}

void SettingsAdvancedStateHandler::onUpdateDraw() {
    this->menu.drawMenu();
    Ui::needDisplay();
}
