/****************************************************************************
 *   FileName    : HAL_Rotary.h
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

#ifndef __HAL_ROTARY_H__
#define __HAL_ROTARY_H__

typedef enum {
	INPUT_MODE = 0,
	OUTPUT_MODE
} GPIO_MODE;

typedef enum {
	ROTARY_KEY_CTRL_UP = 1,
	ROTARY_KEY_CTRL_DOWN,
	ROTARY_KEY_VOL_UP,
	ROTARY_KEY_VOL_DOWN,
	ROTARY_KEY_MAX
} ROTARY_KEY_TYPE;

typedef enum {
	ROTARY_CTRL_UPDOWN = 1,
	ROTARY_VOL_UPDOWN,
	ROTARY_MAX
} ROTARY_TYPE;

typedef enum {
	ROTARY_CH1 = 0,
	ROTARY_CH2,
	ROTARY_CH_MAX
} ROTARY_CH;

extern void rotary_initialize(void);
extern uint8 get_rotary_value(uint8 channel);
//extern uint8 get_up_pulse(uint8 channel); //QAC
//extern uint8 get_down_pulse(uint8 channel); //QAC
#endif

