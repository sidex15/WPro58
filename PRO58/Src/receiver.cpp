#include "settings.h"

#include "settings_eeprom.h"
#include "receiver.h"
#include "receiver_spi.h"
#include "channels.h"

#include "timer.h"

static_assert(RSSI_OVERSAMPLE == 16, "The sum of RSSI_OVERSAMPLE samples is used as raw value * 16");

// ADC samples of both RSSI inputs, interleaved (A, B, A, B, ...). The DMA fills
// it in circles; each half holds one block of RSSI_OVERSAMPLE samples per
// receiver, processed while the DMA fills the other half.
#define ADC_CHANNELS 2
#define ADC_BLOCK_LEN (RSSI_OVERSAMPLE * ADC_CHANNELS)
static volatile uint16_t adcBuffer[2 * ADC_BLOCK_LEN];

#ifdef DIVERSITY_SYNC_SWITCH
    // VSYNC counts as present if one came within this time (ms). Two fields
    // are about 33 ms (NTSC) to 40 ms (PAL).
    #define VSYNC_PRESENT_TIME 50
    #define NO_RECEIVER 0xFF
#endif

// RX5808 power down register (0x0A): a set bit powers a block down. This value
// powers down the audio demodulators and keeps video working. With audio on,
// all bits are cleared, which only ever powers blocks up.
#define POWER_DOWN_AUDIO_OFF 0b00010000110111110011
#define POWER_DOWN_AUDIO_ON  0

namespace Receiver {
    volatile ReceiverId activeReceiver = ReceiverId::A;
    uint8_t activeChannel = 0;

    uint8_t rssiA = 0;
    uint16_t rssiARaw = 0;
    uint8_t rssiALast[RECEIVER_LAST_DATA_SIZE] = { 0 };
    #ifdef USE_DIVERSITY
        uint8_t rssiB = 0;
        uint16_t rssiBRaw = 0;
        uint8_t rssiBLast[RECEIVER_LAST_DATA_SIZE] = { 0 };
    #endif

    // --- Shared with the ADC interrupt ---------------------------------------

    // Tick of the last channel change. RSSI is not valid before MIN_TUNE_TIME
    // has passed since then.
    static volatile uint32_t tuneTick = 0;

    // Smoothed RSSI as raw ADC value * 16, and in 0.1 % of the calibrated range.
    static volatile int32_t filteredA = 0;
    static volatile uint16_t levelA = 0;
    #ifdef USE_DIVERSITY
        static volatile int32_t filteredB = 0;
        static volatile uint16_t levelB = 0;
    #endif

    #ifdef DIVERSITY_SYNC_SWITCH
        static volatile uint32_t lastVsyncTick = 0;
        static volatile uint8_t pendingReceiver = NO_RECEIVER;
        static volatile uint32_t pendingSince = 0;
    #endif

    #ifdef USE_DIVERSITY
        static volatile DiversityStats stats = { 0, 0, 0 };
    #endif

    // --- Main loop only -------------------------------------------------------

    static bool rssiStable = false;
    static Timer rssiLogTimer = Timer(RECEIVER_LAST_DELAY);


    static void setActiveReceiver(ReceiverId receiver);
    static void processBlock(const volatile uint16_t *block);


    void setChannel(uint8_t channel, bool store)
    {
        if (channel >= CHANNELS_SIZE)
            channel = 0;

        ReceiverSpi::setSynthRegisterB(Channels::getSynthRegisterB(channel));

        tuneTick = HAL_GetTick();
        rssiStable = false;
        activeChannel = channel;
        if (store){
            EepromSettings.startChannel = channel;
            EepromSettings.markDirty();
        }
    }

    void setBandChannel(uint8_t inChannel, bool store)
    {
        uint8_t bandOffset = activeChannel - (activeChannel % 8);
        uint8_t orderedChanelIndex = bandOffset + inChannel;
        setChannel(orderedChanelIndex, store);
    }

    // Called from the ADC and VSYNC interrupts, and from setup().
    static void setActiveReceiver(ReceiverId receiver) {
    	bool swState = receiver == ReceiverId::A;
    	bool ledAState = receiver != ReceiverId::A;
    	bool ledBState = true;
    	#ifdef USE_DIVERSITY
    	    ledBState = receiver != ReceiverId::B;
    	#endif

#ifdef HB5808 //HB5808 has inverted logic in video switch and leds.
    	swState = !swState;
    	ledAState = !ledAState;
    	ledBState = !ledBState;
#endif

#ifdef OSD58 //OSD58 has inverted logic in video switch and leds.
        swState = !swState;
        ledAState = !ledAState;
        ledBState = !ledBState;
#endif

		HAL_GPIO_WritePin(RECEIVER_SW_GPIO_Port, RECEIVER_SW_Pin, swState ? GPIO_PIN_SET : GPIO_PIN_RESET);
		HAL_GPIO_WritePin(LED_A_GPIO_Port,LED_A_Pin, ledAState ? GPIO_PIN_SET : GPIO_PIN_RESET);
		HAL_GPIO_WritePin(LED_B_GPIO_Port,LED_B_Pin, ledBState ? GPIO_PIN_SET : GPIO_PIN_RESET);

        #ifdef USE_DIVERSITY
            if (receiver != activeReceiver)
                stats.switches++;
        #endif
        activeReceiver = receiver;
    }

    bool isRssiStable() {
        return rssiStable;
    }

    uint8_t bestRssi() {
        #ifdef USE_DIVERSITY
            switch (EepromSettings.diversityMode) {
                case DiversityMode::FORCE_A:
                    return rssiA;
                case DiversityMode::FORCE_B:
                    return rssiB;
                default:
                    return rssiA > rssiB ? rssiA : rssiB;
            }
        #else
            return rssiA;
        #endif
    }

    void setAudioEnabled(bool enabled) {
        ReceiverSpi::setPowerDownRegister(enabled ? POWER_DOWN_AUDIO_ON : POWER_DOWN_AUDIO_OFF);
    }

    // Copies the RSSI computed by the interrupt for the UI and the states.
    // While the receivers tune, the last settled values are kept.
    void update() {
        // Check before copying: values copied after this point were measured
        // after the receivers settled.
        rssiStable = (HAL_GetTick() - tuneTick) >= MIN_TUNE_TIME;
        if (!rssiStable)
            return;

        rssiARaw = (filteredA + 8) >> 4;
        rssiA = levelA / 10;
        #ifdef USE_DIVERSITY
            rssiBRaw = (filteredB + 8) >> 4;
            rssiB = levelB / 10;
        #endif

        if (rssiLogTimer.hasTicked()) {
            for (uint8_t i = 0; i < RECEIVER_LAST_DATA_SIZE - 1; i++) {
                rssiALast[i] = rssiALast[i + 1];
                #ifdef USE_DIVERSITY
                    rssiBLast[i] = rssiBLast[i + 1];
                #endif
            }

            rssiALast[RECEIVER_LAST_DATA_SIZE - 1] = rssiA;
            #ifdef USE_DIVERSITY
                rssiBLast[RECEIVER_LAST_DATA_SIZE - 1] = rssiB;
            #endif

            rssiLogTimer.reset();
        }
    }

#ifdef USE_DIVERSITY
    void setDiversityMode(DiversityMode mode) {
        // The ADC interrupt applies it within one block.
        EepromSettings.diversityMode = mode;
    }

    void getDiversityStats(DiversityStats &copy) {
        __disable_irq();
        copy.blocksOnA = stats.blocksOnA;
        copy.blocksOnB = stats.blocksOnB;
        copy.switches = stats.switches;
        __enable_irq();
    }

#ifdef DIVERSITY_SYNC_SWITCH
    bool hasVsync() {
        return HAL_GetTick() - lastVsyncTick < VSYNC_PRESENT_TIME;
    }

    void onVsync() {
        lastVsyncTick = HAL_GetTick();

        uint8_t target = pendingReceiver;
        if (target != NO_RECEIVER) {
            pendingReceiver = NO_RECEIVER;
            if (target != static_cast<uint8_t>(activeReceiver))
                setActiveReceiver(static_cast<ReceiverId>(target));
        }
    }
#endif

    static void cancelSwitch() {
        #ifdef DIVERSITY_SYNC_SWITCH
            pendingReceiver = NO_RECEIVER;
        #endif
    }

    // Switches now, or at the next VSYNC when video sync is present.
    static void requestSwitch(ReceiverId target, uint32_t now) {
        #ifdef DIVERSITY_SYNC_SWITCH
            if (EepromSettings.divSyncSwitch && now - lastVsyncTick < VSYNC_PRESENT_TIME) {
                if (pendingReceiver != static_cast<uint8_t>(target)) {
                    pendingSince = now;
                    pendingReceiver = static_cast<uint8_t>(target);
                    return;
                }
                if (now - pendingSince < DIVERSITY_VSYNC_TIMEOUT)
                    return;
                // No VSYNC came in time: switch anyway.
            }
            // Switching now: a switch still waiting for VSYNC is not needed.
            pendingReceiver = NO_RECEIVER;
        #else
            (void) now;
        #endif
        setActiveReceiver(target);
    }

    static void updateDiversity(uint32_t now) {
        static bool holding = false;
        static uint32_t holdStart = 0;

        switch (EepromSettings.diversityMode) {
            case DiversityMode::FORCE_A:
                holding = false;
                cancelSwitch();
                if (activeReceiver != ReceiverId::A)
                    setActiveReceiver(ReceiverId::A);
                return;

            case DiversityMode::FORCE_B:
                holding = false;
                cancelSwitch();
                if (activeReceiver != ReceiverId::B)
                    setActiveReceiver(ReceiverId::B);
                return;

            default:
                break;
        }

        // RSSI is garbage while the receivers tune: keep the current one.
        if (now - tuneTick < MIN_TUNE_TIME) {
            holding = false;
            cancelSwitch();
            return;
        }

        ReceiverId active = activeReceiver;
        ReceiverId other = active == ReceiverId::A ? ReceiverId::B : ReceiverId::A;
        int16_t activeLevel = active == ReceiverId::A ? levelA : levelB;
        int16_t otherLevel = active == ReceiverId::A ? levelB : levelA;
        int16_t margin = otherLevel - activeLevel;

        // Tuning values from the advanced settings, see settings.h.
        const int16_t noiseFloor = EepromSettings.divNoiseFloor;
        const int16_t fastMargin = EepromSettings.divFastHysteresis;  // 0 = off
        const int16_t switchMargin = EepromSettings.divHysteresis;
        const uint8_t holdTime = EepromSettings.divHoldTime;

        // Both receivers see only noise: switching would not help.
        if (activeLevel < noiseFloor && otherLevel < noiseFloor) {
            holding = false;
            cancelSwitch();
            return;
        }

        // The active receiver is fading fast: switch at once.
        if (fastMargin && margin >= fastMargin) {
            holding = false;
            cancelSwitch();
            setActiveReceiver(other);
            return;
        }

        if (margin < switchMargin) {
            holding = false;
            cancelSwitch();
            return;
        }

        // The other receiver is better: switch once it stayed better long enough.
        if (!holding) {
            holding = true;
            holdStart = now;
        }
        if (now - holdStart >= holdTime) {
            requestSwitch(other, now);
        }
    }
#endif

    // Smoothed raw value (* 16) to 0.1 % steps of the calibrated range.
    static uint16_t toLevel(int32_t filtered, uint16_t min, uint16_t max) {
        if (max <= min)
            return 0;

        int32_t value = filtered - ((int32_t) min << 4);
        if (value <= 0)
            return 0;

        uint32_t level = (uint32_t) value * 1000 / ((uint32_t) (max - min) << 4);
        return level > 1000 ? 1000 : level;
    }

    // Runs in the ADC DMA interrupt for each block of samples.
    static void processBlock(const volatile uint16_t *block) {
        static bool filterStarted = false;

        // Sum of 16 samples = average raw value * 16.
        int32_t sumA = 0;
        #ifdef USE_DIVERSITY
            int32_t sumB = 0;
        #endif
        for (uint8_t i = 0; i < ADC_BLOCK_LEN; i += ADC_CHANNELS) {
            sumA += block[i];
            #ifdef USE_DIVERSITY
                sumB += block[i + 1];
            #endif
        }

        if (!filterStarted) {
            filteredA = sumA;
            #ifdef USE_DIVERSITY
                filteredB = sumB;
            #endif
            filterStarted = true;
        } else {
            filteredA = filteredA + ((sumA - filteredA) >> RSSI_FILTER_SHIFT);
            #ifdef USE_DIVERSITY
                filteredB = filteredB + ((sumB - filteredB) >> RSSI_FILTER_SHIFT);
            #endif
        }

        levelA = toLevel(filteredA, EepromSettings.rssiAMin, EepromSettings.rssiAMax);
        #ifdef USE_DIVERSITY
            levelB = toLevel(filteredB, EepromSettings.rssiBMin, EepromSettings.rssiBMax);
            updateDiversity(HAL_GetTick());

            if (activeReceiver == ReceiverId::A)
                stats.blocksOnA++;
            else
                stats.blocksOnB++;
        #endif
    }

    void setup(ADC_HandleTypeDef *adc_handle) {
        #ifdef USE_DIVERSITY
            setActiveReceiver(EepromSettings.diversityMode == DiversityMode::FORCE_B ?
                    ReceiverId::B : ReceiverId::A);
        #else
            setActiveReceiver(ReceiverId::A);
        #endif

        // The receivers power up with audio on, so the register is only
        // written when audio is off.
        if (!EepromSettings.audioEnabled)
            setAudioEnabled(false);

        tuneTick = HAL_GetTick();

        // Self-calibration removes the ADC offset error; it must run before
        // conversions start.
        HAL_ADCEx_Calibration_Start(adc_handle);
        HAL_ADC_Start_DMA(adc_handle, (uint32_t*) adcBuffer, 2 * ADC_BLOCK_LEN);
    }
}

// HAL callbacks of the ADC DMA: first half, then second half of adcBuffer done.
extern "C" void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc) {
    (void) hadc;
    Receiver::processBlock(&adcBuffer[0]);
}

extern "C" void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
    (void) hadc;
    Receiver::processBlock(&adcBuffer[ADC_BLOCK_LEN]);
}
