/****************************************************************************
 *   FileName    : HAL_NVM.c
 *   Description : HAL_NVM device using Non Volatile Memory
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
*    2017/04/05     0.1            created                      bskim
*******************************************************************************/

#include <types.h>
#include <osal.h>
#include "HAL_API.h"
#include "HAL_devices.h"
#include "NVMManager.h"
#include "HAL_NVM.h"
#include "HAL_FRAM.h"

#ifdef USE_HAL_NVM

static Hal_NVMType HalNVM_Main;

int32 NVM_Open(uint32 OPTIONS) //QAC
{
	int32 lRet = HAL_OK;

	HalNVM_Main.gHALNVMOpenOptions = OPTIONS;
	
	if(OPTIONS == NVM_TYPE_FRAM) {
		HalNVM_Main.gHALNVMStatus = HAL_DEVICE_ST_OPENED;
	}
	else {
		lRet = HAL_ERR_BAD_PARAMETER;
	}

	return lRet;
}

int32 NVM_Read(uint8 *buff, uint32 size)
{
	int32 lRet = HAL_OK;

	return lRet;
}

int32 NVM_Write(const uint8 *buff, uint32 size)
{
	int32 lRet = HAL_OK;

	return lRet;
}

int32 NVM_Close(void)
{
	int32 lRet = HAL_OK;

	if (HalNVM_Main.gHALNVMStatus != HAL_DEVICE_ST_OPENED) {
		lRet = HAL_ERR_NOT_OPENED;
	} else {
		if (HalNVM_Main.gHALNVMOpenOptions == NVM_TYPE_FRAM) {
			HalNVM_Main.gHALNVMStatus = HAL_DEVICE_ST_NO_OPEN;
			//close driver
		} else {
			lRet = HAL_ERR_NOT_SUPPORTED;
		}
	}

	return lRet;
}

int32 NVM_Ioctl(uint32 OPT, void* PAR1, void* PAR2, void* PAR3, void* PAR4) //QAC
{
	int32 lRet = HAL_OK;
	int32 ret = FRAM_ERR_NONE;
	NVM_INFO* pNVMInfo = &(HalNVM_Main.NVMInfo);

	if (HalNVM_Main.gHALNVMStatus != HAL_DEVICE_ST_OPENED ) {
		lRet = HAL_ERR_NOT_OPENED;
	} else {
		switch (OPT)
		{
			case HAL_IO_NVM_INIT_NVM_INFO:
				{
					uint32 target = *(uint32 *)PAR1; //QAC

					if (target == NVM_TYPE_FRAM)
					{
						FRAM_INFO *pFramInfo = FRAM_GetFRAMInfo();

						ret = FRAM_Init();
						if(ret == FRAM_ERR_NONE) {
							pNVMInfo->blockSize = pFramInfo->blockSize;
							pNVMInfo->totalBlockCount = pFramInfo->totalBlockCount;
							pNVMInfo->totalSize = pFramInfo->totalSize;
							pNVMInfo->remainSize = 0;
							pNVMInfo->usedSize = 0;
							pNVMInfo->currentAddr = 0;
							pNVMInfo->target = 0;
						} else {
							lRet = HAL_ERR_DEVICE_NOT_FOUND;
						}
					} else {
						lRet = HAL_ERR_NOT_SUPPORTED;
					}
				}
				break;

			case HAL_IO_NVM_READ:
				{
					uint16 addr = *( uint16 *)PAR1; //QAC
					uint8* buffer = (uint8 *)PAR2;
					uint32 size = *( uint32 *)PAR3; //QAC
					
					if ((addr < pNVMInfo->totalSize) && (buffer != 0) && (size != 0)) {
						if(HalNVM_Main.gHALNVMOpenOptions == NVM_TYPE_FRAM) {
							ret = FRAM_ReadBytes(addr, buffer, size);
							if (ret != FRAM_ERR_NONE) {
								lRet = HAL_ERR_HAL_DEV;
							}
						} else {
							lRet = HAL_ERR_NOT_SUPPORTED;
						}
					} else {
						lRet = HAL_ERR_BAD_PARAMETER;
					}
				}
				break;
				
			case HAL_IO_NVM_WRITE:
				{
					uint16 addr = *( uint16 *)PAR1; //QAC
					uint8* buffer = (uint8 *)PAR2;
					uint32 size = *( uint32 *)PAR3; //QAC
					
					if ((addr < pNVMInfo->totalSize) && (buffer != 0) && (size != 0)) {
						if(HalNVM_Main.gHALNVMOpenOptions == NVM_TYPE_FRAM) {
							ret = FRAM_WriteBytes(addr, buffer, size);
							if (ret != FRAM_ERR_NONE) {
								lRet = HAL_ERR_HAL_DEV;
							}
						} else {
							lRet = HAL_ERR_NOT_SUPPORTED;
						}
					} else {
						lRet = HAL_ERR_BAD_PARAMETER;
					}
				}
				break;

			default:
				lRet = HAL_ERR_NOT_SUPPORTED;
				break;
		}
	}

	return lRet;
}

#endif //USE_HAL_NVM
