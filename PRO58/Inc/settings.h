#ifndef SETTINGS_H
#define SETTINGS_H


// === Diversity ===============================================================

#ifdef USE_DIVERSITY
    // Diversity runs in the ADC interrupt, about every 0.7 ms. RSSI values
    // used below are in 0.1 % steps (0..1000) of the calibrated range.

    // RSSI strength should be greater than the value below over the other
    // receiver before we switch. This prevents flicker when RSSI values are
    // close.
    #define DIVERSITY_HYSTERESIS 40 // 4.0 %

    // How long (ms) the RSSI strength has to have a greater difference than the
    // above before switching.
    #define DIVERSITY_HYSTERESIS_PERIOD 10

    // When the other receiver is better by this much, the active one is
    // fading fast: switch at once, without waiting for the period above.
    #define DIVERSITY_FAST_HYSTERESIS 150 // 15.0 %

    // When both receivers are below this, they only see noise: switching
    // would add glitches without improving the picture.
    #define DIVERSITY_NOISE_FLOOR 50 // 5.0 %

    // Hardware with a sync separator (OSD) delays a normal switch to the next
    // vertical sync, so the switch happens outside the visible picture. If no
    // VSYNC comes within this time (ms), the switch is done anyway.
    #define DIVERSITY_VSYNC_TIMEOUT 25
#endif

// === RSSI ====================================================================

// RSSI default raw range.
#define RSSI_MIN_VAL 500
#define RSSI_MAX_VAL 1600

// Highest raw ADC value (12 bits).
#define RSSI_ADC_MAX 4095

// Smallest raw range accepted from an RSSI calibration.
#define RSSI_CAL_MIN_SPAN 200

// ADC samples averaged per receiver for one RSSI block. Must be 16: the sum
// of 16 samples is used as raw value * 16.
#define RSSI_OVERSAMPLE 16

// Smoothing of RSSI blocks: value += (block - value) / 2^RSSI_FILTER_SHIFT.
// 2 gives a time constant of about 2.5 ms.
#define RSSI_FILTER_SHIFT 2

// 75% threshold, when channel is printed in spectrum.
#define RSSI_SEEK_FOUND 75

// Auto search sweeps all channels, then picks the next channel (in the search
// direction) whose RSSI is a peak: the highest within RSSI_SEEK_PEAK_WINDOW MHz
// on both sides. A peak must reach RSSI_SEEK_TRESHOLD (percent), or be at
// least RSSI_SEEK_MARGIN above the noise floor (the median of all channels),
// whichever is lower, so weak far away VTXs are found too.
#define RSSI_SEEK_TRESHOLD 80
#define RSSI_SEEK_MARGIN 20
#define RSSI_SEEK_PEAK_WINDOW 20

// Scan loops for setup run.
#define RSSI_SETUP_RUN 3

// === Misc ====================================================================

// Key debounce delay in milliseconds.
// Good values are in the range of 100-200ms.
// Shorter values will make it more reactive, but may lead to double trigger.
#define BUTTON_DEBOUNCE_DELAY 80

#define SCREENSAVER_TIMEOUT 30 // Seconds to wait before entering screensaver
#define SCREENSAVER_DISPLAY_CYCLE 3 // Seconds between switching logo/channel

// Time needed to hold mode to get to menu
#define BUTTON_WAIT_FOR_MENU 1000

// rx5808 module need >20ms to tune.
// 25 ms will do a 40 channel scan in 1 second.
#define MIN_TUNE_TIME 40

#define CALLSIGN_LEN 10
#define CALLSIGN_DEF "WPro58"

#endif // file_defined

