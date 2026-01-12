/****************************************************************************
 *   FileName    : HAL_IlluminatePwmOut.c
 *   Description : HAL illuminate signal generator using pwm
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
#include "HAL_IlluminatePwmOut.h"
#include "pwm.h"
#include <gpio.h>

#ifdef USE_HAL_ILL_PWM_OUT
#define ILL_PWM_CH	2
static Hal_ILLPWMType HalILLPWM_Main;

#define ILL_PWM_GPIO_PORT_NUM		OSAL_BIT_27
#define ILL_PWM_GPIO_DAT *(volatile uint32 *)0x14200040UL //GPB 27
#define ILL_PWM_GPIO_DOE *(volatile uint32 *)0x14200044UL
#define ILL_PWM_GPIO_FN3 *(volatile uint32 *)0x1420007CUL 
#define ILL_PDM_PORT_CFG	*(volatile uint32 *)(0x16051000 + 0x58)

static void ILLPWM_SetPort(void);

static void ILLPWM_SetPort(void)
{

	(void)gpio_config(TCC_GPB(27), GPIO_FUNC(15)|GPIO_OUTPUT);
	//ILL_PWM_GPIO_FN3 |= 0x0000F000; //GFB[044]
	//ILL_PWM_GPIO_DOE |= ILL_PWM_GPIO_PORT_NUM;
	// PDM Output Port configuration
	ILL_PDM_PORT_CFG &= ~0x00FF0000;//clear PDMD_O PFB[044] d'
	ILL_PDM_PORT_CFG |= 0x002C0000;//set PDMD_O PFB[044] d'
}

int32 ILLPWM_Open(uint32 OPTIONS)
{
	int32 lRet;
	lRet = HAL_OK;
	//HalILLPWM_Main.gILLPWMStatus = HAL_DEVICE_ST_OPENED; // CS : Useless Assignment 

	if (OPTIONS  != NULL )
	{
		lRet = HAL_ERR_NOT_SUPPORTED;
	}
	else
	{
		HalILLPWM_Main.gILLPWMOpenOptions  = OPTIONS;
		HalILLPWM_Main.gILLPWMStatus = HAL_DEVICE_ST_OPENED;
		// set pwm out port
		ILLPWM_SetPort();
		// open driver
		(void) pwm_config(ILL_PWM_CH, ILL_PWM_INIT_DUTY_ns, ILL_PWM_START_PERIOD_ns);
	}

	return lRet;
}

int32 ILLPWM_Close(void)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalILLPWM_Main.gILLPWMStatus == HAL_DEVICE_ST_NO_OPEN )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		//if (lRet == HAL_OK) // CS : Redundant Condition 
		//{
			HalILLPWM_Main.gILLPWMStatus = HAL_DEVICE_ST_NO_OPEN;
			//close driver
			pwm_disable(ILL_PWM_CH);
		//}
	}

	return lRet;
}

int32 ILLPWM_Ioctl(uint32 OPT,  void* PAR1, void* PAR2, void* PAR3, void* PAR4)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalILLPWM_Main.gILLPWMStatus == HAL_DEVICE_ST_NO_OPEN )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		switch (OPT)
		{
			case HAL_IO_ILLPWM_SET_CONFIG:
				{
					uint32 duty_ns, period_ns;
					if ( (PAR1 != 0) && (PAR2 != 0))
					{
						OSAL_MemCopy(&duty_ns, PAR1,4);
						OSAL_MemCopy(&period_ns, PAR2,4);
						(void) pwm_config(ILL_PWM_CH, duty_ns, period_ns);
					}
					else
					{	
						lRet = HAL_ERR_BAD_PARAMETER;
					}
				}
				break;
			case HAL_IO_ILLPWM_ENABLE:
				pwm_enable(ILL_PWM_CH);
				HalILLPWM_Main.gILLPWMStatus = HAL_DEVICE_ST_ENABLED;
				break;
			case HAL_IO_ILLPWM_DISABLE:
				pwm_disable(ILL_PWM_CH);
				HalILLPWM_Main.gILLPWMStatus = HAL_DEVICE_ST_DISABLED;
				break;
				
			default:
				break;
		}
	}

	return lRet;
}
#endif

