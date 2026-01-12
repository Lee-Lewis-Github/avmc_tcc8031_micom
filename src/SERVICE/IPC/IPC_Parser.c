/****************************************************************************
 *   FileName    : IPC_Parser.c
 *   Description : IPC Management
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

#if (SERVICE_IPC_EN == 1)
#include <types.h>
#include <osal.h>
#include "HAL_API.h"
#include "HAL_IPC.h"
#include "HAL_devices.h"
#include "IPC_Parser.h"
#include "tcc_ipc_protocol.h"
#include "bsp.h"

#ifdef IPC_CA53_NS
static void IPC_Main_ParserTask(void *p_arg)
{
	int32 ipc_ret;

	while (1u) {
		ipc_ret = tcc_ipc_receive_packet(IPC_SVC_CH_MAIN);
		if ( ipc_ret > 0) {
			(void) tcc_ipc_packet_parser(IPC_SVC_CH_MAIN);
		}

		OSAL_TaskDelay(10);
	}
}
#endif
#ifdef IPC_CA7_NS
static void IPC_Sub_ParserTask(void *p_arg)
{
	int32 ipc_ret;

	while (1u) {
		ipc_ret = tcc_ipc_receive_packet(IPC_SVC_CH_SUB);
		if ( ipc_ret > 0) {
			(void) tcc_ipc_packet_parser(IPC_SVC_CH_SUB);
		}

		OSAL_TaskDelay(10);
	}
}
#endif

void IPC_CreateIPCParserTask(void)
{
	int32 i;
	uint8 isHalHandle = false;

	static uint32 IPC_PARSER_TASK_ID[IPC_SVC_CH_MAX];
	static uint32 IPC_PARSER_TASK_STK[IPC_SVC_CH_MAX][128];

#if defined(TCC803x)
#ifdef IPC_CA53_S
	//not supported yet
#endif
#ifdef IPC_CA53_NS
	ipc_ch_info[IPC_SVC_CH_MAIN].halHandle = HAL_Open(HAL_IPC_CA53, IPC_MODE_0);
#endif
#ifdef IPC_CA7_S
	//not supported yet
#endif
#ifdef IPC_CA7_NS
	ipc_ch_info[IPC_SVC_CH_SUB].halHandle = HAL_Open(HAL_IPC_CA7, IPC_MODE_0);
#endif
#ifdef IPC_CM4_NS
	//not supported yet
#endif
#endif

	for(i=0; i<IPC_SVC_CH_MAX; i++)
	{
		if(ipc_ch_info[i].halHandle != 0)
		{
			isHalHandle = true;
		}
	}
	if (isHalHandle == true)
	{
		(void) OSAL_TaskCreate(&(IPC_PARSER_TASK_ID[IPC_SVC_CH_MAIN]), (const uint8 *)"IPC_Main_ParserTask", 
						(OSAL_TASK_PTR )IPC_Main_ParserTask,
						(const void *)&(IPC_PARSER_TASK_STK[IPC_SVC_CH_MAIN][0]), 128, IPC_PARSER_TASK_PRIO, 0);
		
        (void) OSAL_TaskCreate(&(IPC_PARSER_TASK_ID[IPC_SVC_CH_SUB]), (const uint8 *)"IPC_Sub_ParserTask", 
						(OSAL_TASK_PTR )IPC_Sub_ParserTask,
						(const void *)&(IPC_PARSER_TASK_STK[IPC_SVC_CH_SUB][0]), 128, IPC_PARSER_TASK_PRIO, 0);
	}
}
#endif

