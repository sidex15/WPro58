/**
 ******************************************************************************
 * File Name          : main.c
 * Description        : Main program body
 ******************************************************************************
 ** This notice applies to any and all portions of this file
 * that are not between comment pairs USER CODE BEGIN and
 * USER CODE END. Other portions of this file, whether
 * inserted by the user or by software development tools
 * are owned by their respective copyright owners.
 *
 * COPYRIGHT(c) 2017 STMicroelectronics
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *   1. Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *   2. Redistributions in binary form must reproduce the above copyright notice,
 *      this list of conditions and the following disclaimer in the documentation
 *      and/or other materials provided with the distribution.
 *   3. Neither the name of STMicroelectronics nor the names of its contributors
 *      may be used to endorse or promote products derived from this software
 *      without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f1xx_hal.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "settings_eeprom.h"

#include "channels.h"
#include "receiver.h"
#include "receiver_spi.h"

#include "buttons.h"
#include "state.h"
#include "ui.h"
#include "rssi_alarm.h"

#include "DWT_Delay.h"
#include "i2c_reset.h"

#ifdef USE_FS_PINS
	#include "fatshark_pins.h"
#endif

#ifdef USE_BUZZER
	#include "beeper.h"
#endif

#ifdef USE_OSD
	#include "OSD.h"
	#include "spi.h"
#endif
/* USER CODE END Includes */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* Private variables ---------------------------------------------------------*/

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);

/* USER CODE BEGIN PFP */
/* Private function prototypes -----------------------------------------------*/
static void globalMenuButtonHandler(Button button,
		Buttons::PressType pressType);
/* USER CODE END PFP */

/* USER CODE BEGIN 0 */

// Resets the MCU if the main loop stops running for this long (ms). The
// receivers keep their channel during the reset.
#define WATCHDOG_TIMEOUT_MS 3000

static void startWatchdog() {
	// Keep the watchdog stopped while a debugger halts the CPU.
	DBGMCU->CR |= DBGMCU_CR_DBG_IWDG_STOP;

	IWDG->KR = 0x5555;	// unlock PR and RLR
	IWDG->PR = 4;		// LSI (about 40 kHz) / 64 = 625 Hz
	IWDG->RLR = WATCHDOG_TIMEOUT_MS * 625 / 1000;
	IWDG->KR = 0xAAAA;	// reload
	IWDG->KR = 0xCCCC;	// start
}

static inline void feedWatchdog() {
	IWDG->KR = 0xAAAA;
}

#if defined(USE_BUZZER) && defined(USE_DIVERSITY)
// Advanced setting "Switch beep": a short click on each diversity switch, low
// for A and high for B. The switch happens in the ADC interrupt; the beep is
// started here so the beeper is only used from the main loop.
#define SWITCH_BEEP_TIME 15
#define SWITCH_BEEP_FREQ_A 1200
#define SWITCH_BEEP_FREQ_B 2400

static void beepOnDiversitySwitch() {
	static uint32_t lastSwitches = 0;

	Receiver::DiversityStats stats;
	Receiver::getDiversityStats(stats);
	if (stats.switches == lastSwitches)
		return;
	lastSwitches = stats.switches;

	if (EepromSettings.switchBeep)
		Beeper::beepFreq(SWITCH_BEEP_TIME,
				Receiver::activeReceiver == Receiver::ReceiverId::A ?
						SWITCH_BEEP_FREQ_A : SWITCH_BEEP_FREQ_B);
}
#endif

/* USER CODE END 0 */

int main(void) {

	/* USER CODE BEGIN 1 */

	/* USER CODE END 1 */

	/* MCU Configuration----------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */
	// After a watchdog reset, come back as fast as possible.
	bool watchdogReset = __HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST);
	__HAL_RCC_CLEAR_RESET_FLAGS();
	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */
	HAL_Delay(200);
	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_DMA_Init();
	MX_ADC1_Init();
	MX_I2C2_Init();
#ifndef USE_OSD
	MX_USART1_UART_Init();
#endif
#ifndef HB5808
	MX_I2C1_Init();
#endif
#ifdef USE_BUZZER
	MX_TIM4_Init();
#endif
	MX_TIM3_Init();
	/* USER CODE BEGIN 2 */

	if (DWT_Delay_Init()) {
		_Error_Handler(__FILE__, __LINE__); /* Call Error Handler */
	}

	HAL_GPIO_WritePin(RECEIVER_SW_GPIO_Port, RECEIVER_SW_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(SPI_SLAVE_SELECT_A_GPIO_Port, SPI_SLAVE_SELECT_A_Pin,
			GPIO_PIN_SET);
	HAL_GPIO_WritePin(SPI_SLAVE_SELECT_B_GPIO_Port, SPI_SLAVE_SELECT_B_Pin,
			GPIO_PIN_SET);
	HAL_GPIO_WritePin(SPI_CLOCK_GPIO_Port, SPI_CLOCK_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(SPI_DATA_GPIO_Port, SPI_DATA_Pin, GPIO_PIN_RESET);


#ifdef USE_EXTERNAL_EEPROM
	I2C_Reset(&hi2c2, MX_I2C2_Init);
	EepromSettings.init(&hi2c2);
	EepromSettings.load();
#else
	EepromSettings.init();
	EepromSettings.load();
#endif

	// Tune the receivers and start RSSI sampling and diversity before the
	// slow parts below (OSD init, logo, welcome melody), so video comes up
	// early. The search screen tunes again when it starts.
	Receiver::setup(&hadc1);
	Receiver::setChannel(EepromSettings.startChannel);

#ifdef USE_OSD
    MX_TIM1_Init();
    spi_init();
    OSD::init();
#endif

#ifndef HB5808
	//I2C_Reset breaks stuff...
	I2C_Reset(&hi2c1, MX_I2C1_Init);
	Ui::setup(&hi2c1);
#else
	I2C_Reset(&hi2c2, MX_I2C2_Init);
	Ui::setup(&hi2c2);
#endif

	Ui::drawBootAnimation();
	//HAL_Delay(1500);
	//Ui::drawLogo();

#ifdef USE_BUZZER
	Beeper::init();
	if (!watchdogReset)
		Beeper::welcomeESC();
#else
	if (!watchdogReset)
		HAL_Delay(1000);
#endif

#ifdef USE_FS_PINS
	FatSharkPins::init();
	if(!EepromSettings.FSPinsMode){
		GPIO_FS_Reinit(GPIO_PULLUP);
	}
#endif

	StateMachine::setup();

	Buttons::registerChangeFunc(globalMenuButtonHandler);
	// Switch to initial state.
	StateMachine::switchState(StateMachine::State::SEARCH);

	startWatchdog();
	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1) {
		feedWatchdog();
#ifdef USE_BUZZER
		Beeper::update();
#ifdef USE_DIVERSITY
		beepOnDiversitySwitch();
#endif
#endif
		Receiver::update();
		Buttons::update();

#ifdef USE_FS_PINS
		if(EepromSettings.FSPinsMode){
			FatSharkPins::update();
		}
#endif
		StateMachine::update();
#ifdef USE_RSSI_ALARM
		RssiAlarm::update();
#endif
		Ui::update();
		EepromSettings.update();
#ifdef USE_OSD
		OSD::update();
#endif
		if (
				(
					StateMachine::currentState == StateMachine::State::FAVOURITES
					|| StateMachine::currentState == StateMachine::State::SEARCH
				)
				&& EepromSettings.screensaverEnabled
				&& ((HAL_GetTick() - Buttons::lastChangeTime) > (SCREENSAVER_TIMEOUT * 1000))
			)
		{
			StateMachine::switchState(StateMachine::State::SCREENSAVER);
		}
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */

	}
	/* USER CODE END 3 */

}

/** System Clock Configuration
 */
void SystemClock_Config(void) {

	RCC_OscInitTypeDef RCC_OscInitStruct;
	RCC_ClkInitTypeDef RCC_ClkInitStruct;
	RCC_PeriphCLKInitTypeDef PeriphClkInit;

	/**Initializes the CPU, AHB and APB busses clocks
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
	RCC_OscInitStruct.HSEState = RCC_HSE_ON;
	RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
	RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		_Error_Handler(__FILE__, __LINE__);
	}

	/**Initializes the CPU, AHB and APB busses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
		_Error_Handler(__FILE__, __LINE__);
	}

	PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
	PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
	if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
		_Error_Handler(__FILE__, __LINE__);
	}

	/**Configure the Systick interrupt time
	 */
	HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq() / 1000);

	/**Configure the Systick
	 */
	HAL_SYSTICK_CLKSourceConfig(SYSTICK_CLKSOURCE_HCLK);

	/* SysTick_IRQn interrupt configuration */
	HAL_NVIC_SetPriority(SysTick_IRQn, 2, 0);
}

/* USER CODE BEGIN 4 */
static void globalMenuButtonHandler(Button button,
		Buttons::PressType pressType) {
	if (StateMachine::currentState != StateMachine::State::MENU
			&& button == Button::MODE
			&& pressType == Buttons::PressType::HOLDING) {
		StateMachine::switchState(StateMachine::State::MENU);
	}

}
#ifdef __cplusplus
extern "C" {
#endif
/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @param  None
 * @retval None
 */
void _Error_Handler(const char * file, int line) {
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	while (1) {
	}
	/* USER CODE END Error_Handler_Debug */
}

#ifdef __cplusplus
}
#endif

#ifdef USE_FULL_ASSERT

/**
 * @brief Reports the name of the source file and the source line number
 * where the assert_param error has occurred.
 * @param file: pointer to the source file name
 * @param line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t* file, uint32_t line)
{
	/* USER CODE BEGIN 6 */
	/* User can add his own implementation to report the file name and line number,
	 ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
	/* USER CODE END 6 */

}

#endif

/**
 * @}
 */

/**
 * @}
 */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
