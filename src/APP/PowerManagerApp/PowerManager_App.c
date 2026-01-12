/****************************************************************************
 *   FileName    : PowerManager_App.c
 *   Description : Power Management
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
#include <app_cfg.h>

#if (POWERMANAGER_APP == 1)
#include <types.h>
#include <osal.h>
#include "HAL_PowerManager.h"
#include "debug.h"
#include <HAL_API.h>
#include <HAL_devices.h>
#include "PowerManager_App.h"
#include "HAL_IPC.h"
#include "tcc_ipc_protocol.h"
#include "tcc_pmgpio.h"
#include "HAL_NVM.h"
#include "NVMManager.h"

//#define PM_APP_DEBUG
#ifdef PM_APP_DEBUG
#define PM_APP_DEBUG(fmt, args...)	printf(fmt, ## args)
#else
#define PM_APP_DEBUG(fmt, args...)	do {} while(0)
#endif

#ifndef __GNU_C__
#define __func__ __FUNCTION__
#endif

static HAL_HANDLE PowerManagerHalHandle;

static void PowerManagerApp_IPC_CBFunc(uint16 cmd2, const uint8 *data, uint16 length);
static void PowerManagerAppTask(void *p_arg);

static void PowerManagerApp_IPC_CBFunc(uint16 cmd2, const uint8 *data, uint16 length)
{
	uint8 pwrDnstatus;
#if (SERVICE_NVMMANAGER_EN == 1u)	//Compile Warning
	int32 ret;
#endif

	switch (cmd2)
	{
		case PWR_ACC_OFF:
			{
				PM_APP_DEBUG("%s, Receive IPC message - ACC OFF\n", __func__);
				#if (SERVICE_NVMMANAGER_EN == 1u)
				ret = NVMM_Init(NVM_TYPE_FRAM);
				if(ret == NVMM_ERR_NONE) {
					(void) NVMM_Write(NVMM_ITEM_PWR, (uint8*)NVMM_ITEM_PWR_BODY_ACC, NVMM_ITEM_PWR_SIZE);//Compile Warning
				}
				#endif
				pwrDnstatus = PM_PWRDN_ACC_OFF;
				(void) HAL_Ioctl(PowerManagerHalHandle, HAL_IO_PM_ENTER_POWERDOWN, &pwrDnstatus, 0, 0, 0);
			}
			break;

		case PWR_BU_OFF:
			{
				PM_APP_DEBUG("%s, Receive IPC message - BU OFF\n", __func__);
				#if (SERVICE_NVMMANAGER_EN == 1u)
				ret = NVMM_Init(NVM_TYPE_FRAM);
				if(ret == NVMM_ERR_NONE) {
					(void) NVMM_Write(NVMM_ITEM_PWR, (uint8*)NVMM_ITEM_PWR_BODY_BATT, NVMM_ITEM_PWR_SIZE);
				}
				#endif
				pwrDnstatus = PM_PWRDN_BU_OFF;
				(void) HAL_Ioctl(PowerManagerHalHandle, HAL_IO_PM_ENTER_POWERDOWN, &pwrDnstatus, 0, 0, 0);
			}
			break;

#if defined(FEATURE_PWDN_SOURCE_EXTERNAL) //QAC
		case PWR_EXT_SRC:
			{
				PM_APP_DEBUG("%s, Receive IPC message - External Source\n", __func__);
				pwrDnstatus = PM_PWRDN_EXT_SRC;
				(void) HAL_Ioctl(PowerManagerHalHandle, HAL_IO_PM_ENTER_POWERDOWN, &pwrDnstatus, 0, 0, 0);
			}
			break;
			
		case PWR_BOOT_REASON:
			{
				uint8 boot_reason;
				int32 ipc_ret;

				PM_APP_DEBUG("%s, Receive IPC message - Boot reason information\n", __func__);

				boot_reason = checkBootReason();

				PM_APP_DEBUG("%s, Send IPC message - Boot reason information\n", __func__);
				ipc_ret = tcc_ipc_send_packet(IPC_SVC_CH_MAIN, (uint16)TCC_IPC_CMD_PWR, (uint16)PWR_BOOT_REASON, &boot_reason, sizeof(uint8));
			}
			break;
#endif

		default:
			break;
	}
}

static void PowerManagerAppTask(void *p_arg)
{
#if (FEATURE_PWDN_WAIT == 1)//Compile Warning
	uint8 pwrDnType = 0;
	int32 halRet;
	uint8 enterPwdDn = false;
#endif

	while (1u)
	{
		if (PowerManagerHalHandle != 0)
		{
#if (FEATURE_PWDN_WAIT == 1)
			int32 ipc_ret;

			halRet = HAL_Ioctl(PowerManagerHalHandle, HAL_IO_PM_GET_POWERDOWN_STATUS, 0, 0, &pwrDnType, 0);
			if ((halRet == HAL_OK) && (pwrDnType != PM_PWRDN_NO) && (enterPwdDn == false)) {
				if (pwrDnType == PM_PWRDN_ACC_OFF) {
					enterPwdDn = true;
					(void) HAL_Ioctl(PowerManagerHalHandle, HAL_IO_PM_ENTER_POWERDOWN, &pwrDnType, 0, 0, 0);
				} else if (pwrDnType == PM_PWRDN_BU_OFF) {
					enterPwdDn = true;
					(void) HAL_Ioctl(PowerManagerHalHandle, HAL_IO_PM_ENTER_POWERDOWN, &pwrDnType, 0, 0, 0);
				} else {
					PM_APP_DEBUG("%s, unknown power down type!\n", __func__);
				}
			}
#endif
		}
		else
		{
			PM_APP_DEBUG("%s, Power Manager  HAL Open Error!\n", __func__);
		}
		
		OSAL_TaskDelay(10);
	}
}

void PowerManagerAppTaskCreate(void)
{	
	static uint32 PowerManagerAppTaskID; 
	static uint32 PowerManagerAppTaskStk[POWER_MANAGER_APP_TASK_STK_SIZE];
	uint8 pwrDnWaitMode = FEATURE_PWDN_WAIT;
	uint32 pwrDnWaitTime =  PWDN_WAIT_TIME;

	PowerManagerHalHandle = HAL_Open(HAL_POWER_MANAGER, 0);

	(void) HAL_Ioctl(PowerManagerHalHandle, HAL_IO_PM_SET_POWERDOWN_WAIT_INFO, &pwrDnWaitMode, &pwrDnWaitTime, 0, 0);
	
	(void) HAL_Ioctl(PowerManagerHalHandle, HAL_IO_PM_SET_INTERRUPT, 0, 0, 0, 0); // Register to interrupt handler

	//tcc_ipc_register_cb_func(TCC_IPC_CMD_PWR, (tcc_ipc_call_back *)PowerManagerApp_IPC_CBFunc, NULL, NULL); //for IPC

	(void) OSAL_TaskCreate(&PowerManagerAppTaskID, (const uint8 *)"PowerManagerAppTask", (OSAL_TASK_PTR)PowerManagerAppTask, 
						(const void *)&PowerManagerAppTaskStk[0], POWER_MANAGER_APP_TASK_STK_SIZE, POWER_MANAGER_APP_TASK_PRIO, 0);
}
#endif
