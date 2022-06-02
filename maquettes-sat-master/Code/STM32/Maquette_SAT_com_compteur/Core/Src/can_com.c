/*
 * can_com.c
 *
 *  Created on: Feb 25, 2021
 *      Author: Raphaël LEBER
 */


/* Includes ------------------------------------------------------------------*/
#include "can_com.h"
#include "dashboard.h"

uint32_t              TxMailbox1;
uint32_t              TxMailbox2;
HAL_StatusTypeDef 	  status;

static void lightings(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData);
static void motor(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData);
static void speed(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData);
static void full_left(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData);
static void left(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData);
static void middle_left(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData);
static void middle_right(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData);
static void right(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData);
static void full_right(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData);

/*
 * @brief : Init CAN1 and CAN2
 */
void CAN_COM_Init(void)
{
	CAN_FilterTypeDef  sFilterConfig;

	 /*##-2- Configure the CAN Filter ###########################################*/
	  sFilterConfig.FilterBank = 0;
	  sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
	  sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
	  sFilterConfig.FilterIdHigh = 0x0000;
	  sFilterConfig.FilterIdLow = 0x0000;
	  sFilterConfig.FilterMaskIdHigh = 0x0000;
	  sFilterConfig.FilterMaskIdLow = 0x0000;
	  sFilterConfig.FilterFIFOAssignment = CAN_RX_FIFO0;
	  sFilterConfig.FilterActivation = ENABLE;
	  sFilterConfig.SlaveStartFilterBank = 14;

	  if (HAL_CAN_ConfigFilter(&hcan1, &sFilterConfig) != HAL_OK)
	  {
	    /* Filter configuration Error */
	    Error_Handler();
	  }

	  sFilterConfig.FilterBank = 18;
	  sFilterConfig.SlaveStartFilterBank = 15;

	  if (HAL_CAN_ConfigFilter(&hcan2, &sFilterConfig) != HAL_OK)
	  {
	    /* Filter configuration Error */
	    Error_Handler();
	  }

	  /*##-3- Start the CAN peripheral ###########################################*/
	  if (HAL_CAN_Start(&hcan1) != HAL_OK)
	  {
	    /* Start Error */
	    Error_Handler();
	  }
	  if (HAL_CAN_Start(&hcan2) != HAL_OK)
	  {
	    /* Start Error */
	    Error_Handler();
	  }

	  /*##-4- Activate CAN RX notification #######################################*/
	  if (HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
	  {
	    /* Notification Error */
	    Error_Handler();
	  }
	  if (HAL_CAN_ActivateNotification(&hcan2, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
	  {
	    /* Notification Error */
	    Error_Handler();
	  }

}


/*
 * @brief : Get CAN frames and dispatch them into matching functions
 * @param[in] *hcan
 * 				CAN handle
 */
void CAN_COM_Map(CAN_HandleTypeDef *hcan)
{
	CAN_RxHeaderTypeDef   RxHeader;
	uint8_t               RxData[8];

	/* Get RX message */
	if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) != HAL_OK)
	{
		/* Reception Error */
		Error_Handler();
	}

	uint32_t id = 0;
	if(RxHeader.IDE != CAN_ID_STD) {
		id = RxHeader.ExtId;
	} else {
		id = RxHeader.StdId;
	}

	switch(id)
	{
		case e_CAN_LIGHTINGS: 	lightings	(RxHeader, RxData); 		break;
		case e_CAN_MOTOR:		motor		(RxHeader, RxData); 		break;
		case e_CAN_SPEED:		speed		(RxHeader, RxData); 		break;

		case e_CAN_LEFT:		left		(RxHeader, RxData); 		break;
		case e_CAN_FULL_LEFT: 	full_left	(RxHeader, RxData); 		break;
		case e_CAN_MIDDLE_LEFT:		middle_left		(RxHeader, RxData); 		break;
		case e_CAN_MIDDLE_RIGHT: 	middle_right	(RxHeader, RxData); 		break;
		case e_CAN_RIGHT:		right		(RxHeader, RxData); 		break;
		case e_CAN_FULL_RIGHT:		full_right		(RxHeader, RxData); 		break;

	}

}



/*
 * @brief : Send CAN frame on CAN2 with commodo orders for lightings
 */
void CAN_send_lightings(void)
{

	enum Blink_state blink_cmd;
	enum Beam_state beam_cmd;
	CAN_TxHeaderTypeDef   TxHeader;
	uint8_t               TxData[8];
	set_blink_cmd(right_blink_on);
	blink_cmd = get_blink_cmd();
	beam_cmd = get_beam_cmd();

	TxHeader.StdId = 0x123;
	TxHeader.RTR = CAN_RTR_DATA;
	TxHeader.IDE = CAN_ID_STD;
	TxHeader.DLC = 2;
	TxHeader.TransmitGlobalTime = DISABLE;

	/* Set the data to be transmitted */

	TxData[0] = beam_cmd;
	TxData[1] = blink_cmd;

	if (HAL_CAN_AddTxMessage(&hcan2, &TxHeader, TxData, &TxMailbox2) != HAL_OK)
	{
		/* Transmission request Error */
		Error_Handler();
	}
}



void CAN_send_move_car(int throttle, int brake, int steering)
{

	CAN_TxHeaderTypeDef   TxHeader;
	uint8_t               TxData[8];

	TxHeader.StdId = 0x321;
	TxHeader.RTR = CAN_RTR_DATA;
	TxHeader.IDE = CAN_ID_STD;
	TxHeader.DLC = 3;
	TxHeader.TransmitGlobalTime = DISABLE;

	/* Set the data to be transmitted */

	TxData[0] = throttle;
	TxData[1] = brake;
	TxData[2] = steering;

	if (HAL_CAN_AddTxMessage(&hcan2, &TxHeader, TxData, &TxMailbox2) != HAL_OK)
	{
		/* Transmission request Error */
		Error_Handler();
	}
}





//------------------- STATIC FUNCTIONS ----------------------------------------


/*
 * @brief : Set lightings (blink, beam) according to frame data
 * @param[in] RxHeader, *RxData
 * 				CAN Rx Header containing DLC, ID, ...
 * 				CAN Data pointer
 */
static void lightings(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData)
{
	if(RxHeader.DLC >= 1)
	{
		if((RxData[0] & 2) == 2)
		{
			set_high_beam(true);
		}
		else
		{
			set_high_beam(false);
		}

		if((RxData[0] & 3) == 1)
		{
			set_low_beam(true);
		}
		else
		{
			set_low_beam(false);
		}
	}
	if(RxHeader.DLC >= 2)
	{

		if((RxData[1] & 3) == 3)
		{
			set_blink_state(warning_on);
		}
		else if((RxData[1] & 2) == 2)
		{
			set_blink_state(left_blink_on);
		}
		else if((RxData[1] & 1) == 1)
		{
			set_blink_state(right_blink_on);
		}
		else
		{
			set_blink_state(blink_off);
		}

	}
}


/*
 * @brief : Set motor speed (rpm) according to frame data
 * @param[in] RxHeader, *RxData
 * 				CAN Rx Header containing DLC, ID, ...
 * 				CAN Data pointer
 */
static void motor(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData)
{
	if(RxHeader.DLC >= 2)
	{
		uint16_t h = RxData[1];
		set_rpm( ((h<<8)&0xFF00) | RxData[0]);
	}
}


/*
 * @brief : Set vehicle speed (km/h) and gear ratio according to frame data
 * @param[in] RxHeader, *RxData
 * 				CAN Rx Header containing DLC, ID, ...
 * 				CAN Data pointer
 */
static void speed(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData)
{
	if(RxHeader.DLC >= 1)
	{
		set_speed(RxData[0]);
	}

	if(RxHeader.DLC >= 2)
	{
		set_gear(RxData[1]);
	}
}



struct capteur road;
struct capteur stop;
struct capteur yield;
struct capteur crossing;
struct capteur park;
static int park_full;


static void full_left(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData)
{
	road.full_left = RxData[0];
	stop.full_left = RxData[1];
	yield.full_left = RxData[2];
	crossing.full_left = RxData[3];
	park.full_left = RxData[4];
}


static void left(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData)
{
	road.left = RxData[0];
	stop.left = RxData[1];
	yield.left = RxData[2];
	crossing.left = RxData[3];
	park.left = RxData[4];
}

static void middle_left(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData)
{
	road.middle_left = RxData[0];
	stop.middle_left = RxData[1];
	yield.middle_left = RxData[2];
	crossing.middle_left = RxData[3];
	park.middle_left = RxData[4];
}

static void middle_right(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData)
{
	road.middle_right = RxData[0];
	stop.middle_right = RxData[1];
	yield.middle_right = RxData[2];
	crossing.middle_right = RxData[3];
	park.middle_right = RxData[4];
}

static void right(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData)
{
	road.right = RxData[0];
	stop.right = RxData[1];
	yield.right = RxData[2];
	crossing.right = RxData[3];
	park.right = RxData[4];
}

static void full_right(CAN_RxHeaderTypeDef RxHeader, uint8_t *RxData)
{
	road.full_right = RxData[0];
	stop.full_right = RxData[1];
	yield.full_right = RxData[2];
	crossing.full_right = RxData[3];
	park.full_right = RxData[4];
}


void controle_direction(void){
	if (park.middle_left > 0 && park.middle_right > 0){
		 CAN_send_move_car(0x20, 0x00, 0x00);
	}

	if (road.full_left > 90 && road.full_right > 90) {
		 CAN_send_move_car(0x20, 0x00, 0x30);
	}
	else{
		if (park.middle_left == 0 && park.middle_right == 0){
			if (road.full_right<5){
				CAN_send_move_car(0x20, 0x00, 0x30);
			}

			if (road.full_right>5){
				CAN_send_move_car(0x20, 0x00, 0xCC);
			}

			else{
				CAN_send_move_car(0x20, 0x00, 0x00);
			}
		}
	}

}



