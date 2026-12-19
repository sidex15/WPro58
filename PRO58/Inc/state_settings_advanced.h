#ifndef STATE_SETTINGS_ADVANCED_H
#define STATE_SETTINGS_ADVANCED_H


#include "state.h"
#include "ui_settings_menu.h"

namespace StateMachine {
    // Settings > Advanced: diversity tuning, audio, low RSSI alarm and the
    // diagnostics screen. MODE steps a value through its options.
    class SettingsAdvancedStateHandler : public StateMachine::StateHandler {
        public:
            void onEnter();

            void onInitialDraw();
            void onUpdateDraw();

            void onButtonChange(Button button, Buttons::PressType pressType);

        private:
            Ui::SettingsMenuHelper menu;
    };
}

#endif
