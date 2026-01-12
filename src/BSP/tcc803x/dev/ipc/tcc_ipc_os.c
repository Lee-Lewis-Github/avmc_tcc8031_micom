/****************************************************************************************
 *   FileName    : tcc_ipc_os.c
 *   Description : 
 ****************************************************************************************
 *
 *   TCC Version 1.0
 *   Copyright (c) Telechips Inc.
 *   All rights reserved 
 
This source code contains confidential information of Telechips.
Any unauthorized use without a written permission of Telechips including not limited 
to re-distribution in source or binary form is strictly prohibited.
This source code is provided ¡°AS IS¡± and nothing contained in this source code 
shall constitute any express or implied warranty of any kind, including without limitation, 
any warranty of merchantability, fitness for a particular purpose or non-infringement of any patent, 
copyright or other third party intellectual property right. 
No warranty is made, express or implied, regarding the information¡¯s accuracy, 
completeness, or performance. 
In no event shall Telechips be liable for any claim, damages or other liability arising from, 
out of or in connection with this source code or the use in the source code. 
This source code is provided subject to the terms of a Mutual Non-Disclosure Agreement 
between Telechips and Company.
*
****************************************************************************************/
#include <types.h>
#include <osal.h>
#include <bsp_int.h>
#include "tcc_ipc_typedef.h"
#include "tcc_ipc.h"
#include "tcc_ipc_os.h"
#include "tcc_ipc_mbox.h"

#define CTL_CMD_FLAG			0x00000001ul
#define WRITE_CMD_FLAG		0x00000002ul
#define READ_WAIT_FLAG		0x00000001ul

typedef struct _IPC_ACK_INFO{
	IPC_UINT32 		_seqID;
}IPC_ACK_INFO;

typedef struct _IPC_ACK_FLAGS{
	IPC_UINT32 	_eventFlagID;
	IPC_ACK_INFO 	_wait_ack[MAX_CMD_TYPE];
}IPC_ACK_FLAGS;

typedef struct _IPC_OS_FLAGS{
	IPC_ACK_FLAGS	ipc_AckFlags;

	IPC_UINT32 ipc_ReadWaitFlagID;
	IPC_UINT32 ipc_BufOverflowFlagID;

	IPC_UINT32 CommonSemaID;
	IPC_UINT32 MboxSemaID, ReadSemaID, WriteSemaID;
	IPC_UINT32 RbufSemaID, WbufSemaID;
}IPC_OS_FLAGS;

static IPC_OS_FLAGS	ipc_OSFlags[IPC_CH_MAX];

static void ipc_common_lock_init(IPC_CH ch);
static void ipc_common_lock_delete(IPC_CH ch);
static void ipc_create_mutex(IPC_CH ch);
static void ipc_delete_mutex(IPC_CH ch);
static void ipc_cmd_event_create(IPC_CH ch);
static void ipc_cmd_event_delete(IPC_CH ch);
static void ipc_read_event_create(IPC_CH ch);
static void ipc_read_event_delete(IPC_CH ch);
static void ipc_buffer_overflow_event_create(IPC_CH ch);
static void ipc_buffer_overflow_event_delete(IPC_CH ch);

IPC_INT32 ipc_get_usec(void)
{
	/* uc-os is not supported usec */
	return 0;
}

IPC_INT64S ipc_get_msec(void)
{
	IPC_UINT32 ret;
	ret =  OSAL_GetOSTimeTick();
	return (IPC_INT64S)(ret* TICK_PER_MS);
}

void ipc_mdelay(IPC_UINT32 dly)
{
	OSAL_TaskDelay(dly);
}

void ipc_udelay(IPC_UINT32 dly)
{
	/* to do*/
}

static void ipc_common_lock_init(IPC_CH ch)
{
#ifdef IPC_CA53_NS
	if(ch == IPC_CH_CA53_NS) {
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].CommonSemaID),(const uint8 *)"CA53 Common Mutex", 1ul, 0);
	}
#endif
#ifdef IPC_CA7_NS
	if(ch == IPC_CH_CA7_NS) {
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].CommonSemaID),(const uint8 *)"CA7 Common Mutex", 1ul, 0);
	}
#endif
#ifdef IPC_CM4_NS
	if(ch == IPC_CH_CM4_NS) {
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].CommonSemaID),(const uint8 *)"CM4 Common Mutex", 1ul, 0);
	}
#endif
}

void ipc_common_lock(IPC_CH ch)
{
	/*Acquire Mutex*/
	(void)OSAL_SemaObtain(ipc_OSFlags[ch].CommonSemaID, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
}

void ipc_common_unlock(IPC_CH ch)
{
	/*Release Mutex*/
	(void)OSAL_SemaRelease(ipc_OSFlags[ch].CommonSemaID);
}

static void ipc_common_lock_delete(IPC_CH ch)
{
	(void)OSAL_SemaDelete(ipc_OSFlags[ch].CommonSemaID);
}

static void ipc_create_mutex(IPC_CH ch)
{
#ifdef IPC_CA53_NS
	if(ch == IPC_CH_CA53_NS) {
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].MboxSemaID),(const uint8 *)"CA53 Mbox Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].ReadSemaID),(const uint8 *)"CA53 read func Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].WriteSemaID),(const uint8 *)"CA53 write func Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].RbufSemaID),(const uint8 *)"CA53 read buffer Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].WbufSemaID),(const uint8 *)"CA53 write buffer  Mutex", 1ul, 0);
	}
#endif
#ifdef IPC_CA7_NS
	if(ch == IPC_CH_CA7_NS) {
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].MboxSemaID),(const uint8 *)"CA7 Mbox Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].ReadSemaID),(const uint8 *)"CA7 read func Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].WriteSemaID),(const uint8 *)"CA7 write func Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].RbufSemaID),(const uint8 *)"CA7 read buffer Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].WbufSemaID),(const uint8 *)"CA7 write buffer  Mutex", 1ul, 0);
	
	}
#endif
#ifdef IPC_CM4_NS
	if(ch == IPC_CH_CM4_NS) {
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].MboxSemaID),(const uint8 *)"CM4 Mbox Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].ReadSemaID),(const uint8 *)"CM4 read func Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].WriteSemaID),(const uint8 *)"CM4 write func Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].RbufSemaID),(const uint8 *)"CM4 read buffer Mutex", 1ul, 0);
		(void)OSAL_SemaCreate((uint32 *)&(ipc_OSFlags[ch].WbufSemaID),(const uint8 *)"CM4 write buffer  Mutex", 1ul, 0);
	
	}
#endif
}

static void ipc_delete_mutex(IPC_CH ch)
{
	(void)OSAL_SemaDelete(ipc_OSFlags[ch].MboxSemaID);
	(void)OSAL_SemaDelete(ipc_OSFlags[ch].ReadSemaID);
	(void)OSAL_SemaDelete(ipc_OSFlags[ch].WriteSemaID);
	(void)OSAL_SemaDelete(ipc_OSFlags[ch].RbufSemaID);
	(void)OSAL_SemaDelete(ipc_OSFlags[ch].WbufSemaID);
}

void ipc_mbox_lock(IPC_CH ch)
{
	/*Acquire Mutex*/
	(void)OSAL_SemaObtain(ipc_OSFlags[ch].MboxSemaID, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
}

void ipc_mbox_unlock(IPC_CH ch)
{
	/*Release Mutex*/
	(void)OSAL_SemaRelease(ipc_OSFlags[ch].MboxSemaID);
}

void ipc_write_lock(IPC_CH ch)
{
	/*Acquire Mutex*/
	(void)OSAL_SemaObtain(ipc_OSFlags[ch].WriteSemaID, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
}

void ipc_write_unlock(IPC_CH ch)
{
	/*Release Mutex*/
	(void)OSAL_SemaRelease(ipc_OSFlags[ch].WriteSemaID);
}

void ipc_read_lock(IPC_CH ch)
{
	/*Acquire Mutex*/
	(void)OSAL_SemaObtain(ipc_OSFlags[ch].ReadSemaID, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
}

void ipc_read_unlock(IPC_CH ch)
{
	/*Release Mutex*/
	(void)OSAL_SemaRelease(ipc_OSFlags[ch].ReadSemaID);
}

void ipc_rbuffer_lock(IPC_CH ch)
{
	/*Acquire Mutex*/
	(void)OSAL_SemaObtain(ipc_OSFlags[ch].RbufSemaID, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
}

void ipc_rbuffer_unlock(IPC_CH ch)
{
	/*Release Mutex*/
	(void)OSAL_SemaRelease(ipc_OSFlags[ch].RbufSemaID);
}

void ipc_wbuffer_lock(IPC_CH ch)
{
	/*Acquire Mutex*/
	(void)OSAL_SemaObtain(ipc_OSFlags[ch].WbufSemaID, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
}

void ipc_wbuffer_unlock(IPC_CH ch)
{
	/*Release Mutex*/
	(void)OSAL_SemaRelease(ipc_OSFlags[ch].WbufSemaID);
}

static void ipc_cmd_event_create(IPC_CH ch)
{
	IPC_UINT32  cmd_id;

#ifdef IPC_CA53_NS
	if(ch == IPC_CH_CA53_NS) {
		(void)OSAL_EventCreate((uint32 *)&(ipc_OSFlags[ch].ipc_AckFlags._eventFlagID), (const uint8 * )"CA53 command ack flag group", 0, 0);
	}
#endif
#ifdef IPC_CA7_NS
	if(ch == IPC_CH_CA7_NS) {
		(void)OSAL_EventCreate((uint32 *)&(ipc_OSFlags[ch].ipc_AckFlags._eventFlagID), (const uint8 * )"CA7 command ack flag group", 0, 0);
	}
#endif
#ifdef IPC_CM4_NS
	if(ch == IPC_CH_CM4_NS) {
		(void)OSAL_EventCreate((uint32 *)&(ipc_OSFlags[ch].ipc_AckFlags._eventFlagID), (const uint8 * )"CM4 command ack flag group", 0, 0);
	}
#endif
	
	for(cmd_id =CTL_CMD; cmd_id < MAX_CMD_TYPE; cmd_id++)
	{
		ipc_OSFlags[ch].ipc_AckFlags._wait_ack[cmd_id]._seqID = 0xFFFFFFFF;
	}
}

static void ipc_cmd_event_delete(IPC_CH ch)
{
	(void)OSAL_EventDelete(ipc_OSFlags[ch].ipc_AckFlags._eventFlagID, 0);
}

IPC_INT32 ipc_cmd_wait_event_timeout(IPC_CH ch, IpcCmdType cmdType, IPC_UINT32 timeOut)
{
	IPC_INT32 ret;
	IPC_INT32 	err;
	IPC_UINT32	retFlag;
	IPC_UINT32	waitFlag = (uint32)0x0;
	//if (((ch >= 0) && (ch < IPC_CH_MAX)) && ((cmdType >= 0) && (cmdType < MAX_CMD_TYPE))) //QAC : Dereference of an invalid pointer value
	if ((ch < IPC_CH_MAX) && (cmdType < MAX_CMD_TYPE)) //warning. comparison is always true. ch and cmdTyp is always bigger than -1
	{
		switch(cmdType)
		{
			case CTL_CMD:
				waitFlag = CTL_CMD_FLAG;
				break;
			case WRITE_CMD:
				waitFlag = WRITE_CMD_FLAG;
				break;
			default:
				break;
		}

		retFlag = OSAL_GetEvent(ipc_OSFlags[ch].ipc_AckFlags._eventFlagID, waitFlag, timeOut, (OSAL_EVENT_OPT_SET_ANY|OSAL_EVENT_OPT_CONSUME|OSAL_API_OPT_BLOCKING), &err, 0);

		if((err ==OSAL_ERR_TIMEOUT) && (retFlag ==0))
		{
			ret = IPC_ERR_TIMEOUT; 	/* time out */
		}
		else
		{
			ret = IPC_SUCCESS;
		}
	}
	else
	{
		ret = IPC_ERR_ARGUMENT;
	}
	return ret;
}

void ipc_cmd_wake_preset(IPC_CH ch, IpcCmdType cmdType, IPC_UINT32 seqID)
{
	IPC_UINT32 waitFlag = 0x0;
	//if (((ch >= 0) && (ch < IPC_CH_MAX)) && ((cmdType >= 0) && (cmdType < MAX_CMD_TYPE))) //QAC : Dereference of an invalid pointer value
	if ((ch < IPC_CH_MAX) && (cmdType < MAX_CMD_TYPE)) //warning. comparison is always true. ch and cmdTyp is always bigger than -1
	{
		switch(cmdType)
		{
			case CTL_CMD:
				waitFlag = CTL_CMD_FLAG;
				break;
			case WRITE_CMD:
				waitFlag = WRITE_CMD_FLAG;
				break;
			default:
				break;
		}
		(void)OSAL_SetEvent(ipc_OSFlags[ch].ipc_AckFlags._eventFlagID, waitFlag, OSAL_EVENT_SET_OPT_FLAG_CLR, 0); // checking point the meaning of OSAL_EVENT_SET_OPT_FLAG_CLR

		ipc_OSFlags[ch].ipc_AckFlags._wait_ack[cmdType]._seqID = seqID;
	}
}

void ipc_cmd_wake_up(IPC_CH ch, IpcCmdType cmdType, IPC_UINT32 seqID)
{
	IPC_UINT32 waitFlag = (IPC_UINT32)0x0;
	//if (((ch >= 0) && (ch < IPC_CH_MAX)) && ((cmdType >= 0) && (cmdType < MAX_CMD_TYPE))) //QAC : Dereference of an invalid pointer value
	if ((ch < IPC_CH_MAX) && (cmdType < MAX_CMD_TYPE)) //warning. comparison is always true. ch and cmdTyp is always bigger than -1
	{
		if(ipc_OSFlags[ch].ipc_AckFlags._wait_ack[cmdType]._seqID == seqID)
		{
			switch(cmdType)
			{
				case CTL_CMD:
					waitFlag = CTL_CMD_FLAG;
					break;
				case WRITE_CMD:
					waitFlag = WRITE_CMD_FLAG;
					break;
				default:
					break;
			}
			(void)OSAL_SetEvent(ipc_OSFlags[ch].ipc_AckFlags._eventFlagID, waitFlag, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
		}
		else
		{
			;/* Receive unknown ACK */
		}
	}

}

static void ipc_read_event_create(IPC_CH ch)
{
#ifdef IPC_CA53_NS
	if(ch == IPC_CH_CA53_NS) {
		(void)OSAL_EventCreate((uint32 *)&(ipc_OSFlags[ch].ipc_ReadWaitFlagID), (const uint8 *)"CA53 read wait flag group", 0, 0);
	}
#endif
#ifdef IPC_CA7_NS
	if(ch == IPC_CH_CA7_NS) {
		(void)OSAL_EventCreate((uint32 *)&(ipc_OSFlags[ch].ipc_ReadWaitFlagID), (const uint8 *)"CA7 read wait flag group", 0, 0);
	}
#endif
#ifdef IPC_CM4_NS
	if(ch == IPC_CH_CM4_NS) {
		(void)OSAL_EventCreate((uint32 *)&(ipc_OSFlags[ch].ipc_ReadWaitFlagID), (const uint8 *)"CM4 read wait flag group", 0, 0);
	}
#endif
}

static void ipc_read_event_delete(IPC_CH ch)
{
	(void)OSAL_EventDelete(ipc_OSFlags[ch].ipc_ReadWaitFlagID, 0);
}

IPC_INT32 ipc_read_wait_event_timeout(IPC_CH ch, IPC_UINT32 timeOut)
{
	IPC_INT32 ret;
	IPC_INT32 	err;
	IPC_UINT32	retFlag;

	retFlag = OSAL_GetEvent(ipc_OSFlags[ch].ipc_ReadWaitFlagID, READ_WAIT_FLAG, timeOut, (OSAL_EVENT_OPT_SET_ANY|OSAL_API_OPT_BLOCKING), &err, 0);
	if((err ==OSAL_ERR_TIMEOUT) && (retFlag ==0))
	{
		ret = IPC_ERR_TIMEOUT; 	/* time out */
	}
	else
	{
		ret = IPC_SUCCESS;
	}
	return ret;
}

void ipc_read_clear_event(IPC_CH ch)
{
	(void)OSAL_SetEvent(ipc_OSFlags[ch].ipc_ReadWaitFlagID, READ_WAIT_FLAG, OSAL_EVENT_SET_OPT_FLAG_CLR, 0);
}

void ipc_read_wake_up(IPC_CH ch)
{
	(void)OSAL_SetEvent(ipc_OSFlags[ch].ipc_ReadWaitFlagID, READ_WAIT_FLAG, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
}

static void ipc_buffer_overflow_event_create(IPC_CH ch)
{
#ifdef IPC_CA53_NS
	if(ch == IPC_CH_CA53_NS) {
		(void)OSAL_EventCreate((uint32 *)&(ipc_OSFlags[ch].ipc_BufOverflowFlagID), (const uint8 *)"CA53 buffer overflow flag group", 0, 0);
	}
#endif
#ifdef IPC_CA7_NS
	if(ch == IPC_CH_CA7_NS) {
		(void)OSAL_EventCreate((uint32 *)&(ipc_OSFlags[ch].ipc_BufOverflowFlagID), (const uint8 *)"CA7 buffer overflow flag group", 0, 0);
	}
#endif
#ifdef IPC_CM4_NS
	if(ch == IPC_CH_CM4_NS) {
		(void)OSAL_EventCreate((uint32 *)&(ipc_OSFlags[ch].ipc_BufOverflowFlagID), (const uint8 *)"CM4 buffer overflow flag group", 0, 0);
	}
#endif
}

static void ipc_buffer_overflow_event_delete(IPC_CH ch)
{
	(void)OSAL_EventDelete(ipc_OSFlags[ch].ipc_BufOverflowFlagID, 0);
}

IPC_INT32 ipc_buffer_overflow_wait_event_timeout(IPC_CH ch, IPC_UINT32 timeOut)
{
	IPC_INT32 ret;
	IPC_INT32 	err;
	IPC_UINT32	retFlag;

	(void)OSAL_SetEvent(ipc_OSFlags[ch].ipc_BufOverflowFlagID, READ_BUF_CHECK_FLAGS, OSAL_EVENT_SET_OPT_FLAG_CLR, 0);

	retFlag = OSAL_GetEvent(ipc_OSFlags[ch].ipc_BufOverflowFlagID, READ_BUF_CHECK_FLAGS, timeOut, (OSAL_EVENT_OPT_SET_ANY|OSAL_EVENT_OPT_CONSUME|OSAL_API_OPT_BLOCKING), &err, 0);
	if((err ==OSAL_ERR_TIMEOUT) && (retFlag ==0))
	{
		ret = IPC_ERR_TIMEOUT; 	/* time out */
	}
	else
	{
		ret = (IPC_INT32)retFlag;
	}
	return ret;
}

void ipc_buffer_overflow_wake_up(IPC_CH ch, uint32 flag)
{
	(void)OSAL_SetEvent(ipc_OSFlags[ch].ipc_BufOverflowFlagID, flag, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
}

IPC_INT32 ipc_request_irq(IPC_UINT32 irq, BSP_INT_FNCT_PTR func)
{
	/* register mbox rx interrupt handler	*/
	
	(void)BSP_IntVectSet(irq, PRIORITY_NO_MEAN, INT_TYPE_LEVEL_LOW, func, 0);
	BSP_IntSrcEn(irq);
	return 0;
}

IPC_INT32 ipc_free_irq(IPC_UINT32 irq)
{
	BSP_IntSrcDis(irq);
	return  0;
}

void ipc_os_resouce_init(IPC_CH ch)
{
	ipc_common_lock_init(ch);
	ipc_create_mutex(ch);
	ipc_cmd_event_create(ch);
	ipc_read_event_create(ch);
	ipc_buffer_overflow_event_create(ch);
}

void ipc_os_resouce_release(IPC_CH ch)
{
	ipc_common_lock_delete(ch);
	ipc_delete_mutex(ch);
	ipc_cmd_event_delete(ch);
	ipc_read_event_delete(ch);
	ipc_buffer_overflow_wake_up(ch, READ_BUF_CLOSE_BIT);
	ipc_buffer_overflow_event_delete(ch);
}



