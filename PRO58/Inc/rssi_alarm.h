#ifndef RSSI_ALARM_H
#define RSSI_ALARM_H


// The alarm needs a buzzer or an OSD to show itself.
#if defined(USE_BUZZER) || defined(USE_OSD)
    #define USE_RSSI_ALARM
#endif

#ifdef USE_RSSI_ALARM
// Low RSSI alarm: beeps and shows "LOW RSSI" on the OSD when the RSSI of the
// current channel falls below EepromSettings.rssiAlarm (percent, 0 = off).
// Watches the search, favourites and screensaver screens. See settings.h.
namespace RssiAlarm {
    // Call once per main loop, after StateMachine::update().
    void update();
}
#endif


#endif
