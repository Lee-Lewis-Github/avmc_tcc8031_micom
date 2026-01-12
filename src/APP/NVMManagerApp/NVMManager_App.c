/****************************************************************************
 *   FileName    : NVMManager_App.c
 *   Description : Saving and loading mainAP data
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

#if (NVM_MANAGER_APP == 1)
#include <types.h>
#include <osal.h>
#include "debug.h"
#include <HAL_API.h>
#include <HAL_devices.h>
#include <HAL_IPC.h>
#include <HAL_NVM.h>
#include "tcc_ipc_protocol.h"
#include "NVMManager_App.h"
#include "NVMManager.h"
#define NVM_APP_DEBUG_EN
#ifdef NVM_APP_DEBUG_EN
#define NVM_APP_DEBUG(fmt, args...)	printf(fmt, ## args)
#else
#define NVM_APP_DEBUG(fmt, args...)	do {} while(0)
#endif

static int32 NVMInit = 0;

static void NVMManagerApp_IPC_CBFunc(uint16 cmd2, const uint8 *data, uint16 length);
static void NVMManagerAppTask(void *p_arg);

static void NVMManagerApp_IPC_CBFunc(uint16 cmd2, const uint8 *data, uint16 length)
{
	uint8 cmd2_low, cmd2_high;
	uint8 ack;
	uint16 addr;
	uint8 readData[NVMM_ITEM_MAINAP_TOTAL_SIZE], writeData[NVMM_ITEM_MAINAP_TOTAL_SIZE];
	uint16 readSize;
	int32 ret;
	//uint8 cmd[2];//warning. unused variable

	NVM_APP_DEBUG("%s called\n", __func__);//for QAC

	if ((data != 0) && (length != 0))
	{
		cmd2_low = (uint8)(cmd2 & 0xFF);
		cmd2_high = (uint8)((cmd2 >> 8) & 0xFF);
		addr = NVMM_ITEM_MAINAP + (cmd2_low * NVMM_ITEM_MAINAP_TOTAL_SIZE);
		
		switch (cmd2_high)
		{
			case IPC_NVM_SAVE_DATA:
				if((addr > NVMM_ITEM_MAX) || (length > (NVMM_ITEM_MAINAP_BODY_SIZE)) || (NVMInit != NVMM_ERR_NONE)) {
					ack = IPC_NVM_ACK_FAIL;
					NVM_APP_DEBUG("[NVM_IPC_SEND_FAIL] cmd2 : 0x%x, ack : %d\n", cmd2, ack);
					(void) tcc_ipc_send_packet(IPC_SVC_CH_MAIN, TCC_IPC_CMD_NVM_MANAGER, cmd2, &ack ,1);
				} else {
					OSAL_MemSet(writeData, 0, NVMM_ITEM_MAINAP_TOTAL_SIZE);
					writeData[0] = (uint8)(length & 0xFF);
					writeData[1] = (uint8)((length >> 8) & 0xFF);
					OSAL_MemCopy(&writeData[NVMM_ITEM_MAINAP_HEADER_SIZE], data, length);
					ret = NVMM_Write(addr, writeData, length+NVMM_ITEM_MAINAP_HEADER_SIZE);
					if(ret == NVMM_ERR_NONE) {
						ack = IPC_NVM_ACK_SUCCESS;
					} else {
						ack = IPC_NVM_ACK_FAIL;
					}
					NVM_APP_DEBUG("[NVM_IPC_SEND_SUCCESS] cmd2 : 0x%x, ack : %d\n", cmd2, ack);
					(void) tcc_ipc_send_packet(IPC_SVC_CH_MAIN, TCC_IPC_CMD_NVM_MANAGER, cmd2, &ack ,1);
				}
				break;
				
			case IPC_NVM_LOAD_DATA:
				OSAL_MemSet(readData, 0, NVMM_ITEM_MAINAP_TOTAL_SIZE);
				if((addr > NVMM_ITEM_MAX) || (NVMInit != NVMM_ERR_NONE)) {
					NVM_APP_DEBUG("[NVM_IPC_SEND_FAIL] cmd2 : 0x%x\n", cmd2);
					(void) tcc_ipc_send_packet(IPC_SVC_CH_MAIN, TCC_IPC_CMD_NVM_MANAGER, cmd2, 0 ,0);
				} else {
					ret = NVMM_Read(addr, readData, NVMM_ITEM_MAINAP_HEADER_SIZE);
					if(ret == NVMM_ERR_NONE) {
						readSize = (uint16)readData[0];
						ret = NVMM_Read(addr+NVMM_ITEM_MAINAP_HEADER_SIZE, readData, readSize);
						if(ret == NVMM_ERR_NONE) {
							NVM_APP_DEBUG("[NVM_IPC_SEND_SUCCESS] cmd2 : 0x%x, readData : %d, size : %d\n", cmd2, readData[0], readSize);
							(void) tcc_ipc_send_packet(IPC_SVC_CH_MAIN, TCC_IPC_CMD_NVM_MANAGER, cmd2, readData ,readSize);
						} else {
							NVM_APP_DEBUG("[NVM_IPC_SEND_FAIL] cmd2 : 0x%x\n", cmd2);
							(void) tcc_ipc_send_packet(IPC_SVC_CH_MAIN, TCC_IPC_CMD_NVM_MANAGER, cmd2, 0 ,0);
						}
					} else {
						NVM_APP_DEBUG("[NVM_IPC_SEND_FAIL] cmd2 : 0x%x\n", cmd2);
						(void) tcc_ipc_send_packet(IPC_SVC_CH_MAIN, TCC_IPC_CMD_NVM_MANAGER, cmd2, 0 ,0);
					}
				}
				break;

			case IPC_NVM_RESET_DATA:
				/* RESERVED */
				break;

			default:
				break;
		}
	}
}

static void NVMManagerAppTask(void *p_arg)
{
	NVMInit = NVMM_Init(NVM_TYPE_FRAM);
	
	//register ipc handler
	tcc_ipc_register_cb_func(IPC_SVC_CH_MAIN, TCC_IPC_CMD_NVM_MANAGER, (tcc_ipc_call_back)NVMManagerApp_IPC_CBFunc, NULL, NULL);
	
	
	while (1u)
	{
		OSAL_TaskDelay(10);
	}
}

void NVMManagerAppTaskCreate(void)
{
	static uint32 NVMManagerAppTaskID;
	static uint32 NVMManagerAppTaskStk[NVM_MAMAGER_APP_TASK_STK_SIZE];
	
	(void) OSAL_TaskCreate(&NVMManagerAppTaskID, (const uint8 *)"NVMManagerAppTask", (OSAL_TASK_PTR)NVMManagerAppTask,
		(const void *)&NVMManagerAppTaskStk[0], NVM_MAMAGER_APP_TASK_STK_SIZE, NVM_MAMAGER_APP_TASK_PRIO, 0);
}
#endif
