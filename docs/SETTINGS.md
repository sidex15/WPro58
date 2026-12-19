# WPro58 settings guide

This guide covers the menus, every setting and what it does, and how to set up diversity for your antennas.

- [Buttons](#buttons)
- [First setup](#first-setup)
- [Main menu](#main-menu)
- [Settings](#settings)
- [OSD](#osd)
- [Advanced](#advanced)
- [Tuning diversity](#tuning-diversity)
- [Resetting](#resetting)
- [Problems and solutions](#problems-and-solutions)

Some settings only appear on modules that have the hardware for them:

| Setting | PRO58 | PRO58 with OSD overlay mod | HB5808 | OSD58 |
|---|:-:|:-:|:-:|:-:|
| OSD menu, Sync switch | no | yes | no | yes |
| Buzzer, Switch beep | yes | yes | no | yes |
| Low RSSI alarm | yes | yes | no | yes |
| FS pins mode | yes | no | no | yes |

## Buttons

| Press | What it does |
|---|---|
| UP / DOWN | Move the selection, or change the channel |
| MODE | Open the selected item, or change its value |
| Long MODE (hold 0.5 to 1.5 s, then release) | Save and exit on screens that say so; open the side menu in Search |
| Hold MODE (1.5 s or more) | Go to the main menu from any screen |

Settings are saved about 3 seconds after the last change. Wait that long before you disconnect the power.

## First setup

1. **Calibrate the RSSI** (_Settings > RSSI Calibration_). Diversity compares the two receivers, and each receiver reads a little differently. Without calibration, the comparison is wrong. See [RSSI Calibration](#rssi-calibration).
2. With an OSD, set _Settings > OSD > Default Mode_ to the video standard of your camera (PAL or NTSC), then centre the picture with _Screen adjust_.
3. With FatShark goggles, make sure _FS pins mode_ is **FS**.
4. Fly with the default Advanced settings first. Change them only if you see a problem; see [Tuning diversity](#tuning-diversity).

## Main menu

| Item | What it does |
|---|---|
| Search | Find a video transmitter (VTX), or select a channel by hand |
| Favourites | Step through your 8 favourite channels with UP and DOWN |
| Band Scan | RSSI graph of all channels |
| Finder | Find a lost quad by signal strength |
| Settings | Everything below |

### Search

A long press of MODE opens the side menu, where MODE switches between automatic and manual search. Another long press closes it.

- **Automatic:** UP or DOWN scans the whole band, which takes 2 to 3 seconds, and stops on the next VTX in that direction. It picks the channel with the strongest signal, not a neighbouring channel that also receives the same VTX. MODE cancels the scan. If nothing is found, you hear a low beep and return to the channel you started from.
- **Manual:** UP and DOWN select the next or previous channel by frequency. Hold the button to move quickly.

### Finder

Use this to find a quad that is down but still has power. It shows the RSSI in large digits, the highest value so far (PEAK) and a bar for each receiver. The beeps get faster and higher as the signal gets stronger.

Select the VTX channel in Search before you open Finder.

| Button | What it does |
|---|---|
| UP | Reset PEAK |
| DOWN | Mute or unmute the beeps |
| MODE | Back to the main menu |

Tip: a directional antenna makes it easier to tell where the signal comes from. If the RSSI stays near 100%, remove an antenna or shield the module with your body to weaken the signal.

## Settings

| Setting | Values | Default | What it does |
|---|---|---|---|
| RSSI Calibration | | | Measures the RSSI range of both receivers. [Details](#rssi-calibration) |
| Favorite channels | | | Sets the 8 channels of the Favourites screen. [Details](#favorite-channels) |
| Callsign | up to 10 characters | WPro58 | Text shown by the screensaver. [Details](#callsign) |
| OSD | | | Opens the [OSD menu](#osd) |
| Diversity Mode | AUTO, A, B | AUTO | AUTO uses the better receiver. A and B always use that receiver, for example to test an antenna |
| Buzzer | ON, OFF | ON | Beeps when you press a button |
| Screensaver | OFF, ON, DARK | ON | Starts after 30 seconds without a button press in Search or Favourites. DARK switches the module's display off; the OSD keeps working. Any button wakes the display |
| Flip screen | NORM, FLIP | NORM | Turns the display by 180° and swaps the UP and DOWN buttons to match |
| Animations | ON, OFF | ON | Sliding menus, the OSD frequency sliding in, and the blinking LOW RSSI warning |
| FS pins mode | FS, BUTTON | FS | Function of the FatShark channel pins. [Details](#fs-pins-mode) |
| Advanced | | | Opens the [Advanced menu](#advanced) |
| Reset Settings | | | Restores all defaults. See [Resetting](#resetting) |
| Exit | | | Back to the main menu |

The finder, the low RSSI alarm and the switch beep have their own controls, so they still sound when Buzzer is OFF.

### RSSI Calibration

Calibrate after the first flash, after _Reset Settings_, and whenever the RSSI values look wrong.

1. **Screen 1/4:** switch off all VTXs, remove the antennas from the module and press MODE.
2. **Screen 2/4:** wait while it measures the lowest RSSI.
3. **Screen 3/4:** put the antennas back, switch on your VTX close to the module and press MODE.
4. **Screen 4/4:** wait while it measures the highest RSSI.
5. **"All done!"**: press MODE to save.

**"Calibration failed!"** means that the highest and lowest values were too close together on at least one receiver. Check that the VTX was on, and that both antennas were connected. Your old values are kept, also when you leave the calibration before the end.

> Never switch on a VTX without its antenna. That can damage the VTX.

### Favorite channels

MODE selects the next of the 8 positions. UP and DOWN change its channel. Long MODE saves and exits.

### Callsign

1. Press MODE to select a character.
2. Change it with UP and DOWN. Hold the button to move quickly.
3. Press MODE for the next character.
4. With a character selected, long-press MODE to save and exit.

Release MODE before the main menu appears. Holding it for longer leaves the screen without saving.

### FS pins mode

| Value | Use it when |
|---|---|
| FS | The module is in FatShark goggles. The goggles' channel buttons select the channel within the current band |
| BUTTON | You connected your own buttons between the pins and ground. Pin EB0 is UP, EB1 is MODE and EB2 is DOWN. With _Flip screen_ on FLIP, UP and DOWN are swapped |

**Warning:** always use FS with FatShark goggles. This setting also changes the pull-up and pull-down resistors on these pins.

## OSD

_Settings > OSD_, on modules with OSD hardware.

| Setting | Values | Default | What it does |
|---|---|---|---|
| OSD | ON, OFF | ON | The whole on-screen display. If the module finds no OLED display, it turns the OSD on so that you can still use the menus |
| Show RSSI | ON, OFF | ON | RSSI bar |
| Show channel | ON, OFF | ON | Channel name |
| Show frequency | ON, OFF | ON | Channel frequency |
| Default Mode | PAL, NTSC | PAL | Video standard the OSD uses after power on, until it detects the one of your camera. A change takes effect at the next power on |
| Screen adjust | | | Moves the OSD picture. UP and DOWN move it, MODE switches between vertical and horizontal, long MODE saves and exits |

## Advanced

_Settings > Advanced_. Each press of MODE selects the next value. After the last value, it starts again at the first.

Percentages are percent of the calibrated RSSI range, so calibrate first.

| Setting | Values | Default | What it does |
|---|---|---|---|
| Switch margin | 1, 2, 3, 4, 6, 8, 10, 15% | 4% | How much better the other receiver must be before the module switches to it |
| Switch delay | 0, 5, 10, 20, 50, 100 ms | 10 ms | How long the other receiver must stay better by the Switch margin |
| Fast switch | OFF, 10, 15, 20, 30% | 15% | If the other receiver is better by this much, switch at once, without waiting for the delay or for Sync switch |
| Noise floor | OFF, 3, 5, 8, 10, 15% | 5% | If both receivers are below this, do not switch. Both see only noise, so switching would not help |
| Sync switch | ON, OFF | ON | OSD hardware only. Waits for the gap between two video fields before switching, so that the switch is not visible in the picture. It waits 25 ms at most |
| Switch beep | ON, OFF | OFF | Short beep on every antenna switch: low for receiver A, high for receiver B |
| Audio | ON, OFF | ON | Audio output of the receivers. OFF powers down the audio part of the receiver chips |
| Low RSSI alarm | OFF, 10, 20, 30, 40, 50% | OFF | Warns when the signal gets weak. [Details](#low-rssi-alarm) |
| Diagnostics | | | Live view of both receivers. [Details](#diagnostics) |
| Restore defaults | | | Restores the settings of this menu only |
| Exit | | | Back to Settings |

### Low RSSI alarm

The alarm starts when the RSSI of the better receiver stays below the value for half a second. The buzzer beeps and, with an OSD, **LOW RSSI** appears at the bottom of the picture.

- It only starts working once the signal on the current channel has been good: at least 10% above the alarm value. An empty channel does not set it off.
- Any button stops the beeps until the signal is good again. The OSD warning stays while the signal is weak.
- It works in Search, in Favourites and while the screensaver is on.

To choose a value, look at the RSSI at the distance where your video starts to break up, and set the alarm a step above it.

### Diagnostics

| On the screen | Meaning |
|---|---|
| `>` | Receiver in use now |
| RAW | Measured value, before calibration |
| RSSI | Value in percent, after calibration |
| USED | Share of the time that this receiver was in use |
| Switch/s | Switches during the last second |
| all | All switches since you opened the screen or pressed UP |
| AUTO, FORCE A, FORCE B | Current Diversity Mode |
| VSYNC OK, NO VSYNC | Whether the module sees the sync signal of the video (OSD hardware only). Sync switch needs it |

UP resets the counters. MODE goes back to the Advanced menu.

## Tuning diversity

The defaults suit most setups. If you want to change them, turn on _Switch beep_ or open _Diagnostics_ to check the result, and change one setting at a time.

| What you notice | Try this |
|---|---|
| It switches all the time while both antennas have a good signal | Increase Switch margin to 6 or 8%, then Switch delay to 20 ms |
| It stays too long on an antenna that is losing the signal | Decrease Fast switch to 10%, then Switch margin to 2 or 3% |
| It switches a lot at the limit of your range | Increase Noise floor to 8 or 10% |
| It does not switch at long range, although one antenna is clearly better | Decrease Noise floor to 3% or turn it OFF |
| You can see the moment of switching (OSD hardware) | Turn on Sync switch, and check that Diagnostics shows VSYNC OK |
| It prefers one receiver although the antennas are the same | Calibrate the RSSI again |

With one directional and one omnidirectional antenna, it is normal that USED is far from 50% for each receiver.

## Resetting

- _Settings > Advanced > Restore defaults_ restores only the Advanced settings.
- _Settings > Reset Settings_ restores **all** settings, including the RSSI calibration, favourites and callsign. Press MODE twice: the first press shows "Confirm: press MODE". The module then restarts. Calibrate the RSSI again afterwards.

A firmware update from an older WPro58 version keeps your settings. New settings start with their default values.

## Problems and solutions

| Problem | Solution |
|---|---|
| A setting is missing | Your module may not have the hardware for it. See the table at the top |
| A setting is lost after power off | Wait at least 3 seconds after the last change before you disconnect the power |
| The display is dark after a while | The screensaver is set to DARK. Press any button |
| RSSI stays at 0% or 100% | Calibrate the RSSI again |
| The channel changes by itself in FatShark goggles, or cannot be selected from them | Set FS pins mode to FS |
| No sound from the video | Check that _Advanced > Audio_ is ON |
| The low RSSI alarm does not sound | The signal must first have been at least 10% above the alarm value on this channel |
