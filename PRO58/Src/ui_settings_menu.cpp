#include "ui.h"
#include "ui_settings_menu.h"
#include <cstring>

#define ITEM_HEIGHT 8
#define TRIANGLE_SIZE 4
#define TRIANGLE_MARGIN 2

void Ui::SettingsMenuHelper::reset() {
    this->activeItems = 0;
    this->selectedItem = 0;
    this->menuOffset = 0;
    this->barY = 0;
    this->scrollY = 0;
}

void Ui::SettingsMenuHelper::addItem(
    const char* text,
    const Ui::SettingsMenuHandler handler,
	const char* value
) {
	if(this->activeItems < SETTINGS_MENU_ITEMS_MAX){
		this->menuItems[this->activeItems].text = text;
		this->menuItems[this->activeItems].handler = handler;
		this->menuItems[this->activeItems].value = value;
		this->activeItems++;
	}
}

void Ui::SettingsMenuHelper::selectNextItem() {
    if (++this->selectedItem >= this->activeItems)
        this->selectedItem = this->activeItems - 1;

    if(this->selectedItem - this->menuOffset > MAX_ITEMS_PER_SCREEN - 1){
		++menuOffset;
	}
}

void Ui::SettingsMenuHelper::selectPreviousItem() {
    if (--this->selectedItem > this->activeItems)
        this->selectedItem = 0;

    if(this->selectedItem - this->menuOffset < 0){
		--menuOffset;
	}
}

uint8_t Ui::SettingsMenuHelper::getSelectedItemIndex(){
	return this->selectedItem;
}

// Set directly (not by the user): no animation.
void Ui::SettingsMenuHelper::setSelectedItemIndex(uint8_t index){
	this->selectedItem = index;
	this->barY = index * ITEM_HEIGHT;
}


uint8_t Ui::SettingsMenuHelper::getMenuOffset(){
	return this->menuOffset;
}

void Ui::SettingsMenuHelper::setMenuOffset(uint8_t offset){
	this->menuOffset = offset;
	this->scrollY = offset * ITEM_HEIGHT;
}

uint8_t Ui::SettingsMenuHelper::getItemCount(){
	return this->activeItems;
}


void Ui::SettingsMenuHelper::activateItem() {
	SettingsMenuItem *item = &this->menuItems[this->selectedItem];
    item->handler(item);
}


Ui::SettingsMenuItem* Ui::SettingsMenuHelper::getItem(uint8_t index) {
	if(index < 0 || index >= SETTINGS_MENU_ITEMS_MAX){
		return nullptr;
	}
    return &this->menuItems[index];
}

void Ui::SettingsMenuHelper::drawMenu() {
    // The highlight bar slides to the selected item and the list scrolls
    // smoothly; without animations both jump.
    this->barY = Ui::approach(this->barY, this->selectedItem * ITEM_HEIGHT);
    this->scrollY = Ui::approach(this->scrollY, this->menuOffset * ITEM_HEIGHT);

    Ui::clear();
    Ui::display.setTextSize(1);
    Ui::display.setTextColor(WHITE);

    // Items at least partly on screen; menus can be shorter than a screen.
    const uint8_t first = this->scrollY / ITEM_HEIGHT;
    for (uint8_t index = first;
            index < this->activeItems && index <= first + MAX_ITEMS_PER_SCREEN;
            ++index) {
        const Ui::SettingsMenuItem* item = &this->menuItems[index];
        const int16_t y = index * ITEM_HEIGHT - this->scrollY + ((ITEM_HEIGHT - CHAR_HEIGHT) / 2);

        Ui::display.setCursor(2, y);
        Ui::display.print(item->text);

        if(item->value != nullptr){
            Ui::display.setCursor(SCREEN_WIDTH - (CHAR_WIDTH * strlen(item->value)) - 10, y);
            Ui::display.print(item->value);
        }
    }

    // Inverts what it covers: text under the bar turns black, also while
    // the bar is between two items.
    Ui::display.fillRect(0, this->barY - this->scrollY, SCREEN_WIDTH - 6, ITEM_HEIGHT, INVERSE);

    drawTriangles();

    if (this->barY != this->selectedItem * ITEM_HEIGHT
            || this->scrollY != this->menuOffset * ITEM_HEIGHT)
        Ui::needUpdate();
}

void Ui::SettingsMenuHelper::drawTriangles() {
    if(this->getSelectedItemIndex() < this->getItemCount()-1){
        Ui::display.fillTriangle(
            SCREEN_WIDTH - 1 - (TRIANGLE_SIZE),
            SCREEN_HEIGHT_MID + TRIANGLE_MARGIN,

            SCREEN_WIDTH - 1 - (TRIANGLE_SIZE / 2),
            SCREEN_HEIGHT_MID + TRIANGLE_MARGIN + (TRIANGLE_SIZE),

            SCREEN_WIDTH - 1,
            SCREEN_HEIGHT_MID + TRIANGLE_MARGIN,

            WHITE
        );
    }

    if(this->getSelectedItemIndex() > 0){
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
}
