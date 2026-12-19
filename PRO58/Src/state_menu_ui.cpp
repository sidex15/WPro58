#include "state.h"
#include "state_menu.h"
#include "ui.h"
#include "ui_menu.h"
#include <cstring>
//#include "pstr_helper.h"


#define TRIANGLE_SIZE 4
#define TRIANGLE_MARGIN 2

#define GRAPHIC_SIZE 32
#define GRAPHIC_X SCREEN_WIDTH_MID - (GRAPHIC_SIZE / 2)
#define GRAPHIC_Y 7

#define TEXT_Y SCREEN_HEIGHT - (CHAR_HEIGHT + 2) * 2

static void drawTriangles();
//static void drawMenuEntry();


void StateMachine::MenuStateHandler::onInitialDraw() {
    this->onUpdateDraw();
}

void StateMachine::MenuStateHandler::onUpdateDraw() {
    this->slideX = Ui::approach(this->slideX, 0);

    Ui::clear();

    // While sliding, the previous item leaves on the other side.
    if (this->slideX != 0 && this->previousItem != nullptr) {
        drawMenuEntry(this->previousItem,
                this->slideX > 0 ? this->slideX - SCREEN_WIDTH : this->slideX + SCREEN_WIDTH);
    }
    drawMenuEntry(this->menu.getCurrentItem(), this->slideX);
    drawTriangles();

    Ui::needDisplay();
    if (this->slideX != 0)
        Ui::needUpdate();
}


// Draws item with its icon and text moved x pixels to the right.
void StateMachine::MenuStateHandler::drawMenuEntry(const Ui::MenuItem *item, int16_t x) {
    const uint8_t charLen = strlen((item->text));

    Ui::display.setTextSize(2);
    Ui::display.setTextColor(WHITE);
    Ui::display.setCursor(
        x + SCREEN_WIDTH_MID - (charLen * ((CHAR_WIDTH + 1) * 2)) / 2,
        TEXT_Y
    );
    Ui::display.print((item->text));

    if (item->icon) {
        Ui::display.drawBitmap(
            x + GRAPHIC_X,
            GRAPHIC_Y,
            item->icon,
            GRAPHIC_SIZE,
            GRAPHIC_SIZE,
            WHITE
        );
    }
}

static void drawTriangles() {
    Ui::display.fillTriangle(
        SCREEN_WIDTH - 1 - (TRIANGLE_SIZE),
        SCREEN_HEIGHT_MID + TRIANGLE_MARGIN,

        SCREEN_WIDTH - 1 - (TRIANGLE_SIZE / 2),
        SCREEN_HEIGHT_MID + TRIANGLE_MARGIN + (TRIANGLE_SIZE),

        SCREEN_WIDTH - 1,
        SCREEN_HEIGHT_MID + TRIANGLE_MARGIN,

        WHITE
    );

    Ui::display.fillTriangle(
        SCREEN_WIDTH - 1 - (TRIANGLE_SIZE),
        SCREEN_HEIGHT_MID - TRIANGLE_MARGIN,

        SCREEN_WIDTH - 1 - (TRIANGLE_SIZE / 2),
        SCREEN_HEIGHT_MID - TRIANGLE_MARGIN - (TRIANGLE_SIZE),

        SCREEN_WIDTH - 1,
        SCREEN_HEIGHT_MID - TRIANGLE_MARGIN,

        WHITE
    );
}
