#ifndef STATE_SETTINGS_RSSI_H
#define STATE_SETTINGS_RSSI_H


#include "state.h"


namespace StateMachine {
    class SettingsRssiStateHandler : public StateMachine::StateHandler {
        private:
            enum class InternalState : uint8_t {
                WAIT_FOR_LOW,
                SCANNING_LOW,
                WAIT_FOR_HIGH,
                SCANNING_HIGH,
                DONE
            };


            InternalState internalState = InternalState::WAIT_FOR_LOW;
            uint8_t currentSweep = 0;

            // Calibration before entering, restored unless the new one is saved.
            uint16_t oldAMin, oldAMax, oldBMin, oldBMax;
            bool saved = false;
            bool resultOk = false;

            bool isResultOk();

        public:
            void onEnter();
            void onExit();
            void onUpdate();

            void onInitialDraw();
            void onUpdateDraw();

            void onButtonChange(Button button, Buttons::PressType pressType);
    };
}


#endif
