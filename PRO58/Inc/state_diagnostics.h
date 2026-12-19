#ifndef STATE_DIAGNOSTICS_H
#define STATE_DIAGNOSTICS_H


#include "state.h"
#include "receiver.h"

namespace StateMachine {
    // Settings > Advanced > Diagnostics: raw and calibrated RSSI of both
    // receivers, how much of the time each one is used and how often diversity
    // switches. Useful to compare antennas and to tune the advanced settings.
    // UP resets the counters, MODE goes back.
    class DiagnosticsStateHandler : public StateMachine::StateHandler {
        public:
            void onEnter();
            void onUpdate();

            void onInitialDraw();
            void onUpdateDraw();

            void onButtonChange(Button button, Buttons::PressType pressType);

        private:
            #ifdef USE_DIVERSITY
                Receiver::DiversityStats start;     // at enter or reset
                Receiver::DiversityStats second;    // at the last full second
                uint16_t switchesLastSecond = 0;
            #endif
            uint32_t secondTick = 0;
            uint32_t drawTick = 0;

            void resetCounters();
    };
}

#endif
