/*
 * commodo.c
 *
 *  Created on: 30 avr. 2021
 *      Author: raph
 */


#include "commodo.h"
#include "can_com.h"

int commodo_values[] = {
			0    ,
			123  ,
			239  ,
			349  ,
			453  ,
			551  ,
			644  ,
			732  ,
			817  ,
			896  ,
			972  ,
			1044 ,
			1114 ,
			1180 ,
			1243 ,
			1303 ,
			1365 ,
			1421 ,
			1474 ,
			1525 ,
			1575 ,
			1622 ,
			1667 ,
			1711 ,
			1754 ,
			1795 ,
			1835 ,
			1873 ,
			1910 ,
			1945 ,
			1980 ,
			2013 ,
			2048 ,
			2079 ,
			2110 ,
			2139 ,
			2168 ,
			2196 ,
			2223 ,
			2249 ,
			2275 ,
			2300 ,
			2324 ,
			2347 ,
			2370 ,
			2393 ,
			2414 ,
			2435 ,
			2458 ,
			2478 ,
			2497 ,
			2516 ,
			2535 ,
			2553 ,
			2571 ,
			2589 ,
			2606 ,
			2623 ,
			2639 ,
			2655 ,
			2671 ,
			2686 ,
			2701 ,
			2715
};

unsigned char nearest(int val )
{
	unsigned char i = 0;
	int last_inf = 0;
	int last_sup = 0;
	int last_exact = -1;

	for (i=0; i<64; i++)
	{
		if( val > commodo_values[i] )
		{
			last_inf = val;
		}
		else if( val < commodo_values[i] )
		{
			last_sup = val;
			break;
		} else {
			last_exact = val;
			break;
		}
	}

	if(last_exact != -1) return i;

	if((last_sup - val ) > (val - last_inf))
		return i-1;
	else
		return i;

}

void update_commodo_cmd(ADC_HandleTypeDef* hadc)
{
	enum Blink_state blink_state = blink_off;
	enum Beam_state beam_state = beam_off;
	int n = -1;

	unsigned int commodo_analog_value = 0;
	commodo_analog_value = HAL_ADC_GetValue(&hadc1);

	n = nearest((int)commodo_analog_value);

	if( n & 0b00100000 ) blink_state += left_blink_on;
	if( n & 0b00010000 ) blink_state += right_blink_on;
	if( n & 0b00001000 ) beam_state = low_beam_on;
	if( n & 0b00000100 ) beam_state = high_beam_on;

	//set_blink_cmd(blink_state);
	//set_beam_cmd(beam_state);

	//CAN_send_lightings();


}


