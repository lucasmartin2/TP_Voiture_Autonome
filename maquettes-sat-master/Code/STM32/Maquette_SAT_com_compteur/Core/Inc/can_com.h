/*
 * can_com.h
 *
 *  Created on: Feb 25, 2021
 *      Author: raph
 */

#ifndef INC_CAN_COM_H_
#define INC_CAN_COM_H_

#include "can.h"

enum {
	e_CAN_AUTONOME =0x124,
	e_CAN_LIGHTINGS = 	0x123,
	e_CAN_MOTOR =  		0x0000000C06,
	e_CAN_SPEED = 		0x0000000C07,
	e_CAN_FULL_LEFT = 	0x0000000C00,
	e_CAN_LEFT = 	0x0000000C01,
	e_CAN_MIDDLE_LEFT = 	0x0000000C02,
	e_CAN_MIDDLE_RIGHT = 	0x0000000C03,
	e_CAN_RIGHT = 	0x0000000C04,
	e_CAN_FULL_RIGHT = 	0x0000000C05,
};

void CAN_COM_Init(void);
void CAN_COM_Map(CAN_HandleTypeDef *hcan);
void CAN_send_lightings(void);
void CAN_send_move_car(int,int,int);

extern int vitesse;

typedef struct capteur {
	int full_left;
	int left;
	int middle_left;
	int middle_right;
	int right;
	int full_right;
}capteur;



#endif /* INC_CAN_COM_H_ */
