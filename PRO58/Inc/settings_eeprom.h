#ifndef EEPROM_SETTINGS_H
#define EEPROM_SETTINGS_H


#include <stdint.h>

#include "stm32f1xx_hal.h"
#include "settings.h"
#include "settings_internal.h"
#include "receiver.h"
#include "OSD.h"

// Marks the advanced settings block as saved, see EepromSettings::extMagic.
// 0xA1: up to rssiAlarm. 0xA2: adds switchBeep and animations.
#define EEPROM_EXT_MAGIC_V1 0xA1
#define EEPROM_EXT_MAGIC 0xA2

// Values of EepromSettings::screensaverEnabled.
#define SCREENSAVER_OFF 0
#define SCREENSAVER_ON 1
#define SCREENSAVER_DARK 2      // display switched off


struct EepromSettings {
    uint32_t magic;
    uint8_t startChannel;

    uint8_t beepEnabled;

    uint8_t screensaverEnabled;

    //false normal, true upside-down
    uint8_t screenFlip;

    //true - FatShark, false - button
    uint8_t FSPinsMode;

    uint8_t searchManual;

    uint16_t rssiAMin;
    uint16_t rssiAMax;

    #ifdef USE_DIVERSITY
        Receiver::DiversityMode diversityMode;
        uint16_t rssiBMin;
        uint16_t rssiBMax;
    #endif

    #ifdef USE_VOLTAGE_MONITORING
        uint8_t vbatScale;
        uint8_t vbatWarning;
        uint8_t vbatCritical;
    #endif

    uint8_t callsign[CALLSIGN_LEN];

    uint8_t favouriteChannels[8];

#ifdef USE_OSD
    uint8_t OSDEnabled;
    uint8_t OSDShowRssi;
    uint8_t OSDShowChannel;
    uint8_t OSDShowFrequency;
    OSD::videoModes OSDDefaultMode;
    uint8_t OSDFirstLine;
    uint8_t OSDFirstCol;
#endif

    // Advanced settings. Added after the fields above, so settings saved by
    // older firmware stay valid: extMagic tells whether this part was saved
    // too, else it gets defaults. Add new fields at the end and change
    // EEPROM_EXT_MAGIC.
    uint8_t extMagic;
    uint8_t divHoldTime;            // ms
    uint16_t divHysteresis;         // 0.1 % steps
    uint16_t divFastHysteresis;     // 0.1 % steps, 0 = off
    uint16_t divNoiseFloor;         // 0.1 % steps, 0 = off
    uint8_t divSyncSwitch;          // switch at VSYNC (OSD hardware)
    uint8_t audioEnabled;
    uint8_t rssiAlarm;              // percent, 0 = off
    uint8_t switchBeep;             // beep on each diversity switch
    uint8_t animations;             // menu and OSD animations

    void update();

    void load();
    void save();
    void markDirty();
#ifdef USE_EXTERNAL_EEPROM
    void init(I2C_HandleTypeDef *i2c_handle);
#else
    void init();
#endif
    // Resets all values to defaults and saves them.
    void initDefaults();
    // Resets all values to defaults without saving.
    void setDefaults();
    // Resets the advanced settings to defaults without saving.
    void setAdvancedDefaults();
    void setV2Defaults();
    // Replaces out-of-range values loaded from EEPROM with defaults.
    void validate();
    void getCallSign(char *sign);
    void setCallSign(char *sign);
    uint8_t cmpCallSign(char *sign);

};

const struct {
    uint32_t magic = EEPROM_MAGIC;
    uint8_t startChannel = 0;

    uint8_t beepEnabled = true;

    uint8_t screensaverEnabled = true;

    //fale normal, true upside-down
    uint8_t screenFlip = false;

    //true - FatShark, false - button
#ifdef FS_PINS_AS_BUTTONS
	uint8_t FSPinsMode = false;
#else
    uint8_t FSPinsMode = true;
#endif

    uint8_t searchManual = false;

    uint16_t rssiAMin = RSSI_MIN_VAL;
    uint16_t rssiAMax = RSSI_MAX_VAL;

    #ifdef USE_DIVERSITY
        Receiver::DiversityMode diversityMode = Receiver::DiversityMode::AUTO;
        uint16_t rssiBMin = RSSI_MIN_VAL;
        uint16_t rssiBMax = RSSI_MAX_VAL;
    #endif

    #ifdef USE_VOLTAGE_MONITORING
        uint8_t vbatScale = VBAT_SCALE;
        uint8_t vbatWarning = WARNING_VOLTAGE;
        uint8_t vbatCritical = CRITICAL_VOLTAGE;
    #endif
    const uint8_t callsign[CALLSIGN_LEN] = {0};

    const uint8_t favouriteChannels[8] = { 32, 33, 34, 35, 36, 37, 38, 39 }; //RaceBand ones ;)

#ifdef USE_OSD
    uint8_t OSDEnabled = true;
    uint8_t OSDShowRssi = true;
    uint8_t OSDShowChannel = true;
    uint8_t OSDShowFrequency = true;
    OSD::videoModes OSDDefaultMode = OSD::videoModes::PAL;
    uint8_t OSDFirstLine = FIRST_LINE_MIN+15;
    uint8_t OSDFirstCol = FIRST_COL_MIN+3;
#endif

} EepromDefaults;


extern EepromSettings EepromSettings;


#endif
