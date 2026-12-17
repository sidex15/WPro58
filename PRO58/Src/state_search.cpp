#include "state_search.h"

#include "settings.h"
#include "settings_internal.h"
#include "settings_eeprom.h"
#include "timer.h"
#include "receiver.h"
#include "channels.h"
#include "buttons.h"
#include "ui.h"
#include "OSD.h"
#ifdef USE_BUZZER
#include "beeper.h"
#endif

#include <string.h>

using StateMachine::SearchStateHandler;


const unsigned char autoIcon[] = {
    0x00, 0x00, 0x1E, 0x00, 0x3F, 0x00, 0x73, 0x80, 0x61, 0x98, 0x7F, 0x84, 0x7F, 0x82, 0x61, 0x82,
    0x61, 0x80, 0x61, 0x80, 0x61, 0xA2, 0x08, 0x36, 0x08, 0x2A, 0x04, 0x22, 0x03, 0x22, 0x00, 0x00
};

const unsigned char manualIcon[] = {
    0x00, 0x00, 0x60, 0xC0, 0x71, 0xC0, 0x7B, 0xC0, 0x7F, 0xD8, 0x7F, 0xC4, 0x6E, 0xC2, 0x64, 0xC2,
    0x60, 0xC0, 0x60, 0xC0, 0x60, 0xC0, 0x08, 0x0C, 0x08, 0x12, 0x04, 0x1E, 0x03, 0x12, 0x00, 0x00
};

static const unsigned char* menuModeIcon(void* state) {
    SearchStateHandler* search = static_cast<SearchStateHandler*>(state);
    return search->manual ? manualIcon : autoIcon;
}

static void menuModeHandler(void* state) {
    SearchStateHandler* search = static_cast<SearchStateHandler*>(state);
    search->manual = !search->manual;

    EepromSettings.searchManual = search->manual;
    EepromSettings.markDirty();
}

static Timer channelSeekTimer = Timer(200);


void SearchStateHandler::onEnter() {
    menu.addItem(menuModeIcon, menuModeHandler);

    this->manual = EepromSettings.searchManual;
	this->orderedChanelIndex = EepromSettings.startChannel;
#ifdef USE_OSD	
	OSD::enableLCD(false);
	OSD::setSyncMode(OSD::syncModes::external);
#endif
	Receiver::setChannel(orderedChanelIndex);
}

void SearchStateHandler::onExit(){
#ifdef USE_OSD
    OSD::clear();
#endif    
}

void SearchStateHandler::onUpdate() {
    if (!manual) {
        onUpdateAuto();
    }

    Ui::needUpdate();
}

// RSSI of the receiver(s) the diversity mode allows.
static uint8_t seekRssi() {
#ifdef USE_DIVERSITY
	switch (EepromSettings.diversityMode) {
		case Receiver::DiversityMode::FORCE_A:
			return Receiver::rssiA;
		case Receiver::DiversityMode::FORCE_B:
			return Receiver::rssiB;
		default:
			return Receiver::rssiA > Receiver::rssiB ? Receiver::rssiA : Receiver::rssiB;
	}
#else
	return Receiver::rssiA;
#endif
}

static inline uint16_t frequencyAt(uint8_t position) {
	return Channels::getFrequency(Channels::getOrderedIndex(position));
}

// Position (in frequency order) measured at a step of the scan. The scan
// visits every channel once, starting next to scanStart in the scan
// direction and ending on scanStart itself.
uint8_t SearchStateHandler::scanPosition(uint8_t step) {
	int16_t position = scanStart + (step + 1) * static_cast<int8_t>(direction);
	position %= CHANNELS_SIZE;
	if (position < 0)
		position += CHANNELS_SIZE;
	return position;
}

void SearchStateHandler::startScan(ScanDirection scanDirection) {
	// Pressing again during a scan restarts it from the same channel.
	if (!scanning)
		scanStart = Channels::getOrderedIndexFromIndex(orderedChanelIndex);

	direction = scanDirection;
	scanCount = 0;
	scanning = true;
	tuneScanStep();
}

void SearchStateHandler::tuneScanStep() {
	orderedChanelIndex = Channels::getOrderedIndex(scanPosition(scanCount));
	Receiver::setChannel(orderedChanelIndex);
#ifdef USE_OSD
	OSD::setSyncMode(OSD::syncModes::automatic, 10, OSD::syncModes::external);
#endif
}

void SearchStateHandler::onUpdateAuto() {
	if (!scanning || !Receiver::isRssiStable())
		return;

	sweepRssi[scanPosition(scanCount)] = seekRssi();
	scanCount++;

	if (scanCount < CHANNELS_SIZE)
		tuneScanStep();
	else
		finishScan();
}

// A peak has the highest RSSI within RSSI_SEEK_PEAK_WINDOW MHz on both sides.
// A VTX also shows on channels a few MHz away; this keeps only the channel it
// is really on. Of equal values, the lowest frequency wins.
bool SearchStateHandler::isPeak(uint8_t position, uint8_t threshold) {
	uint8_t value = sweepRssi[position];
	if (value < threshold)
		return false;

	uint16_t frequency = frequencyAt(position);

	for (int16_t p = position - 1; p >= 0; p--) {
		if (frequency - frequencyAt(p) > RSSI_SEEK_PEAK_WINDOW)
			break;
		if (sweepRssi[p] >= value)
			return false;
	}

	for (int16_t p = position + 1; p < CHANNELS_SIZE; p++) {
		if (frequencyAt(p) - frequency > RSSI_SEEK_PEAK_WINDOW)
			break;
		if (sweepRssi[p] > value)
			return false;
	}

	return true;
}

void SearchStateHandler::finishScan() {
	scanning = false;

	// Noise floor: the median RSSI, as most channels carry no video.
	uint8_t sorted[CHANNELS_SIZE];
	memcpy(sorted, sweepRssi, CHANNELS_SIZE);
	for (uint8_t i = 1; i < CHANNELS_SIZE; i++) {
		uint8_t value = sorted[i];
		int8_t j = i - 1;
		for (; j >= 0 && sorted[j] > value; j--)
			sorted[j + 1] = sorted[j];
		sorted[j + 1] = value;
	}
	uint8_t threshold = sorted[CHANNELS_SIZE / 2] + RSSI_SEEK_MARGIN;
	if (threshold > RSSI_SEEK_TRESHOLD)
		threshold = RSSI_SEEK_TRESHOLD;

	// The first peak in the scan direction, skipping the VTX the scan started
	// on (the start channel may be a few MHz off it). With no other peak, the
	// start VTX is kept but on the channel of its peak.
	uint16_t startFrequency = frequencyAt(scanStart);
	int16_t found = -1;
	int16_t sameVtx = -1;
	for (uint8_t step = 0; step < CHANNELS_SIZE; step++) {
		uint8_t position = scanPosition(step);
		if (!isPeak(position, threshold))
			continue;

		int16_t distance = frequencyAt(position) - startFrequency;
		if (distance <= RSSI_SEEK_PEAK_WINDOW && distance >= -RSSI_SEEK_PEAK_WINDOW) {
			if (sameVtx < 0)
				sameVtx = position;
			continue;
		}

		found = position;
		break;
	}

	if (found < 0)
		found = sameVtx;

	if (found < 0) {
		// Nothing found: go back where the scan started.
		orderedChanelIndex = Channels::getOrderedIndex(scanStart);
		Receiver::setChannel(orderedChanelIndex);
#ifdef USE_BUZZER
		Beeper::beepLow(200);
#endif
		return;
	}

	orderedChanelIndex = Channels::getOrderedIndex(found);
	this->setAndSaveChannel();
}

void SearchStateHandler::onButtonChange(
    Button button,
    Buttons::PressType pressType
) {
    if (this->menu.handleButtons(button, pressType))
        return;

    if (!this->manual) {
        if (pressType != Buttons::PressType::SHORT)
        {
            return;
        }

        if(button == Button::MODE){
			if(scanning){
				orderedChanelIndex = EepromSettings.startChannel;
				Receiver::setChannel(orderedChanelIndex);
				scanning = false;
			}
        } else if (button == Button::UP || button == Button::DOWN) {
			startScan(button == Button::UP ? ScanDirection::UP : ScanDirection::DOWN);
        }
    } else {
        if (
            pressType != Buttons::PressType::SHORT &&
            pressType != Buttons::PressType::HOLDING
        ) {
            return;
        }

        if(!channelSeekTimer.hasTicked() && pressType == Buttons::PressType::HOLDING){
        	return;
        }

		if (button == Button::UP) {
			orderedChanelIndex += 1;
#ifdef USE_OSD
			OSD::setSyncMode(OSD::syncModes::automatic, 10, OSD::syncModes::external);
#endif
		} else if (button == Button::DOWN) {
			orderedChanelIndex -= 1;
#ifdef USE_OSD
			OSD::setSyncMode(OSD::syncModes::automatic, 10, OSD::syncModes::external);
#endif
		}

		if (orderedChanelIndex == 255)
			orderedChanelIndex = CHANNELS_SIZE - 1;
		else if (orderedChanelIndex >= CHANNELS_SIZE)
			orderedChanelIndex = 0;

		this->setAndSaveChannel();

		channelSeekTimer.reset();
    }
}

void SearchStateHandler::setAndSaveChannel() {
    Receiver::setChannel(orderedChanelIndex, true);
}

void SearchStateHandler::onFSPinsChange(uint8_t state){
	uint8_t bandOffset = Receiver::activeChannel - (Receiver::activeChannel % 8);
	orderedChanelIndex = bandOffset + state;
	this->setAndSaveChannel();
}
