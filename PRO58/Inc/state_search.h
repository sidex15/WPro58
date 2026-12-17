#ifndef STATE_SEARCH_H
#define STATE_SEARCH_H


#include "state_graph_base_ui.h"
#include "ui_state_menu.h"
#include "channels.h"


namespace StateMachine {
    class SearchStateHandler : public StateMachine::BaseGraphUiStateHandler {
        private:
            enum class ScanDirection : int8_t {
                UP = 1,
                DOWN = -1
            };

            bool scanning = false;
            ScanDirection direction = ScanDirection::UP;

            // Auto search: position (in frequency order) of the channel the
            // scan started from, channels measured so far, and their RSSI by
            // position in frequency order.
            uint8_t scanStart = 0;
            uint8_t scanCount = 0;
            uint8_t sweepRssi[CHANNELS_SIZE] = { 0 };

            Ui::StateMenuHelper menu = Ui::StateMenuHelper(this);

            void onUpdateAuto();
            void startScan(ScanDirection scanDirection);
            void tuneScanStep();
            uint8_t scanPosition(uint8_t step);
            bool isPeak(uint8_t position, uint8_t threshold);
            void finishScan();

            void drawScanBar();
            void drawMenu();

            void setAndSaveChannel();

        public:
            bool manual = false;
            // Channel index (in band order, as used by Receiver::setChannel).
            uint8_t orderedChanelIndex = 0;

            void onEnter();
            void onUpdate();
            void onExit();

            void onButtonChange(Button button, Buttons::PressType pressType);
            void onFSPinsChange(uint8_t state);
    };
}


#endif
