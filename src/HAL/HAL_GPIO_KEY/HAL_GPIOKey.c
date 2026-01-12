/****************************************************************************
 *   FileName    : HAL_GPIOKey.c
 *   Description : HAL ROTARY key device using GPIO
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
*    2017/02/20     0.1            created                      bskim
*******************************************************************************/

#include <types.h>
#include <osal.h>
#include "HAL_API.h"
#include "HAL_devices.h"
#include "HAL_GPIOKey.h"
#include "HAL_Rotary.h" // QAC : extern rotary_initialize
//#include "tcc_adc_event.h"

#ifdef USE_HAL_GPIO_KEY
static Hal_GPIOKeyType HalGPIOKey_Main;
int32 GPIOKey_Open(uint32 OPTIONS)
{
	int32 lRet;
	lRet = HAL_OK;
	HalGPIOKey_Main.gHALGPIOKeyStatus = HAL_DEVICE_ST_NO_OPEN; //CS : Useless Assignment - Modify initial value

	if (OPTIONS  != NULL )
	{
		lRet = HAL_ERR_NOT_SUPPORTED;
	}
	else
	{
		HalGPIOKey_Main.gHALGPIOOpenOptions  = OPTIONS;
		HalGPIOKey_Main.gHALGPIOKeyStatus = HAL_DEVICE_ST_OPENED;

		rotary_initialize();
		// open driver
	}

	return lRet;
}

int32 GPIOKey_Read(uint8 *buff, uint32 size)
{
	int32 lRet;
	int32 ret_key = -1;

	lRet = HAL_OK;

	if (HalGPIOKey_Main.gHALGPIOKeyStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		if ( buff !=0)
		{
			OSAL_MemCopy(buff, &ret_key, size);
		}
		else
		{
			lRet = HAL_ERR_BAD_PARAMETER;
		}
	}

	return lRet;
}

int32 GPIOKey_Close(void)
{
	int32 lRet;

	if (HalGPIOKey_Main.gHALGPIOKeyStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		//CS : Redundant Condition - Remove redundant if statement.
		HalGPIOKey_Main.gHALGPIOKeyStatus = HAL_DEVICE_ST_NO_OPEN;
		//close driver
		lRet = HAL_OK;
	}

	return lRet;
}

int32 GPIOKey_Ioctl(uint32 OPT, void* PAR1, void* PAR2, void* PAR3, void* PAR4)
{
	int32 lRet;
	uint8 ch, value;

	lRet = HAL_OK;

	if (HalGPIOKey_Main.gHALGPIOKeyStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		switch (OPT)
		{
			case HAL_IO_GPIOKEY_READ:
				{
					ch = *( uint8 *)PAR1;
					value = get_rotary_value(ch);
					*(uint8*)PAR3 = value;
				}
				break;
			default:
				break;
		}
	}

	return lRet;
}
#endif
