/****************************************************************************
 *   FileName    : osal_ucos_impl.c
 *   Description : implementation layer of osal for uc/os-iii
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
#include  <types.h>
#include <osal.h>

/*tasks */
typedef struct
{    
	int32 used; 		/*if already used or not */    
	int32 Tcb;	/* pointer to Task control block  */
}OSAL_TASK_TABLE_T;

/* queue */
typedef struct
{    
	int32 used; 		/*if already used or not */    
	int32 queue;	/* pointer to Queue control block  */
}OSAL_QUEUE_TABLE_T;

/* semaphore */
typedef struct
{    
	int32 used; 		/*if already used or not */    
	int32 semaphore;	/* pointer to Semaphore control block  */
}OSAL_SEMAPHORE_TABLE_T;

/* event */
typedef struct
{    
	int32 used; 		/*if already used or not */    
	int32 event;	/* pointer to Event control block  */
}OSAL_EVENT_TABLE_T;


static int32 osal_obj_sem;

const uint32  OSAL_TickRate = 1000;
uint32  OSAL_TickTimerInitialized = 0;

/* OS object */
//static OSAL_TASK_TABLE_T OSAL_Task_Obj[OSAL_MAX_TASK]; //QAC : File Scope static
//static OSAL_QUEUE_TABLE_T OSAL_Queue_Obj[OSAL_MAX_QUEUE];//QAC : File Scope static
//static OSAL_SEMAPHORE_TABLE_T OSAL_Sema_Obj[OSAL_MAX_SEMA];//QAC : File Scope static
//static OSAL_EVENT_TABLE_T OSAL_Event_Obj[OSAL_MAX_EVENT];//QAC : File Scope static

int32 OSAL_InitOS(void)
{
	int32 i;
	int32 ret = OSAL_ERR_NONE;
	static OSAL_TASK_TABLE_T OSAL_Task_Obj[OSAL_MAX_TASK]; //QAC : File Scope static
	static OSAL_QUEUE_TABLE_T OSAL_Queue_Obj[OSAL_MAX_QUEUE];//QAC : File Scope static
	static OSAL_SEMAPHORE_TABLE_T OSAL_Sema_Obj[OSAL_MAX_SEMA];//QAC : File Scope static
	static OSAL_EVENT_TABLE_T OSAL_Event_Obj[OSAL_MAX_EVENT];//QAC : File Scope static

	if ( ret == OSAL_ERR_NONE)
	{
		/* Init Object */
		for(i = 0; i < OSAL_MAX_TASK; i++)    
		{        
			OSAL_MemSet(&OSAL_Task_Obj[i], 0x00, sizeof(OSAL_TASK_TABLE_T));
		}
		for(i = 0; i < OSAL_MAX_QUEUE; i++)    
		{        
			OSAL_MemSet(&OSAL_Queue_Obj[i], 0x00, sizeof(OSAL_QUEUE_TABLE_T));
		}
		for(i = 0; i < OSAL_MAX_SEMA; i++)    
		{        
			OSAL_MemSet(&OSAL_Sema_Obj[i], 0x00, sizeof(OSAL_SEMAPHORE_TABLE_T));
		}
		for(i = 0; i < OSAL_MAX_EVENT; i++)    
		{        
			OSAL_MemSet(&OSAL_Event_Obj[i], 0x00, sizeof(OSAL_EVENT_TABLE_T));
		}
		
	}
	else
	{
		ret = OSAL_ERR_INIT;
	}
	return ret;
}

int32 OSAL_InitOSFuctions(void)
{
	int32 ret = OSAL_ERR_NONE;
	
	return ret;
}

int32 OSAL_StartOS(void)
{
	int32 err = OSAL_ERR_NONE;
	return err;
}

int32 OSAL_GetOSTimeTick(void)
{
	int32 ticks = 0;
	
	return ticks;
}

int32 OSAL_TaskCreate(uint32 *task_id, const uint8 *task_name,
							OSAL_TASK_PTR function_pointer, const uint32 *stack_pointer,
							uint32 stack_size, uint32 priority, void * ftask_param)
{
	int32 retval = OSAL_ERR_NONE;

	return retval;
}

int32 OSAL_TaskDelete(uint32 task_id)
{
	return 0;
}

void OSAL_TaskDelay(uint32 millisecond)
{

}

int32 OSAL_QueueCreate(uint32 *queue_id, const uint8 *queue_name, uint32 queue_depth, uint32 data_size, uint32 flags)
{
	int32 retval = OSAL_ERR_NONE;

	return retval;
}

int32 OSAL_QueueDelete( uint32 queue_id)
{
	int32 ret = OSAL_ERR_NOT_SUPPORT;
	return ret;
}

int32 OSAL_QueueGet( uint32 queue_id, void *data, uint32 size, uint32 *size_copied, int32 timeout, uint32 options)
{
	int32 ret = 0;
	
	return ret;
}
int32  OSAL_QueuePut( uint32 queue_id, void *data, uint32 size, uint32 flags, int32 timeout, uint32 options)
{	
	int32 ret = 0;
	return ret;		
}

int32 OSAL_SemaCreate(uint32 *sem_id, const uint8 *sem_name, uint32 sem_initial_value, uint32 options)
{
	int32 retval = OSAL_ERR_NONE;

	return retval;
}

int32 OSAL_SemaDelete( uint32 sem_id )
{
	int32 ret = OSAL_ERR_NOT_SUPPORT;
	return ret;
}

int32 OSAL_SemaObtain( uint32 sem_id, int32 timeout, uint32 options)
{
	int32 ret = OSAL_ERR_NONE;

	return ret;

}
int32 OSAL_SemaRelease( uint32 sem_id )
{
	int32 ret = OSAL_ERR_NONE;
	
	return ret;
}

int32 OSAL_EventCreate(uint32 *event_id, const uint8 *event_name, uint32 event_initial_value,  int32* native_err)
{
	int32 retval = OSAL_ERR_NONE;

	return retval;
}

int32 OSAL_EventDelete(uint32 event_id,  int32* native_err)
{
	int32 ret = OSAL_ERR_NOT_SUPPORT;
	return ret;
}

int32 OSAL_SetEvent(uint32 event_id, uint32 event, uint32 options,  int32* native_err)
{
	int32 ret = OSAL_ERR_NONE;

	return ret;
}

uint32 OSAL_GetEvent(uint32 event_id, uint32 event, uint32 timeout, uint32 options, int32 *err, int32* native_err)
{
	uint32 flags = 0;
	
	return flags;
}


void OSAL_MemSet( void *pmem, uint8 val, int32   size)
{
}

void OSAL_MemCopy(  void *pdest, const  void *psrc, uint32   size)
{
}

int32 OSAL_MemCmp(const  void * pmem1, const  void *pmem2, uint32 size)
{
}

/*String*/
int8 * OSAL_StrCopy(int8 *dest_str, const int8 *src_srt)
{
	int8 * ret = 0;
	return ret;
}


int16 OSAL_StrCmp(const int8 *p1, const int8 *p2)
{
	int16 ret = -1;
	return ret;
}

int16 OSAL_StrNCmp(const int8 *p1, const int8 *p2, int32 len)
{
	int16 ret = -1;
	return ret;
}

uint32 OSAL_StrLen(const int8 *pstr)
{
	uint32 ret = 0;
	return ret;
}

void  OSTimeTick (void)
{

}

