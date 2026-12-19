# WPro58 for Eachine PRO58 and Quanum HB5808 modules.
STM32 MCU based diversity module firmware.

This firmware uses some code from [Shea Ivey's rx5808-pro](https://github.com/sheaivey/rx5808-pro-diversity) 

If you like this work and you're buying Eachine PRO58 please use this link:
[Eachine PRO58](https://www.banggood.com/Eachine-PRO58-RX-Diversity-40CH-5_8G-OLED-SCAN-VRX-FPV-Receiver-for-FatShark-Goggles-p-1160357.html?p=CL07182964413201511Q)
(It's a reflink)

### What's new

Changes since the OSD58 Rev.B firmware. All settings are explained in the [settings guide](docs/SETTINGS.md).

The .bin files in the `release` folder are older and do not have these changes. Build the code to get them.

#### Reception and diversity
- RSSI is measured about 1500 times per second in the background and averaged, so the values are steadier and diversity reacts within milliseconds. Drawing on the display no longer delays it.
- The module switches at once when the active receiver fades, and does not switch when both receivers see only noise.
- On OSD hardware, the switch waits for the gap between two video fields, so it is not visible in the picture.
- The receivers are tuned right after power on.

#### New features
- **Finder:** find a lost quad by signal strength, with beeps that get faster and higher as you get closer.
- **Low RSSI alarm:** buzzer and OSD warning when the signal gets weak.
- **Advanced settings:** switch margin, switch delay, fast switch, noise floor, sync switch and receiver audio.
- **Switch beep:** hear when diversity changes antenna, with a different tone for A and B.
- **Diagnostics:** live RSSI of both receivers, use of each antenna, and switch count.
- **Dark screensaver:** switches the module's display off while the OSD keeps working.
- **Animations** in the menus and on the OSD. They can be turned off.
- **Boot animation and melody:** animated logo, and the start-up tones of a BLHeli_S ESC on modules with a buzzer.

#### Improved
- Automatic search scans the whole band and stops on the strongest channel of a VTX, not on a neighbouring one. It also finds weaker signals.
- RSSI calibration checks the result. If it fails, or you leave it early, the old values are kept.
- A display that does not respond no longer freezes the module, and a watchdog restarts the module if the firmware hangs.
- Settings are checked when they are loaded, and only changed values are written to the EEPROM. Your existing settings are kept when you update.

#### Fixed
- Memory errors when reading the callsign and in the OSD screen adjust menu.
- Band scan showed the wrong value for the first channel.
- The PRO58 (without OSD) and HB5808 versions could not be built from the OSD58 branch.

### Pinouts and flashing.

To flash your PRO58 or HB5808 module you have to use ST-link programmer.
The best way to flash your module is:
1. Connect 5V power and GND via Fatshark connector - Use 5V BEC with at least 1A of current,
2. Connect GND, SWDIO and SWDCLK to ST-Link via SWD connector (on top left corner of module - see images).
3. Use ST-LINK Utility from ST web page - http://www.st.com/en/development-tools/stsw-link004.html - look on the bottom of page for download.
4. If its brand new module you have to remove _Read Out Protection_. In ST-LINK Utility Click on _Target -> Option Bytes..._ .
Set _Read Out Protection_ to _Disabled_ and next click _Apply_ (**_WARNING_**: This will erase original firmware - there is no way back). Do not touch other things in this menu.
5. Load .bin file by clicking Open file button, and next _Target -> Program and verify..._
6. Once it finish witout error you have WPro58 installed. Disconnect all and then reconnect power ;)

Remember that module draws ~0.4A of current, power it with efficient power supply!

To edit/build code you need to download [SW4STM32](http://www.openstm32.org/HomePage) IDE (Eclipse based)

With a recent GCC, compile the C++ files with `-fno-exceptions -fno-rtti -fno-unwind-tables -fno-threadsafe-statics`. Without these options, the version with the OSD overlay does not fit in the 64 KB flash. Adding `-flto` for all files makes it about 6 KB smaller.

#### Eachine PRO58 pinouts
![Pinouts](docs/PRO58_pinouts.jpg)

___

#### Quanum HB5808 pinouts
![Pinouts](docs/HB5808_pinouts.jpg)

FatShark pins are not connected to MCU.
___

### Big thanks to
- **Telekatz** for OSD overlay implementation !!!
- **mihero** for contributing
- **20Sy** for HB5808 module ;)
- **conkerkh** for contributing

#### Warning!
If you use module with FatShark goggles make sure that FS pins mode setting is set to FS (not BUTTON).
This settings changes pullup settings on FS channel pins.

To use BUTTON mode simply add buttons that connect pin to ground when pressed.

___

<a rel="license" href="http://creativecommons.org/licenses/by-nc-sa/4.0/"><img alt="Creative Commons License" style="border-width:0" src="https://i.creativecommons.org/l/by-nc-sa/4.0/88x31.png" /></a><br />This work is licensed under a <a rel="license" href="http://creativecommons.org/licenses/by-nc-sa/4.0/">Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License</a>.
