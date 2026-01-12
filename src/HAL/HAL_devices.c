/****************************************************************************
 *   FileName    : HAL_devices.c
 *   Description : Register HAL devices to HAL object list.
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
#include <HAL_API.h>
#include <HAL_devices.h>

#include "HAL_TIMER/HAL_Timer.h"
#ifdef USE_HAL_CONSOLE
#include "HAL_CONSOLE/HAL_Console.h"
#endif
#ifdef USE_HAL_ADC_KEY
#include "HAL_ADC_KEY/HAL_ADCKey.h"
#endif
#ifdef USE_HAL_GPIO_KEY
#include "HAL_GPIO_KEY/HAL_GPIOKey.h"
#endif
#ifdef USE_HAL_ILL_PWM_OUT
#include "HAL_ILL_PWM_OUT/HAL_IlluminatePwmOut.h"
#endif
#ifdef USE_HAL_SPEED_PWM_OUT
#include "HAL_SPEED_PWM_OUT/HAL_SpeedPwmOut.h"
#endif
#ifdef USE_HAL_ILL_INPUT_CAPTURE
#include "HAL_ILL_INPUT_CAPTURE/HAL_IlluminateInputCapture.h"
#endif
#ifdef USE_HAL_SPEED_INPUT_CAPTURE
#include "HAL_SPEED_INPUT_CAPTURE/HAL_SpeedInputCapture.h"
#endif
#ifdef USE_HAL_CODEC
#include "HAL_CODEC/HAL_CODEC.h"
#endif
#ifdef USE_HAL_POWER_MANAGER
#include "HAL_POWER_MANAGER/HAL_PowerManager.h"
#endif
#ifdef USE_HAL_NVM
#include "HAL_NVM/HAL_NVM.h"
#endif
#ifdef USE_HAL_VEHICLE_SIGNAL
#include "HAL_VEHICLE_SIGNAL/HAL_VehicleSignal.h"
#endif
#ifdef USE_HAL_IPC_CA53
#include "HAL_IPC/HAL_IPC_CA53.h"
#endif
#ifdef USE_HAL_IPC_CA7
#include "HAL_IPC/HAL_IPC_CA7.h"
#endif
#ifdef USE_HAL_IPC_CM4
#include "HAL_IPC/HAL_IPC_CM4.h"
#endif
/*
uint32 HAL_GetMaxId(void) {
	return HAL_MAX_ID;
}
*/

void	HAL_InitializeDevices(void)
{
	static const HAL_DEV_FUNCS HAL_DEVICE_FUNCTIONS_TABLE[HAL_MAX_ID] =
	{
		{/*HAL_TIMER*/
			Timer_Open,
			0,
			0,
			Timer_Close,
			Timer_Ioctl
		},
		#ifdef USE_HAL_POWER_MANAGER
		{
			PowerManager_Open,
			PowerManager_Read,
			0,
			PowerManager_Close,
			PowerManager_Ioctl
		},
		#endif
		#ifdef USE_HAL_ADC_KEY
		{
			ADCKey_Open,
			ADCKey_Read,
			0,
			ADCKey_Close,
			ADCKey_Ioctl
		},
		#endif
		#ifdef USE_HAL_GPIO_KEY
		{
			GPIOKey_Open,
			GPIOKey_Read,
			0,
			GPIOKey_Close,
			GPIOKey_Ioctl
		},
		#endif
		#ifdef USE_HAL_ILL_PWM_OUT
		{
			ILLPWM_Open,
			0,
			0,
			ILLPWM_Close,
			ILLPWM_Ioctl
		},
		#endif
		#ifdef USE_HAL_SPEED_PWM_OUT
		{
			SPEEDPWM_Open,
			0,
			0,
			SPEEDPWM_Close,
			SPEEDPWM_Ioctl
		},
		#endif
		#ifdef USE_HAL_ILL_INPUT_CAPTURE
		{
			ILLCAPTURE_Open,
			ILLCAPTURE_Read,
			0,
			ILLCAPTURE_Close,
			ILLCAPTURE_Ioctl
		},
		#endif
		#ifdef USE_HAL_SPEED_INPUT_CAPTURE
		{
			SPEEDCAPTURE_Open,
			SPEEDCAPTURE_Read,
			0,
			SPEEDCAPTURE_Close,
			SPEEDCAPTURE_Ioctl
		},
		#endif
		#ifdef USE_HAL_CONSOLE
		{
			Console_Open,
			Console_Read,
			Console_Write,
			Console_Close,
			Console_Ioctl
		},
		#endif
		#ifdef USE_HAL_CODEC
		{
			CODEC_Open,
			CODEC_Read,
			CODEC_Write,
			CODEC_Close,
			CODEC_Ioctl
		},
		#endif
		#ifdef USE_HAL_NVM
		{
			NVM_Open,
			NVM_Read,
			NVM_Write,
			NVM_Close,
			NVM_Ioctl
		},
		#endif
		#ifdef USE_HAL_VEHICLE_SIGNAL
		{
			VehicleSignal_Open,
			0,
			0,
			VehicleSignal_Close,
			VehicleSignal_Ioctl
		},
		#endif
		#ifdef USE_HAL_IPC_CA53
		{
			IPCCA53_Open,
			IPCCA53_Read,
			IPCCA53_Write,
			IPCCA53_Close,
			IPCCA53_Ioctl
		},
		#endif
		#ifdef USE_HAL_IPC_CA7
		{
			IPCCA7_Open,
			IPCCA7_Read,
			IPCCA7_Write,
			IPCCA7_Close,
			IPCCA7_Ioctl
		},
		#endif
		#ifdef USE_HAL_IPC_CM4
		{
			IPCCM4_Open,
			IPCCM4_Read,
			IPCCM4_Write,
			IPCCM4_Close,
			IPCCM4_Ioctl
		},
		#endif
	};
	uint32 i;
	
	for (i = 0; i <HAL_MAX_ID; i++) {
		HAL_InitHALObject(i, &HAL_DEVICE_FUNCTIONS_TABLE[i]);
	}
}

