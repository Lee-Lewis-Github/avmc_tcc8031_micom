/****************************************************************************
 *   FileName    : HAL_Rotary.c
 *   Description : Rotary Key Driver
 ****************************************************************************
 *
 *   TCC Version 1.0
 *   Copyright (c) Telechips Inc.
 *   All rights reserved

This source code contains confidential information of Telechips.
Any unauthorized use without a written permission of Telechips including not limited to re-
distribution in source or binary form is strictly prohibited.
This source code is provided "AS IS" and nothing contained in this source code shall
constitute any express or implied warranty of any kind, including without limitation, any warranty
of merchantability, fitness for a particular purpose or non-infringement of any patent, copyright
or other third party intellectual property right. No warranty is made, express or implied,
regarding the information's accuracy, completeness, or performance.
In no event shall Telechips be liable for any claim, damages or other liability arising from, out of
or in connection with this source code or the use in the source code.
This source code is provided subject to the terms of a Mutual Non-Disclosure Agreement
between Telechips and Company.
*
****************************************************************************/

#include <types.h>
#include "HAL_Rotary.h"
#include "gpio.h"
#include "bsp.h"

#if (TCC_EVM_BD_VERSION == TCC803xPE_BD_VER_0_1)
#define ROTARY_CTRL_UP_SHIFT 		8
#define ROTARY_CTRL_DOWN_SHIFT 		9
#define ROTARY_VOL_UP_SHIFT 		6
#define ROTARY_VOL_DOWN_SHIFT 		7
// define gpio port
#define ROTARY_CTRL_UP_GPIO TCC_GPMA(ROTARY_CTRL_UP_SHIFT)
#define ROTARY_CTRL_DOWN_GPIO TCC_GPMA(ROTARY_CTRL_DOWN_SHIFT)
#define ROTARY_VOL_UP_GPIO TCC_GPMA(ROTARY_VOL_UP_SHIFT)
#define ROTARY_VOL_DOWN_GPIO TCC_GPMA(ROTARY_VOL_DOWN_SHIFT)
#else
#define ROTARY_CTRL_UP_SHIFT 		7
#define ROTARY_CTRL_DOWN_SHIFT 		8
#define ROTARY_VOL_UP_SHIFT 		5
#define ROTARY_VOL_DOWN_SHIFT 		6
// define gpio port
#define ROTARY_CTRL_UP_GPIO TCC_GPMA(ROTARY_CTRL_UP_SHIFT)
#define ROTARY_CTRL_DOWN_GPIO TCC_GPMA(ROTARY_CTRL_DOWN_SHIFT)
#define ROTARY_VOL_UP_GPIO TCC_GPMA(ROTARY_VOL_UP_SHIFT)
#define ROTARY_VOL_DOWN_GPIO TCC_GPMA(ROTARY_VOL_DOWN_SHIFT)
#endif

#if (TCC_EVM_BD_VERSION >= TCC803x_BD_VER_0_1)
static int32 rotary_key_pad_type = KEYPAD_MANY_PUSHKEY;
#endif

//static uint8 old_up_pulse[ROTARY_CH_MAX] = {0, }; //QAC
//static uint8 old_down_pulse[ROTARY_CH_MAX] = {0, }; //QAC
static void set_port_mode(uint32 rotary, uint8 mode);
static uint8 get_up_pulse(uint8 channel); //QAC
static uint8 get_down_pulse(uint8 channel); //QAC

static void set_port_mode(uint32 rotary, uint8 mode)
{
	switch (rotary) {
		case ROTARY_CTRL_UPDOWN:
			if (mode == INPUT_MODE) {
				(void)gpio_config(ROTARY_CTRL_UP_GPIO, GPIO_FUNC(0)|GPIO_INPUT|GPIO_INPUTBUF_EN);
				(void)gpio_config(ROTARY_CTRL_DOWN_GPIO, GPIO_FUNC(0)|GPIO_INPUT|GPIO_INPUTBUF_EN);
			} //CS : Redundant Condition - Remove redundant else statement.
			break;
		case ROTARY_VOL_UPDOWN:
			if (mode == INPUT_MODE) {
				(void)gpio_config(ROTARY_VOL_UP_GPIO, GPIO_FUNC(0)|GPIO_INPUT|GPIO_INPUTBUF_EN);
				(void)gpio_config(ROTARY_VOL_DOWN_GPIO, GPIO_FUNC(0)|GPIO_INPUT|GPIO_INPUTBUF_EN);
			} //CS : Redundant Condition - Remove redundant else statement.
			break;
		default:
			break;
	}
}

static uint8 get_up_pulse(uint8 channel) //QAC
{
	uint8 tmp = 0; //CS : uninitialized variable - Add initialized value

	if (channel == ROTARY_CH1) {
		tmp = gpio_get(ROTARY_CTRL_UP_GPIO);
	} else if (channel == ROTARY_CH2) {
		tmp = gpio_get(ROTARY_VOL_UP_GPIO);
	} else { // QAC : else
		tmp = 0xFF;
	}

	return tmp;
}

static uint8 get_down_pulse(uint8 channel) //QAC
{
	uint8 tmp = 0; //CS : uninitialized variable - Add initialized value

	if (channel == ROTARY_CH1) {
		tmp = gpio_get(ROTARY_CTRL_DOWN_GPIO);
	} else if (channel == ROTARY_CH2) {
		tmp = gpio_get(ROTARY_VOL_DOWN_GPIO);
	} else { // QAC : else
		tmp = 0xFF;
	}

	return tmp;
}

uint8 get_rotary_value(uint8 channel)
{
	uint8 ret = ROTARY_KEY_MAX;
	uint8 up_pulse, down_pulse;
	static uint8 old_up_pulse[ROTARY_CH_MAX] = {0, 0}; //QAC
	static uint8 old_down_pulse[ROTARY_CH_MAX] = {0, 0}; //QAC
	up_pulse = get_up_pulse(channel);
	down_pulse =  get_down_pulse(channel);

	if( channel < ROTARY_CH_MAX) //QAC : 21.18 : Dereference of an invalid pointer value
	{
		if ((up_pulse != (old_up_pulse[channel] & 0x01)) || (down_pulse != (old_down_pulse[channel] & 0x01))) {
			old_up_pulse[channel] = ((old_up_pulse[channel] << 0x01) | up_pulse) & 0x7;
			old_down_pulse[channel] = ((old_down_pulse[channel] << 0x01) | down_pulse) & 0x7;
			if (((old_up_pulse[channel] == 0x3) &&(old_down_pulse[channel] == 0x1)) ||
				/*((old_up_pulse[channel] == 0x1) &&(old_down_pulse[channel] == 0x4)) ||
				((old_up_pulse[channel] == 0x6) &&(old_down_pulse[channel] == 0x3)) ||*/ //a half rotation condition
				((old_up_pulse[channel] == 0x4)&& (old_down_pulse[channel] == 0x6))) { // UP
				if (channel == ROTARY_CH1) {
					#if (TCC_EVM_BD_VERSION >= TCC803x_BD_VER_0_1)
					if(rotary_key_pad_type == KEYPAD_ONLY_ROTARY)
					{
						ret = ROTARY_KEY_VOL_UP;
					}
					else
					{
						ret = ROTARY_KEY_CTRL_UP;
					}
					#else
					ret = ROTARY_KEY_CTRL_UP;
					#endif
				} else if(channel ==ROTARY_CH2) {
					#if (TCC_EVM_BD_VERSION >= TCC803x_BD_VER_0_1)
					if(rotary_key_pad_type == KEYPAD_ONLY_ROTARY)
					{
						ret = ROTARY_KEY_CTRL_UP;
					}
					else
					{
						ret = ROTARY_KEY_VOL_UP;
					}
					#else
					ret = ROTARY_KEY_VOL_UP;
					#endif
				} else { // QAC : else
					;
				}
			}
			else if (((old_up_pulse[channel] == 0x1) &&(old_down_pulse[channel] == 0x3)) ||
				/*((old_up_pulse[channel] == 0x4) &&(old_down_pulse[channel] == 0x1)) ||
				((old_up_pulse[channel] == 0x3) &&(old_down_pulse[channel] == 0x6)) ||*/ //a half rotation condition
				((old_up_pulse[channel] == 0x6)&& (old_down_pulse[channel] == 0x4))) { // DOWN
				if (channel == ROTARY_CH1) {
					#if (TCC_EVM_BD_VERSION >= TCC803x_BD_VER_0_1)
					if(rotary_key_pad_type == KEYPAD_ONLY_ROTARY)
					{
						ret = ROTARY_KEY_VOL_DOWN;
					}
					else
					{
						ret = ROTARY_KEY_CTRL_DOWN;
					}
					#else
					ret = ROTARY_KEY_CTRL_DOWN;
					#endif
				} else if(channel ==ROTARY_CH2) {
					#if (TCC_EVM_BD_VERSION >= TCC803x_BD_VER_0_1)
					if(rotary_key_pad_type == KEYPAD_ONLY_ROTARY)
					{
						ret = ROTARY_KEY_CTRL_DOWN;
					}
					else
					{
						ret = ROTARY_KEY_VOL_DOWN;
					}
					#else
					ret = ROTARY_KEY_VOL_DOWN;
					#endif
				} else { // QAC : else
					;
				}
			}
			else { // QAC : else
				;
			}
		}
	}
	else
	{
		ret = 0; //Error
	}
	return ret;
}

void rotary_initialize(void)
{
	// Initialize CTRL. Rotary
	set_port_mode(ROTARY_CTRL_UPDOWN, INPUT_MODE);

	// Initialize VOL. Rotary
	set_port_mode(ROTARY_VOL_UPDOWN, INPUT_MODE);

	#if (TCC_EVM_BD_VERSION >= TCC803x_BD_VER_0_1)
	//check key type
	rotary_key_pad_type = gpio_get(TCC_GPK(5));
	#endif
	// TODO :
}

