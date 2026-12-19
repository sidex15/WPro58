#include "rssi_alarm.h"

#ifdef USE_RSSI_ALARM

#include "settings.h"
#include "settings_eeprom.h"
#include "receiver.h"
#include "buttons.h"
#include "state.h"
#include "stm32f1xx_hal.h"
#ifdef USE_BUZZER
    #include "beeper.h"
#endif
#ifdef USE_OSD
    #include "OSD.h"

    // Bottom row of the OSD, centred.
    #define ALARM_OSD_X 5
    #define ALARM_OSD_Y 5
    #define ALARM_BLINK_TIME 300    // ms on, ms off
#endif

namespace RssiAlarm {
    enum class AlarmState : uint8_t {
        DISARMED,   // no good signal seen on this channel yet
        ARMED,      // watching
        SOUNDING,
        SILENCED    // by a button, until the signal is good again
    };

    static AlarmState state = AlarmState::DISARMED;
    static uint8_t channel = 0xFF;
    static uint32_t lowSince = 0;
    static uint32_t soundingSince = 0;
    static uint32_t lastBeep = 0;
    #ifdef USE_OSD
        static bool shown = false;      // the warning is on the OSD
    #endif

    static bool isWatchedState() {
        switch (StateMachine::currentState) {
            case StateMachine::State::SEARCH:
            case StateMachine::State::FAVOURITES:
            case StateMachine::State::SCREENSAVER:
                return true;

            default:
                return false;
        }
    }

    // Printed again on every call while lit, in case the OSD was cleared.
    // With animations on, the text blinks.
    static void show(bool visible) {
        #ifdef USE_OSD
            const bool lit = visible
                    && (!EepromSettings.animations || (HAL_GetTick() / ALARM_BLINK_TIME) % 2 == 0);
            if (lit)
                OSD::print(ALARM_OSD_X, ALARM_OSD_Y, "LOW RSSI");
            else if (shown)
                OSD::print(ALARM_OSD_X, ALARM_OSD_Y, "        ");
            shown = lit;
        #else
            (void) visible;
        #endif
    }

    void update() {
        const uint8_t threshold = EepromSettings.rssiAlarm;
        const uint32_t now = HAL_GetTick();

        // Off, another screen, or the receivers are tuning to a new channel.
        if (threshold == 0
                || !isWatchedState()
                || !Receiver::isRssiStable()
                || Receiver::activeChannel != channel
        ) {
            channel = Receiver::activeChannel;
            state = AlarmState::DISARMED;
            show(false);
            return;
        }

        const uint8_t rssi = Receiver::bestRssi();
        const bool low = rssi < threshold;
        const bool good = rssi >= threshold + RSSI_ALARM_ARM_MARGIN;

        switch (state) {
            case AlarmState::DISARMED:
                if (good) {
                    state = AlarmState::ARMED;
                    lowSince = now;
                }
                break;

            case AlarmState::ARMED:
                if (!low) {
                    lowSince = now;
                } else if (now - lowSince >= RSSI_ALARM_DELAY) {
                    state = AlarmState::SOUNDING;
                    soundingSince = now;
                    lastBeep = now - RSSI_ALARM_BEEP_PERIOD;
                }
                break;

            case AlarmState::SOUNDING:
                if (!low) {
                    state = AlarmState::ARMED;
                    lowSince = now;
                } else if ((int32_t) (Buttons::lastChangeTime - soundingSince) > 0) {
                    state = AlarmState::SILENCED;
                }
                #ifdef USE_BUZZER
                else if (now - lastBeep >= RSSI_ALARM_BEEP_PERIOD) {
                    lastBeep = now;
                    Beeper::beepFreq(RSSI_ALARM_BEEP_TIME, RSSI_ALARM_BEEP_FREQ);
                }
                #endif
                break;

            case AlarmState::SILENCED:
                if (good) {
                    state = AlarmState::ARMED;
                    lowSince = now;
                }
                break;
        }

        // The OSD warning stays while the signal is low, also when silenced.
        show(low && (state == AlarmState::SOUNDING || state == AlarmState::SILENCED));
    }
}

#endif
