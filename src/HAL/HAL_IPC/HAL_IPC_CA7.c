/****************************************************************************
 *   FileName    : HAL_IPC.c
 *   Description : HAL IPC device using mailbox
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
*    2018/06/26     0.1            created                      bskim
*******************************************************************************/
#include <types.h>
#include <osal.h>
#include "tcc_ipc_typedef.h"
#include "tcc_ipc.h"
#include "HAL_API.h"
#include "HAL_devices.h"
#include "HAL_IPC.h"
#include "HAL_IPC_CA7.h"
#include "tcc_ipc_buffer.h"
#include "tcc_ipc_os.h"
#include "bsp_int.h"

#include "tcc_ipc_mbox.h"
#include "tcc_ipc_cmd.h"
#include "tcc_ipc_ctl.h"
#include "debug.h"

#ifdef USE_HAL_IPC_CA7

//#define IPCCA7_DEBUG
#ifdef IPCCA7_DEBUG
#define IPCCA7_DBG(fmt, args...)   printf(fmt, ## args)
#else
#define IPCCA7_DBG(fmt, args...)   do {} while(0)
#endif

static Hal_IPCCA7Type HalIPCCA7_Main;
//IpcHandler 	gIPCHandler;

int32 IPCCA7_Open(uint32 OPTIONS)
{
	int32 lRet;
	int32 ret;
	
	OSAL_SR_ALLOC();
	
	OSAL_CRITICAL_ENTER();
	gIPCHandler[IPC_CH_CA7_NS].ipcOption.isBlock = (uint32)(OPTIONS & IPC_O_BLOCK_MASK);
	gIPCHandler[IPC_CH_CA7_NS].ipcOption.isAck = (uint32)((OPTIONS & IPC_O_ACK_MASK) >> 8);
	
	if(HalIPCCA7_Main.gHALIPCCA7IsOpen == 0)
	{
		lRet = HAL_OK;
	}
	else
	{
		lRet = HAL_ERR_OPENED_ALREADY;
	}
	OSAL_CRITICAL_EXIT();

	if(lRet == HAL_OK)
	{
		ipc_struct_init(IPC_CH_CA7_NS, &gIPCHandler[IPC_CH_CA7_NS]);

		// open driver
		ret = ipc_initialize(IPC_CH_CA7_NS, INT_LEVEL_8);
		if(ret == IPC_SUCCESS)
		{
			HalIPCCA7_Main.gHALIPCCA7Status = HAL_DEVICE_ST_OPENED;
			
			OSAL_CRITICAL_ENTER();
			HalIPCCA7_Main.gHALIPCCA7CallCount = 0;
			HalIPCCA7_Main.gHALIPCCA7IsOpen = 1;
			OSAL_CRITICAL_EXIT();
		}
		else
		{
			lRet = HAL_ERR_HAL_DEV;
		}
	}

	return lRet;
}

int32 IPCCA7_Read(uint8 *buff, uint32 size)
{
	int32 lRet;
	uint32 isOpen;
	
	lRet = HAL_OK;

	if (HalIPCCA7_Main.gHALIPCCA7Status != HAL_DEVICE_ST_OPENED)
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		if (buff !=0)
		{
			OSAL_SR_ALLOC();

			OSAL_CRITICAL_ENTER();
			isOpen = HalIPCCA7_Main.gHALIPCCA7IsOpen;
			HalIPCCA7_Main.gHALIPCCA7CallCount++;
			OSAL_CRITICAL_EXIT();

			if(isOpen == 1)
			{
				lRet = ipc_read(IPC_CH_CA7_NS, buff, size, gIPCHandler[IPC_CH_CA7_NS].ipcOption.isBlock);
			}
			else
			{
				lRet = HAL_ERR_NOT_INITIALIZED;
			}

			OSAL_CRITICAL_ENTER();
			HalIPCCA7_Main.gHALIPCCA7CallCount--;
			OSAL_CRITICAL_EXIT();
		}
		else
		{
			lRet = HAL_ERR_BAD_PARAMETER;
		}
	}

	return lRet;
}

int32 IPCCA7_Write(const uint8 *buff, uint32 size)
{
	int32 lRet;
	uint32 isOpen;
	
	lRet = HAL_OK;

	if (HalIPCCA7_Main.gHALIPCCA7Status != HAL_DEVICE_ST_OPENED)
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		OSAL_SR_ALLOC();

		OSAL_CRITICAL_ENTER();
		isOpen = HalIPCCA7_Main.gHALIPCCA7IsOpen;
		HalIPCCA7_Main.gHALIPCCA7CallCount++;
		OSAL_CRITICAL_EXIT();

		if(isOpen == 1)
		{
			lRet = HAL_ERR_NOT_SUPPORTED;
		}
		else
		{
			lRet = HAL_ERR_NOT_INITIALIZED;
		}

		OSAL_CRITICAL_ENTER();
		HalIPCCA7_Main.gHALIPCCA7CallCount--;
		OSAL_CRITICAL_EXIT();
	}

	return lRet;
}

int32 IPCCA7_Close(void)
{
	int32 lRet;
	uint32 isOpen;
	uint32 callCount;

	lRet = HAL_OK;

	if (HalIPCCA7_Main.gHALIPCCA7Status != HAL_DEVICE_ST_OPENED)
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		OSAL_SR_ALLOC();
		
		HalIPCCA7_Main.gHALIPCCA7Status = HAL_DEVICE_ST_NO_OPEN;
		
		//close driver
		OSAL_CRITICAL_ENTER();
		isOpen = HalIPCCA7_Main.gHALIPCCA7IsOpen;
		callCount = HalIPCCA7_Main.gHALIPCCA7CallCount;
		OSAL_CRITICAL_EXIT();

		if((isOpen == 1 ) &&(callCount ==0))
		{
			ipc_release(IPC_CH_CA7_NS);
			OSAL_CRITICAL_ENTER();
			HalIPCCA7_Main.gHALIPCCA7IsOpen = 0;
			OSAL_CRITICAL_EXIT();
		}
		else if (callCount !=0)
		{
			lRet = HAL_ERR_DEVICE_BUSY;
		}
		else
		{
			lRet = HAL_ERR_HAL_DEV;
		}
	}

	return lRet;
}

int32 IPCCA7_Ioctl(uint32 OPT, void* PAR1, void* PAR2, void* PAR3, void* PAR4) //QAC
{
	int32 lRet;
	uint32 isOpen;
	int32 ret;
	
	lRet = HAL_OK;

	if (HalIPCCA7_Main.gHALIPCCA7Status != HAL_DEVICE_ST_OPENED)
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		OSAL_SR_ALLOC();

		OSAL_CRITICAL_ENTER();
		isOpen = HalIPCCA7_Main.gHALIPCCA7IsOpen;
		HalIPCCA7_Main.gHALIPCCA7CallCount++;
		OSAL_CRITICAL_EXIT();

		if(isOpen == 1)
		{
			switch (OPT)
			{
				case IOCTL_IPC_WRITE:
					{
						if((PAR1 != NULL) && (PAR2 != NULL))
						{
							const uint32 *cmd = (const uint32 *)PAR1;
							const uint8 *buff = (const uint8 *)PAR2;
							const uint32 size = *((const uint32 *)PAR3);

							ret = ipc_write(IPC_CH_CA7_NS, cmd, buff, size);
							if(ret < IPC_SUCCESS) {
								lRet = HAL_ERR_HAL_DEV;
							}
						}
						else
						{
							lRet = HAL_ERR_BAD_PARAMETER;
						}
					}
					break;
				case IOCTL_IPC_READ:
					break;
				case IOCTL_IPC_SET_PARAM:
					{
						if((PAR1 != NULL) && (PAR2 != NULL))
						{
							const uint32 vTime = *((const uint32 *)PAR1); //QAC
							const uint32 vMin = *((const uint32 *)PAR2); //QAC

							ipc_common_lock(IPC_CH_CA7_NS);
							gIPCHandler[IPC_CH_CA7_NS].setParam.vTime = vTime;
							gIPCHandler[IPC_CH_CA7_NS].setParam.vMin = vMin;
							ipc_common_unlock(IPC_CH_CA7_NS);
						}
						else
						{
							lRet = HAL_ERR_BAD_PARAMETER;
						}
					}
					break;
				case IOCTL_IPC_GET_PARAM:
					{
						if((PAR1 != NULL) && (PAR2 != NULL))
						{
							uint32 * vTime = (uint32 *)PAR1; //QAC
							uint32 * vMin = (uint32 *)PAR2; //QAC
							
							ipc_common_lock(IPC_CH_CA7_NS);
							*vTime = gIPCHandler[IPC_CH_CA7_NS].setParam.vTime;
							*vMin = gIPCHandler[IPC_CH_CA7_NS].setParam.vMin;
							ipc_common_unlock(IPC_CH_CA7_NS);
						}
						else
						{
							lRet = HAL_ERR_BAD_PARAMETER;
						}
					}
					break;
				case IOCTL_IPC_PING_TEST:
					{
						tcc_ipc_ping_info pingInfo;

						pingInfo.pingResult = IPC_PING_ERR_INIT;
						pingInfo.sendByte =0;
						pingInfo.responseTime =0;
						pingInfo.compareResult = 0;	//codesonar
						(void)ipc_ping_test(IPC_CH_CA7_NS, &pingInfo);
						
						if(pingInfo.pingResult == IPC_SUCCESS)
						{
							IPCCA7_DBG("IPC CA7 result value : %d\n", pingInfo.pingResult);
							IPCCA7_DBG("IPC CA7 response time : %d\n", pingInfo.responseTime);
						}
						else
						{
							lRet = HAL_ERR_HAL_DEV;
						}
					}
					break;
				case IOCTL_IPC_ISREADY:
					{
						if(PAR1 != NULL)
						{
							uint32 * isReady = (uint32 *)PAR1; //QAC

							if(gIPCHandler[IPC_CH_CA7_NS].ipcStatus < IPC_READY)
							{
								*isReady = 0;
							}
							else
							{
								*isReady = 1;
							}
						}
						else
						{
							lRet = HAL_ERR_BAD_PARAMETER;
						}
					}
					break;

				default:
					{
						lRet = HAL_ERR_BAD_PARAMETER;
					}
					break;
			}
		}
		else
		{
			lRet = HAL_ERR_NOT_INITIALIZED;
		}

		OSAL_CRITICAL_ENTER();
		HalIPCCA7_Main.gHALIPCCA7CallCount--;
		OSAL_CRITICAL_EXIT();
	}

	return lRet;
}
#endif
