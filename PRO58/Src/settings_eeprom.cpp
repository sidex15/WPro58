#include <string.h>

#include "settings.h"
#include "settings_internal.h"
#include "settings_eeprom.h"
#include "channels.h"

#ifdef USE_EXTERNAL_EEPROM
#include "Eeprom24C01_02.h"
#include "eeprom_external.h"
static_assert(sizeof(EepromSettings) <= E2END + 1, "Settings do not fit in the EEPROM");
#else
#include "eeprom_emulated.h"
//This is needed to determine how much variable 16-bit elements are stored to flash.
//This is used for example in page data copy. It must be equal to 16-bit EepromSettings struct size wchich is written to flash.
uint16_t DataStructSize = (sizeof(EepromSettings) % 2 == 0) ? sizeof(EepromSettings)/2 : sizeof(EepromSettings)/2 + 1;
#endif

#include "timer.h"

#include <inttypes.h>

static Timer saveTimer = Timer(EEPROM_SAVE_TIME);
static bool isDirty = false;

struct EepromSettings EepromSettings;

#ifdef USE_EXTERNAL_EEPROM
Eeprom24C01_02 eep(0x50);

void EepromSettings::init(I2C_HandleTypeDef *i2c_handle) {
	eep.initialize(i2c_handle);
}
#else
void EepromSettings::init() {
	EE_Init();
}
#endif

void EepromSettings::update() {
	if (isDirty) {
		if (saveTimer.hasTicked()) {
			isDirty = false;
			saveTimer.reset();
			this->save();
		}
	}
}

void EepromSettings::load() {
#ifdef USE_EXTERNAL_EEPROM
	if (!eep.read(0, (uint8_t*) this, sizeof(*this))) {
		// The EEPROM does not answer: run on defaults but do not overwrite
		// what it holds, it may answer again after the next power up.
		this->setDefaults();
		return;
	}
#else
	EEPROM.get(0, *this);
#endif
	if (this->magic != EEPROM_MAGIC)
		this->initDefaults();
	else
		this->validate();
}

void EepromSettings::save() {
#ifdef USE_EXTERNAL_EEPROM
	eep.update(0, (const uint8_t*) this, sizeof(*this));
#else
	EEPROM.put(0, *this);
#endif
}

void EepromSettings::markDirty() {
	isDirty = true;
	saveTimer.reset();
}

void EepromSettings::initDefaults() {
	this->setDefaults();
	this->save();
}

void EepromSettings::setDefaults() {
	magic = EEPROM_MAGIC;
	startChannel = 0;
	beepEnabled = true;
	screensaverEnabled = true;
    screenFlip = false;

    //true - FatShark, false - button
#ifdef FS_PINS_AS_BUTTONS
    FSPinsMode = false;
#else
    FSPinsMode = true;
#endif
	searchManual = false;
	rssiAMin = RSSI_MIN_VAL;
	rssiAMax = RSSI_MAX_VAL;

#ifdef USE_DIVERSITY
	diversityMode = Receiver::DiversityMode::AUTO;
	rssiBMin = RSSI_MIN_VAL;
	rssiBMax = RSSI_MAX_VAL;
#endif

#ifdef USE_VOLTAGE_MONITORING
	vbatScale = VBAT_SCALE;
	vbatWarning = WARNING_VOLTAGE;
	vbatCritical = CRITICAL_VOLTAGE;
#endif


#ifdef USE_OSD
    OSDEnabled = true;
    OSDShowRssi = true;
    OSDShowChannel = true;
    OSDShowFrequency = true;
    OSDDefaultMode = OSD::videoModes::PAL;
    OSDFirstLine = FIRST_LINE_MIN+15;
    OSDFirstCol = FIRST_COL_MIN+3;
#endif

	char sign[CALLSIGN_LEN + 1] = CALLSIGN_DEF;
	memcpy(callsign, sign, CALLSIGN_LEN);

	memcpy(favouriteChannels, EepromDefaults.favouriteChannels, 8);

	setAdvancedDefaults();
}

void EepromSettings::setAdvancedDefaults() {
	extMagic = EEPROM_EXT_MAGIC;
#ifdef USE_DIVERSITY
	divHysteresis = DIVERSITY_HYSTERESIS;
	divHoldTime = DIVERSITY_HYSTERESIS_PERIOD;
	divFastHysteresis = DIVERSITY_FAST_HYSTERESIS;
	divNoiseFloor = DIVERSITY_NOISE_FLOOR;
#else
	divHysteresis = 0;
	divHoldTime = 0;
	divFastHysteresis = 0;
	divNoiseFloor = 0;
#endif
	divSyncSwitch = true;
	audioEnabled = true;
	rssiAlarm = 0;
	setV2Defaults();
}

// Fields added with EEPROM_EXT_MAGIC 0xA2.
void EepromSettings::setV2Defaults() {
	switchBeep = false;
	animations = true;
}

static inline uint8_t toBool(uint8_t value) {
	return value ? 1 : 0;
}

static bool isRssiRangeValid(uint16_t min, uint16_t max) {
	return min < max && max <= RSSI_ADC_MAX;
}

void EepromSettings::validate() {
	if (startChannel >= CHANNELS_SIZE)
		startChannel = EepromDefaults.startChannel;

	beepEnabled = toBool(beepEnabled);
	if (screensaverEnabled > SCREENSAVER_DARK)
		screensaverEnabled = SCREENSAVER_ON;
	screenFlip = toBool(screenFlip);
	FSPinsMode = toBool(FSPinsMode);
	searchManual = toBool(searchManual);

	if (!isRssiRangeValid(rssiAMin, rssiAMax)) {
		rssiAMin = RSSI_MIN_VAL;
		rssiAMax = RSSI_MAX_VAL;
	}

#ifdef USE_DIVERSITY
	if (diversityMode != Receiver::DiversityMode::AUTO
			&& diversityMode != Receiver::DiversityMode::FORCE_A
			&& diversityMode != Receiver::DiversityMode::FORCE_B)
		diversityMode = Receiver::DiversityMode::AUTO;

	if (!isRssiRangeValid(rssiBMin, rssiBMax)) {
		rssiBMin = RSSI_MIN_VAL;
		rssiBMax = RSSI_MAX_VAL;
	}
#endif

	for (uint8_t i = 0; i < CALLSIGN_LEN; i++) {
		if (callsign[i] != 0 && (callsign[i] < ' ' || callsign[i] > '~'))
			callsign[i] = ' ';
	}

	for (uint8_t i = 0; i < 8; i++) {
		if (favouriteChannels[i] >= CHANNELS_SIZE)
			favouriteChannels[i] = EepromDefaults.favouriteChannels[i];
	}

#ifdef USE_OSD
	OSDEnabled = toBool(OSDEnabled);
	OSDShowRssi = toBool(OSDShowRssi);
	OSDShowChannel = toBool(OSDShowChannel);
	OSDShowFrequency = toBool(OSDShowFrequency);
	if (OSDDefaultMode != OSD::videoModes::PAL && OSDDefaultMode != OSD::videoModes::NTSC)
		OSDDefaultMode = EepromDefaults.OSDDefaultMode;
	if (OSDFirstLine < FIRST_LINE_MIN || OSDFirstLine > FIRST_LINE_MAX)
		OSDFirstLine = EepromDefaults.OSDFirstLine;
	if (OSDFirstCol > FIRST_COL_MAX)
		OSDFirstCol = EepromDefaults.OSDFirstCol;
#endif

	if (extMagic == EEPROM_EXT_MAGIC_V1) {
		// Saved before switchBeep and animations existed: keep the rest.
		extMagic = EEPROM_EXT_MAGIC;
		setV2Defaults();
	} else if (extMagic != EEPROM_EXT_MAGIC) {
		// Saved by firmware without the advanced settings.
		setAdvancedDefaults();
		return;
	}

#ifdef USE_DIVERSITY
	if (divHysteresis < 10 || divHysteresis > 300)
		divHysteresis = DIVERSITY_HYSTERESIS;
	if (divHoldTime > 200)
		divHoldTime = DIVERSITY_HYSTERESIS_PERIOD;
	if (divFastHysteresis > 1000)
		divFastHysteresis = DIVERSITY_FAST_HYSTERESIS;
	if (divNoiseFloor > 500)
		divNoiseFloor = DIVERSITY_NOISE_FLOOR;
#endif
	divSyncSwitch = toBool(divSyncSwitch);
	audioEnabled = toBool(audioEnabled);
	if (rssiAlarm > 90)
		rssiAlarm = 0;
	switchBeep = toBool(switchBeep);
	animations = toBool(animations);
}

// sign must hold at least CALLSIGN_LEN + 1 chars.
void EepromSettings::getCallSign(char *sign) {
	memcpy(sign, callsign, CALLSIGN_LEN);
	sign[CALLSIGN_LEN] = 0;
}

void EepromSettings::setCallSign(char *sign) {
	memcpy(callsign, sign, CALLSIGN_LEN);
}

uint8_t EepromSettings::cmpCallSign(char *sign) {
	return strncmp(sign, (char*) callsign, CALLSIGN_LEN);
}

