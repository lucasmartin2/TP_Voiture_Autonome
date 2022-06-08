/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2021 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "can.h"
#include "spi.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "test.h"
#include "can_com.h"
#include "commodo.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

extern int autonome;
extern capteur road;
extern capteur stop;
extern capteur yield;
extern capteur crossing;
extern capteur park;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
int speed_car;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**************************************/
/*        Personal function	          */
/**************************************/

/*
 * @brief : Handle ADC iterrupt
 * @param[in] hadc
 * 				ADC who trigger the interrupt
 * @return None
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
	if(hadc->Instance == ADC1)
	{
		update_commodo_cmd(hadc);
	}

}

/*
 * @brief : Handle TIM4 interrupt
 * @param[in] None
 * @return None
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim == &htim14)
	{
		manage_blink();
	}
}

/*
 * @brief : Send message to the TLE through SPI3
 * @param[in] None
 * @return 1 if OK and 0 if not
 */
int TLE_SPI_TransmitReceive(uint16_t SPI_msg, uint16_t *register_state)
{
	HAL_GPIO_WritePin(GPIO_TLE_CS, GPIO_PIN_TLE_CS, GPIO_PIN_RESET);
	HAL_SPI_TransmitReceive(&hspi3, &SPI_msg, register_state, 1, 100);
	HAL_GPIO_WritePin(GPIO_TLE_CS, GPIO_PIN_TLE_CS, GPIO_PIN_SET);
	return 1;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
	uint16_t speed = 0;
  uint16_t rpm = 0;
  uint8_t fuel_level = 100;
  int arret=0;


  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */


  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI3_Init();
  MX_TIM5_Init();
  MX_TIM2_Init();
  MX_TIM1_Init();
  MX_ADC1_Init();
  MX_TIM14_Init();
  MX_CAN1_Init();
  MX_CAN2_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */

  CAN_COM_Init();

  HAL_Delay(100);

  /**************************************/
  /*               Timer start          */
  /**************************************/
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim5, TIM_CHANNEL_4);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);

  HAL_TIM_Base_Start_IT(&htim14);


  /**************************************/
  /*             Dashboard              */
  /**************************************/
  init_dashboard();
  set_speed(0);
  set_rpm(0);
  set_gear(1);
  set_fuel_level(10);
  /*set_blink_state(blink_off);
  HAL_Delay(2000);
  set_blink_state(right_blink_on);
  HAL_Delay(2000);
  set_blink_state(blink_off);
  set_low_beam(true);
  HAL_Delay(2000);
  set_low_beam(false);
  set_high_beam(true);
  HAL_Delay(2000);
  set_high_beam(false);
  set_blink_state(left_blink_on);
  HAL_Delay(2000);
  set_blink_state(right_blink_on);
  HAL_Delay(2000);*/







  /**************************************/
  /*             Test	                */
  /**************************************/

  if(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET)
  {
	  test_board();
	  HAL_Delay(500);
  }


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */



  while (1){
      HAL_Delay(100);
      HAL_ADC_Start_IT(&hadc1);


      if(autonome==1){
    	  //on détermine l'orientation de la voiture en rajoutant un offset permettant d'assurer que la voiture reste à droite
		  int road_orientation = 0.1*(float)((road.full_left+3*road.left)-(road.full_right+3*road.right+90));

		  //on limite la valeur de la direction de sorte à ne pas envoyer une valeur trop grande au simulateur
		  if(road_orientation > 100) road_orientation = 100;
		  if(road_orientation < -100) road_orientation = -100;

		  int vitesse_max=50;

		  //lorsque la voiture rencontre un céder le passage ou un passage piéton elle se limite à une vitesse de 30km/h
		  if((crossing.middle_right+crossing.middle_right>10) || (yield.middle_right+yield.middle_right>10)) vitesse_max=30;


		  char throttle = 0;
		  char brake=0x32;

		  //on change la valeur de l'accélerateur et du frain afin de toujours rester autour de la vitesse max qu'on impose
		  if(vitesse<vitesse_max) throttle = 0x32, brake=0x00;

		  //lorsqu'on rencontre un top, on s'arrête 3 secondes
		  if(((stop.middle_left+stop.middle_right)>12) && (arret=0)){
			throttle=0x00;
			brake=0x64;
			arret=1;
			HAL_Delay(3000);
		  }

		  else{
			  arret=0;
		  }

		  set_blink_cmd(blink_off);

		  //on met les clignotants à gauche ou à droite si le virage qu'on prend est très important
		  if(road_orientation<-2){
			  set_blink_cmd(right_blink_on);
		  }

		  if(road_orientation>2){
			  set_blink_cmd(right_blink_on);
		  }

		  //on envoie au simulateur la valeur que l'on souhaite imposer aux différents actionneurs
		  CAN_send_lightings();
		  CAN_send_move_car(throttle, brake, (signed char)road_orientation);
      }
  	}
  }

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

  /* USER CODE END 3 */


/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */


/**
  * @brief  Rx Fifo 0 message pending callback
  * @param  hcan: pointer to a CAN_HandleTypeDef structure that contains
  *         the configuration information for the specified CAN.
  * @retval None
  */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
	CAN_COM_Map(hcan);
}


/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
