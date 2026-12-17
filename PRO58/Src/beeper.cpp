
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

	// freq in Hz. Integer maths: float would pull the soft-float library.
	void beepFreq(uint16_t time, uint16_t freq){
		beeping = true;
		uint32_t psc = 720000UL / freq;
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
