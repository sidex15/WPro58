#ifndef STATE_FINDER_H
#define STATE_FINDER_H


#include "state.h"

namespace StateMachine {
    // Menu > Finder: helps to find a lost model on the current channel. Shows
    // the RSSI large, with the peak since the last reset, and beeps faster and
    // higher the stronger the signal (see settings.h). Turn around slowly and
    // walk where the peak is. UP resets the peak, DOWN mutes, MODE goes back.
    class FinderStateHandler : public StateMachine::StateHandler {
        public:
            void onUpdate();

            void onInitialDraw();
            void onUpdateDraw();

            void onButtonChange(Button button, Buttons::PressType pressType);

        private:
            uint8_t rssi = 0;
            uint8_t peak = 0;
            bool muted = false;
            uint32_t lastBeep = 0;
    };
}

#endif
