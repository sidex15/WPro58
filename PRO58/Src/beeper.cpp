
#include "beeper.h"
#include "tim.h"
#include "stm32f1xx_hal.h"
#include "settings_eeprom.h"

static Timer beeperTimer = Timer(100);

namespace Beeper
{
	bool beeping = false;

	void init(){
		HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_3);
	}

	static void playNote(uint16_t ms, float freq) {
		Beeper::beepFreq(ms, freq);
		while (Beeper::beeping) {
			Beeper::update();
		}
	}

	void welcome(){
		Beeper::beepC(200); //welcome beeep ;)
		while (Beeper::beeping) {
			Beeper::update();
		}
		Beeper::beepE(200); //welcome beeep ;)
		while (Beeper::beeping) {
			Beeper::update();
		}
		Beeper::beepG(200); //welcome beeep ;)
		while (Beeper::beeping) {
			Beeper::update();
		}
		HAL_Delay(200);
		Beeper::beepE(200); //welcome beeep ;)
		while (Beeper::beeping) {
			Beeper::update();
		}
		Beeper::beepG(400); //welcome beeep ;)
		while (Beeper::beeping) {
			Beeper::update();
		}
	}

	// BLHeli_S power-on + arming sequence
	void welcomeESC() {
		playNote(143, 838);   HAL_Delay(30);   // f1
		playNote(144, 975);   HAL_Delay(30);   // f2
		playNote(162, 1111);                   // f3
		HAL_Delay(500);                        // ESC waiting for the flight controller's signal
		playNote(430, 838);                    // arm start: f1 x3, one long low tone
		HAL_Delay(300);                        // BLHeli waits 200 + 100 ms here
		playNote(490, 1225);                   // arm end: f4 x3, one long high tone
	}

	// freq in Hz. Integer maths: float would pull the soft-float library.
	void beepFreq(uint16_t time, uint16_t freq){
		beeping = true;
		uint32_t psc = (uint32_t)(720000.0f / freq + 0.5f) - 1;
		TIM4->PSC = psc;
		TIM4->CCR3 = 50;
		beeperTimer.setDelay(time);
	}

	void beepLow(uint16_t time){
		if(EepromSettings.beepEnabled){
			beepFreq(time, 440);
		}
	}

	void beepHigh(uint16_t time){
		if(EepromSettings.beepEnabled){
			beepFreq(time, 1000);
		}
	}

	void beepC(uint16_t time){
		beepFreq(time, 523);
	}

	void beepD(uint16_t time){
		beepFreq(time, 587);
	}

	void beepE(uint16_t time){
		beepFreq(time, 659);
	}

	void beepF(uint16_t time){
		beepFreq(time, 698);
	}

	void beepG(uint16_t time){
		beepFreq(time, 784);
	}

	void beepA(uint16_t time){
		beepFreq(time, 880);
	}

	void beepH(uint16_t time){
		beepFreq(time, 988);
	}

	void update(){
		if(beeperTimer.hasTicked() && beeping){
			TIM4->CCR3 = 0;
			beeping = false;
		}
	}
}
