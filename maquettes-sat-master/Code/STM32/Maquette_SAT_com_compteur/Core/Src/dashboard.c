/*
 * dashboard.c
 *
 *  Created on: 5 févr. 2021
 *      Author: sebastien.altounian
 *      Maintainer : Raphael Leber
 */

/* Includes ------------------------------------------------------------------*/
#include "dashboard.h"
#include "math.h"


/* Static function ----------------------------------------------------------*/
static int TLE_set_output(enum TLE_outpout output, enum Bool state);

/* global variables ----------------------------------------------------------*/
int blink_cmd = blink_off;
int blink_state = blink_off;
int actual_blink_state;
int actual_gear_state;

int beam_cmd = beam_off;
int beam_state = beam_off;

/**************************************/
/*              TO-DO                */
/**************************************/
/*
 * [ ] - Create an error_handler function for the dashboard
 * [ ] - Change return 0/1 to return HAL_OK/LAH_ERROR or new enum (DASH_OK/DASH_KO) ?
 */


/*
 * @brief : Initialize the dashboard
 * @param[in] None
 * @return 1 if OK and 0 if not
 */
int init_dashboard(void)
{
	HAL_GPIO_WritePin(GPIO_TLE_CS, GPIO_PIN_TLE_CS, GPIO_PIN_SET); //CS pin for TLE
	HAL_GPIO_WritePin(GPIO_TLE_ENABLE, GPIO_PIN_TLE_ENABLE, GPIO_PIN_SET); //enable_pin on TLE for "normal mode"

	HAL_Delay(100); // Pause need by the TLE for internal init
	return 1;
}



void set_blink_state(enum Blink_state bs)
{
	blink_state = bs;
}

enum Blink_state get_blink_state(void)
{
	return blink_state;
}

void set_blink_cmd(enum Blink_state bs)
{
	blink_cmd = bs;
}

enum Blink_state get_blink_cmd(void)
{
	return blink_cmd;
}



void set_beam_state(enum Beam_state bs)
{
	beam_state = bs;
}

enum Beam_state get_beam_state(void)
{
	return beam_state;
}

void set_beam_cmd(enum Beam_state bs)
{
	beam_cmd = bs;
}

enum Beam_state get_beam_cmd(void)
{
	return beam_cmd;
}



/*
 * @brief : Manage the blink (priority & lights (LEDs incoming !))
 * @param[in] blink_state
 * 				Indicates which blink should be on
 * @return 1 if OK and 0 if not
 */
int manage_blink(void)
{
	if(actual_blink_state == true)
	{
		set_right_blink(false);
		set_left_blink(false);
		actual_blink_state = false;
	}
	else
	{
		actual_blink_state = true;
		if(blink_state == warning_on) // priority #1
		{
			set_right_blink(true);
			set_left_blink(true);
		}
		else if(blink_state == blink_off) // Priority #2
		{
			set_right_blink(false);
			set_left_blink(false);
		}
		else if(blink_state == right_blink_on)
		{
			set_right_blink(true);
			set_left_blink(false);
		}
		else if (blink_state == left_blink_on)
		{
			set_left_blink(true);
			set_right_blink(false);
		}
		else // No corresponding state among those possible
		{
			return 0; // Error
		}
	}
	return 1;
}


/*
 * @brief : Displays the speed received as parameter on the dashboard
 * @param[in] speed
 * 			Speed to set
 * @return 1 if OK and 0 if not
 */
int set_speed(int speed) //Send TIM on parameter ?
{
	if(10 <= speed && speed < 200)
	{
		TIM_SPEED->TIM_CCR_SPEED = TIM_PERIOD_SPEED / 2;
		uint16_t speed_PSC = 221411*pow(speed, -0.979);
		TIM_SPEED->PSC = speed_PSC;
		return 1;
	}
	else if (0 <= speed && speed < 10)
	{
		TIM_SPEED->TIM_CCR_SPEED = 0;
		return 1;
	}
	else
	{
		// Wrong speed value
		return 0;
	}
}


/*
 * @brief : Displays the motor rpm received as parameter on the dashboard
 * @param[in] rpm
 * 			Motor rpm to set
 * @return 1 if OK and 0 if not
 */
int set_rpm(int rpm) //Send TIM on parameter ?
{
	if(0 <= rpm && rpm <= 12000)
	{
		//TO-DO : 0 if off and min at 300rpm
		//TIM_RPM->TIM_CCR_RPM = TIM_PERIOD_RPM / 2;
		uint16_t rpm_PSC = 3000000 * pow(rpm, -0.935);
		TIM_RPM->PSC = rpm_PSC;
		return 1;
	}
	else
	{
		// Wrong rpm value
		return 0;
	}
}


/*
 * @brief : Displays the fuel level received as parameter on the dashboard
 * @param[in] fuel level
 * 			Level to set (in %)
 * @return 1 if OK and 0 if not
 */
int set_fuel_level(int fuel_level)
{
	if(0 <= fuel_level && fuel_level <= 100)
	{
		if(fuel_level < 5)
		{
			TIM_FUEL_LEVEL->TIM_CCR_FUEL_LEVEL = 0.10;
		}
		else if (fuel_level < 15) {
			TIM_FUEL_LEVEL->TIM_CCR_FUEL_LEVEL = 0.22*TIM_PERIOD_FUEL_LEVEL;
		}
		else if (fuel_level < 20) {
			TIM_FUEL_LEVEL->TIM_CCR_FUEL_LEVEL = 0.23*TIM_PERIOD_FUEL_LEVEL;
		}
		else if (fuel_level < 30) {
			TIM_FUEL_LEVEL->TIM_CCR_FUEL_LEVEL = 0.25*TIM_PERIOD_FUEL_LEVEL;
		}
		else if (fuel_level < 40) {
			TIM_FUEL_LEVEL->TIM_CCR_FUEL_LEVEL = 0.30*TIM_PERIOD_FUEL_LEVEL;
		}
		else if (fuel_level < 50) {
			TIM_FUEL_LEVEL->TIM_CCR_FUEL_LEVEL = 0.35*TIM_PERIOD_FUEL_LEVEL;
		}
		else if (fuel_level < 60) {
			TIM_FUEL_LEVEL->TIM_CCR_FUEL_LEVEL = 0.40*TIM_PERIOD_FUEL_LEVEL;
		}
		else if (fuel_level < 75) {
			TIM_FUEL_LEVEL->TIM_CCR_FUEL_LEVEL = 0.45*TIM_PERIOD_FUEL_LEVEL;
		}
		else{
			TIM_FUEL_LEVEL->TIM_CCR_FUEL_LEVEL = 0.50*TIM_PERIOD_FUEL_LEVEL;
		}
		return 1;
	}
	else
	{
		// Wrong level value
		return 0;
	}
}


/* --------------------------------------------------------------------------*/
/* 							SPI communication     							 */
/* --------------------------------------------------------------------------*/

/*
 * @brief : Activate or deactivate the low beam indicator light on the dashboard
 * @param[in] low_beam_state
 * 			desired state
 * @return 1 if OK and 0 if not
 */
int set_low_beam(enum Bool low_beam_state)
{
	if (TLE_set_output(LOW_BEAM_OUT_NB, low_beam_state) ==0)
					return 0;
	return 1;
}


/*
 * @brief : Activate or deactivate the low beam indicator light on the dashboard
 * @param[in] high_beam_state
 * 			desired state
 * @return 1 if OK and 0 if not
 */
int set_high_beam(enum Bool high_beam_state)
{
	if (TLE_set_output(HIGH_BEAM_OUT_NB, high_beam_state) ==0)
				return 0;
	return 1;
}


/*
 * @brief : Activate or deactivate the right blink indicator light on the dashboard
 * @param[in] right_blink_state
 * 			Desired state (true or false)
 * @return 1 if OK and 0 if not
 */
int set_right_blink(enum Bool right_blink_state)
{
	if (TLE_set_output(RIGHT_BLINK_OUT_NB, right_blink_state) ==0)
			return 0;
	return 1;
}


/*
 * @brief : Activate or deactivate the left blink indicator light on the dashboard
 * @param[in] left_blink_state
 * 			Desired state (true or false)
 * @return 1 if OK and 0 if not
 */
int set_left_blink(enum Bool left_blink_state)
{
	if (TLE_set_output(LEFT_BLINK_OUT_NB, left_blink_state) ==0)
		return 0;
	return 1;
}


/*
 * @brief : Manage gear display on the dashboard
 * @param[in] gear
 * 				Which gear should be display
 * @return 1 if OK and 0 if not
 */
int set_gear(int gear)
{
	int gear_output = 0;

	// reset previous gear
	switch (actual_gear_state) // Gear are active at low state
	{
		case N:
			TLE_set_output(N_OUT_NB, true);
			break;
		case GR1:
			TLE_set_output(GR1_OUT_NB, true);
			break;
		case GR2:
			TLE_set_output(GR2_OUT_NB, true);
			break;
		case GR3:
			TLE_set_output(GR3_OUT_NB, true);
			break;
		case GR4:
			TLE_set_output(GR4_OUT_NB, true);
			break;
		case GR5:
			TLE_set_output(GR5_OUT_NB, true);
			break;
		default:
			return 0;
			break;
	}

	if (gear >= 0 && gear < 6)
	{
		if (gear == N)
		{
			gear_output = N_OUT_NB;
		}
		else if (gear == GR1)
		{
			gear_output = GR1_OUT_NB;
		}
		else if (gear == GR2)
		{
			gear_output = GR2_OUT_NB;
		}
		else if (gear == GR3)
		{
			gear_output = GR3_OUT_NB;
		}
		else if (gear == GR4)
		{
			gear_output = GR4_OUT_NB;
		}
		else if (gear == GR5)
		{
			gear_output = GR5_OUT_NB;
		}
		if (TLE_set_output(gear_output, false) ==0) // Gear are active at low state
			return 0;

		actual_gear_state = gear;
		return 1;
	}
	else
	{
		return 0;
	}
}


/*
 * @brief : change the state of an output from the TLE9411
 * @param[in] output, state
 * 			Desired output to set
 * 			Desired state (true or false)
 * @return 1 if OK and 0 if not
 */
static int TLE_set_output(enum TLE_outpout output, enum Bool state)
{
	uint16_t data_to_send = 0x0000;
	int nb_TLE = 1;
	uint8_t output_value = 0;

	/************************************************/
	/*		Reading actual state first 				*/
	/************************************************/
	if (output == out1 || output == out2 || output == out3 || output == out4)
	{
		data_to_send = HB_ACT_1_CTRL | TLE_LABT_MASK;
	}
	if (output == out5 || output == out6 || output == out7 || output == out8)
	{
		data_to_send = HB_ACT_2_CTRL | TLE_LABT_MASK;
	}
	if (output == out9 || output == out10)
	{
		data_to_send = HB_ACT_3_CTRL | TLE_LABT_MASK;
	}


	if (TLE_SPI_TransmitReceive(data_to_send, &data_to_send) == 0)
		return 0;
	// End reading


	/************************************************/
	/* 		 	Prepare writing adress    	   	 	*/
	/************************************************/
	data_to_send = data_to_send & TLE_DATA_MASK; // Clean adress 8bits (in case of error return by the SPI)

	// Handle several TLE (just in case for later)
	if (nb_TLE == 1)
	{
		data_to_send = data_to_send | TLE_LABT_MASK;
	}

	// specific write adress
	if (output == out1 || output == out2 || output == out3 || output == out4)
	{
		data_to_send = data_to_send | TLE_WRITE_MASK | HB_ACT_1_CTRL;
	}
	if (output == out5 || output == out6 || output == out7 || output == out8)
	{
		data_to_send = data_to_send | TLE_WRITE_MASK | HB_ACT_2_CTRL;
	}
	if (output == out9 || output == out10)
	{
		data_to_send = data_to_send | TLE_WRITE_MASK | HB_ACT_3_CTRL;
	}
	// End of writing address (8 lower bits)

	/************************************************/
	/* 	 Change the state of the desired output    	*/
	/************************************************/
	if(state == true)
	{
		output_value = 2;
	}
	else
	{
		output_value = 1;
	}
	// TO-DO -> other case if needed (11 and 00)

	if (output == out1 || output == out5 || output == out9)
	{
		data_to_send = data_to_send & (~TLE_4TH_OUTPUT_MASK);
		data_to_send = data_to_send | (output_value << 8);
	}
	if (output == out2 || output == out6 || output == out10)
	{
		data_to_send = data_to_send & (~TLE_3RD_OUTPUT_MASK);
		data_to_send = data_to_send | (output_value << 10);
	}
	if (output == out3 || output == out7)
	{
		data_to_send = data_to_send & (~TLE_2ND_OUTPUT_MASK);
		data_to_send = data_to_send | (output_value << 12);
	}
	if (output == out4 || output == out8)
	{
		data_to_send = data_to_send & (~TLE_1ST_OUTPUT_MASK);
		data_to_send = data_to_send | (output_value << 14);
	}
	// Data ready to be send

	if (TLE_SPI_TransmitReceive(data_to_send, &data_to_send) == 0 )
		return 0;
	return 1;
}
