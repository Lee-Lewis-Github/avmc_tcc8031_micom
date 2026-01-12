/****************************************************************************
 *   FileName    : HAL_SpeedPwmOut.c
 *   Description : HAL speed signal generator using pwm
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
/******************************************************************************
*  yyyy/mm/dd     ver            descriptions                Author
*	---------	--------   ---------------       -----------------
*    2016/10/31     0.1            created                      hskim
*******************************************************************************/
#include <types.h>
#include <osal.h>
#include "HAL_API.h"
#include "HAL_devices.h"
#include "HAL_SpeedPwmOut.h"
#include "pwm.h"
#include <gpio.h>

#ifdef USE_HAL_SPEED_PWM_OUT
static Hal_SPEEDPWMType HalSPEEDPWM_Main;
#define SPEED_PWM_CH	3 //PDMD_O

#define SPEED_PWM_GPIO_PORT_NUM		OSAL_BIT_06
#define SPEED_PWM_GPIO_DAT *(volatile uint32 *)0x14200400UL //H06
#define SPEED_PWM_GPIO_DOE *(volatile uint32 *)0x14200404UL
#define SPEED_PWM_GPIO_FN0 *(volatile uint32 *)0x14200430UL 
#define SPEED_PDM_PORT_CFG	*(volatile uint32 *)(0x16051000 + 0x58)

static void SPEEDPWM_SetPort(void);

static void SPEEDPWM_SetPort(void)
{
	(void)gpio_config(TCC_GPH(6), GPIO_FUNC(15)|GPIO_OUTPUT);
	//SPEED_PWM_GPIO_FN0 |= 0x0F000000; //GFB[189]
	//SPEED_PWM_GPIO_DOE |= SPEED_PWM_GPIO_PORT_NUM;
	// PDM Output Port configuration
	SPEED_PDM_PORT_CFG &= ~0xFF000000;//clear PDMD_O PFB[189] d'
	SPEED_PDM_PORT_CFG |= 0xBD000000;//set PDMD_O PFB[189] d'
}

int32 SPEEDPWM_Open(uint32 OPTIONS)
{
	int32 lRet;
	lRet = HAL_OK;
	//HalSPEEDPWM_Main.gSPEEDPWMStatus = HAL_DEVICE_ST_OPENED; // CS : Useless Assignment 

	if (OPTIONS  != NULL )
	{
		lRet = HAL_ERR_NOT_SUPPORTED;
	}
	else
	{
		HalSPEEDPWM_Main.gSPEEDPWMOpenOptions  = OPTIONS;
		HalSPEEDPWM_Main.gSPEEDPWMStatus = HAL_DEVICE_ST_OPENED;
		// open driver
		// set pwm out port
		SPEEDPWM_SetPort();
		// open driver
		(void) pwm_config(SPEED_PWM_CH, SPEED_PWM_INIT_DUTY_ns, SPEED_PWM_START_PERIOD_ns);
	}
	return lRet;
}

int32 SPEEDPWM_Close(void)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalSPEEDPWM_Main.gSPEEDPWMStatus == HAL_DEVICE_ST_NO_OPEN )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		//if (lRet == HAL_OK) // CS : Redundant Condition 
		//{
			HalSPEEDPWM_Main.gSPEEDPWMStatus = HAL_DEVICE_ST_NO_OPEN;
			//close driver
			pwm_disable(SPEED_PWM_CH);
		//}
	}

	return lRet;
}

int32 SPEEDPWM_Ioctl(uint32 OPT,  void* PAR1, void* PAR2, void* PAR3, void* PAR4)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalSPEEDPWM_Main.gSPEEDPWMStatus == HAL_DEVICE_ST_NO_OPEN )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		switch (OPT)
		{
			case HAL_IO_SPEEDPWM_SET_CONFIG:
				{
					uint32 duty_ns, period_ns;
					if ( (PAR1 != 0) && (PAR2 != 0))
					{
						OSAL_MemCopy(&duty_ns, PAR1,4);
						OSAL_MemCopy(&period_ns, PAR2,4);
						(void) pwm_config(SPEED_PWM_CH, duty_ns, period_ns);
					}
					else
					{	
						lRet = HAL_ERR_BAD_PARAMETER;
					}
				}
				break;
			case HAL_IO_SPEEDPWM_ENABLE:
				pwm_enable(SPEED_PWM_CH);
				HalSPEEDPWM_Main.gSPEEDPWMStatus = HAL_DEVICE_ST_ENABLED;
				break;
			case HAL_IO_SPEEDPWM_DISABLE:
				pwm_disable(SPEED_PWM_CH);
				HalSPEEDPWM_Main.gSPEEDPWMStatus = HAL_DEVICE_ST_DISABLED;
				break;
				
			default:
				break;		
		}
	}

	return lRet;
}
#endif
