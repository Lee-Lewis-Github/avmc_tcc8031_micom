/****************************************************************************
 *   FileName    : NVMManager.c
 *   Description : NVM Application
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
#include <types.h>
#include <osal.h>
#include "HAL_API.h"
#include "HAL_devices.h"
#include "NVMManager.h"
#include "HAL_NVM.h"

#if (SERVICE_NVMMANAGER_EN == 1u)

static NVMM_INFO NVMManager;

static int32 NVMM_InitNVMInfo(uint32 target);

int32 NVMM_Init(uint32 target)
{
	int32 ret = NVMM_ERR_INVALID_PARAM;

	switch(target)
	{
		case NVM_TYPE_FRAM:
			{
				NVMManager.target = NVM_TYPE_FRAM;
			
				NVMManager.NVMHalHandle = HAL_Open(HAL_NVM, NVM_TYPE_FRAM);
				if (NVMManager.NVMHalHandle != 0) {
					ret = NVMM_InitNVMInfo(NVM_TYPE_FRAM); /* init variables */
					NVMManager.currentState = NVMM_STATE_IDLE;
				} else {
					ret = NVMM_ERR_INITIALIZE_FAIL;
				}
			}
			break;

		default:
			break;
	}
	
	return ret;	
}

int32 NVMM_Read(uint16 addr, uint8* buffer, uint32 size)
{
	int32 ret = NVMM_ERR_INVALID_PARAM;
	int32 halRet;

	switch(NVMManager.target)
	{
		case NVM_TYPE_FRAM:
			{
				halRet = HAL_Ioctl(NVMManager.NVMHalHandle, HAL_IO_NVM_READ, &addr, buffer, &size, 0);
				if(halRet == HAL_OK) {
					ret = NVMM_ERR_NONE;
				} else {
					ret = NVMM_ERR_READ_FAIL;
				}
			}
			break;
			
		default:
			break;
	}

	return ret;
}

int32 NVMM_Write(uint16 addr, uint8* buffer, uint32 size)
{
	int32 ret = NVMM_ERR_INVALID_PARAM;
	int32 halRet;
	
	switch(NVMManager.target)
	{
		case NVM_TYPE_FRAM:
			{
				halRet = HAL_Ioctl(NVMManager.NVMHalHandle, HAL_IO_NVM_WRITE, &addr, (void* )buffer, &size, 0);
				if(halRet == HAL_OK) {
					ret = NVMM_ERR_NONE;
				} else {
					ret = NVMM_ERR_WRITE_FAIL;
				}
			}
			break;
			
		default:
			break;
	}
	
	return ret;
}

int32 NVMM_Deinit(uint32 target)
{
	return 0;
}

static int32 NVMM_InitNVMInfo(uint32 target)
{
	//NVM_INFO NVMInfo;//warning. unused variable
	int32 ret;
	int32 halRet;
	
	halRet = HAL_Ioctl(NVMManager.NVMHalHandle, HAL_IO_NVM_INIT_NVM_INFO, &target, 0, 0, 0);

	if(halRet == HAL_OK) {
		ret = NVMM_ERR_NONE;
	} else {
		ret = NVMM_ERR_INITIALIZE_FAIL;
	}

	return ret;
}
#endif
