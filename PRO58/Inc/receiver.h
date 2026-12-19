#ifndef RECEIVER_H
#define RECEIVER_H


#include <stdint.h>
#include "settings.h"
#include "stm32f1xx_hal.h"

#define RECEIVER_LAST_DELAY 50
#define RECEIVER_LAST_DATA_SIZE 24

// With a sync separator (OSD hardware), normal diversity switches wait for the
// vertical sync so they happen outside the visible picture.
#if defined(USE_DIVERSITY) && defined(USE_OSD) && defined(OSD_VSYNC_PIN)
    #define DIVERSITY_SYNC_SWITCH
#endif


// RSSI is sampled by the ADC through DMA. The DMA interrupt averages
// RSSI_OVERSAMPLE samples per receiver into one block (about every 0.7 ms),
// smooths the blocks and makes the diversity decision, so switching does not
// depend on how busy the main loop is.
namespace Receiver {
    enum class ReceiverId : uint8_t {
        A
        #ifdef USE_DIVERSITY
            ,
            B
        #endif
    };

    #ifdef USE_DIVERSITY
        enum class DiversityMode : uint8_t {
            AUTO,
            FORCE_A,
            FORCE_B
        };
    #endif


    // Changed by the diversity interrupt.
    extern volatile ReceiverId activeReceiver;
    extern uint8_t activeChannel;

    // Values below are copied from the interrupt by update(), once per main
    // loop: percent of the calibrated range, and filtered raw ADC value.
    extern uint8_t rssiA;
    extern uint16_t rssiARaw;
    extern uint8_t rssiALast[RECEIVER_LAST_DATA_SIZE];
    #ifdef USE_DIVERSITY
        extern uint8_t rssiB;
        extern uint16_t rssiBRaw;
        extern uint8_t rssiBLast[RECEIVER_LAST_DATA_SIZE];
    #endif

    void setChannel(uint8_t channel, bool store = false);
    void setBandChannel(uint8_t channel, bool store = false);
    #ifdef USE_DIVERSITY
        void setDiversityMode(DiversityMode mode);

        // Counters for the diagnostics screen, kept by the ADC interrupt.
        struct DiversityStats {
            uint32_t blocksOnA;     // RSSI blocks (about 0.7 ms each) on A
            uint32_t blocksOnB;     // and on B
            uint32_t switches;      // receiver switches
        };
        void getDiversityStats(DiversityStats &stats);
    #endif

    #ifdef DIVERSITY_SYNC_SWITCH
        // True if a VSYNC came in the last VSYNC_PRESENT_TIME ms.
        bool hasVsync();
    #endif

    // Powers the audio parts of both receivers up or down.
    void setAudioEnabled(bool enabled);

    // True when the RSSI values copied by the last update() were measured
    // after the receivers settled on the current channel.
    bool isRssiStable();

    // RSSI used for search and alarms: the better receiver in AUTO diversity
    // mode, else the forced one.
    uint8_t bestRssi();

    void setup(ADC_HandleTypeDef *adc_handle);
    void update();

    #ifdef DIVERSITY_SYNC_SWITCH
        // Called from the VSYNC interrupt.
        void onVsync();
    #endif
}


#endif
