#ifndef STATE_MENU_H
#define STATE_MENU_H


#include "state.h"
#include "ui_menu.h"


namespace StateMachine {
    class MenuStateHandler : public StateMachine::StateHandler {
        public:
            void onEnter();

            void onInitialDraw();
            void onUpdateDraw();

            void onButtonChange(Button button, Buttons::PressType pressType);

        private:
            void drawMenuEntry(const Ui::MenuItem *item, int16_t x);
            Ui::MenuHelper menu;

            // Slide animation between items: the current item is drawn
            // slideX pixels off its place, the previous one next to it.
            int16_t slideX = 0;
            const Ui::MenuItem *previousItem = nullptr;
    };
}


#endif
