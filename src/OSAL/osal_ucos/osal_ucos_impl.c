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
//#include <includes.h>
#include  <os.h>
#include  <cpu.h>
#include  <lib_def.h>
#ifdef OSAL_MEM_FUNC_IMPL
#include  <lib_ascii.h>
#include  <lib_math.h>
#include  <lib_mem.h>
#endif
#ifdef OSAL_STRING_FUN_IMPL
#include  <lib_str.h>
#endif
//#include  <app_cfg.h>
#include <os_cfg_app.h>

/*tasks */
typedef struct
{    
	int32 used; 		/*if already used or not */    
	OS_TCB Tcb;	/* pointer to Task control block  */
}OSAL_TASK_TABLE_T;

/* queue */
typedef struct
{    
	int32 used; 		/*if already used or not */    
	OS_Q queue;	/* pointer to Queue control block  */
}OSAL_QUEUE_TABLE_T;

/* semaphore */
typedef struct
{    
	int32 used; 		/*if already used or not */    
	OS_SEM semaphore;	/* pointer to Semaphore control block  */
}OSAL_SEMAPHORE_TABLE_T;

/* event */
typedef struct
{    
	int32 used; 		/*if already used or not */    
	OS_FLAG_GRP event;	/* pointer to Event control block  */
}OSAL_EVENT_TABLE_T;


static OS_SEM osal_obj_sem;

const uint32  OSAL_TickRate = (OS_RATE_HZ  )OS_CFG_TICK_RATE_HZ;
uint32  OSAL_TickTimerInitialized = 0;

/* OS object */
static OSAL_TASK_TABLE_T OSAL_Task_Obj[OSAL_MAX_TASK];
static OSAL_QUEUE_TABLE_T OSAL_Queue_Obj[OSAL_MAX_QUEUE];
static OSAL_SEMAPHORE_TABLE_T OSAL_Sema_Obj[OSAL_MAX_SEMA];
static OSAL_EVENT_TABLE_T OSAL_Event_Obj[OSAL_MAX_EVENT];

int32 OSAL_InitOS(void)
{
	int32 i;
	int32 ret = OSAL_ERR_NONE;
	OS_ERR err;

	/*Base OS init*/
	OSInit(&err);                                               /* Init uC/OS-III.                                      */
	
	/*OASL default manage object*/
	OSSemCreate  ((OS_SEM      *)&osal_obj_sem,
	          (CPU_CHAR    *)"OSAL Sema",
	          (OS_SEM_CTR   )1u,
	          (OS_ERR      *)&err);
	//if ( err == OS_ERR_NONE) // CS : Redundant Condition 
	//{
		/* Init Object */
		for(i = 0; i < OSAL_MAX_TASK; i++)    
		{        
			//OSAL_MemSet(&OSAL_Task_Obj[i], 0x00, sizeof(OSAL_TASK_TABLE_T));
			//modify for time save
			OSAL_Task_Obj[i].used = 0;
		}
		for(i = 0; i < OSAL_MAX_QUEUE; i++)    
		{        
			//OSAL_MemSet(&OSAL_Queue_Obj[i], 0x00, sizeof(OSAL_QUEUE_TABLE_T));
			//modify for time save
			OSAL_Queue_Obj[i].used = 0;
		}
		for(i = 0; i < OSAL_MAX_SEMA; i++)    
		{        
			//OSAL_MemSet(&OSAL_Sema_Obj[i], 0x00, sizeof(OSAL_SEMAPHORE_TABLE_T));
			//modify for time save
			OSAL_Sema_Obj[i].used = 0;
		}
		for(i = 0; i < OSAL_MAX_EVENT; i++)    
		{        
			//OSAL_MemSet(&OSAL_Event_Obj[i], 0x00, sizeof(OSAL_EVENT_TABLE_T));
			//modify for time save
			OSAL_Event_Obj[i].used = 0;
		}
	//}
	//else
	//{
	//	ret = OSAL_ERR_INIT;
	//}
	return ret;
}

int32 OSAL_InitOSFuctions(void)
{
#if OS_CFG_STAT_TASK_EN > 0u// CS : Uninitialized Variable 
	OS_ERR err;
#endif
	int32 ret = OSAL_ERR_NONE;
	
	CPU_Init();                                                 /* Initialize the uC/CPU services                       */

#if OS_CFG_STAT_TASK_EN > 0u
	OSStatTaskCPUUsageInit(&err);                               /* Compute CPU capacity with no task running            */
#endif

#ifdef  CPU_CFG_INT_DIS_MEAS_EN
	CPU_IntDisMeasMaxCurReset();
#endif

	//if (err != OS_ERR_NONE) // CS : Uninitialized Variable 
	//{
	//	ret = OSAL_ERR_INIT;
	//}	
	return ret;
}

int32 OSAL_StartOS(void)
{
	OS_ERR err;
	OSStart(&err);   /* Start multitasking (i.e. give control to uC/OS-III). */        
	//if (err != OS_ERR_NONE) { // CS : Redundant Condition
		/* Your code is NEVER supposed to come back to this point. */
	//}
	return 0;
}

int32 OSAL_GetOSTimeTick(void)
{
	OS_ERR err =OS_ERR_NONE;
	int32 ticks;
	
	ticks = OSTimeGet(&err);
	//if (err != OS_ERR_NONE)  // CS : Redundant Condition 
	//{
	//	ticks = 0;
	//}
	return ticks;
}

int32 OSAL_TaskCreate(uint32 *task_id, const uint8 *task_name,
							OSAL_TASK_PTR function_pointer, const uint32 *stack_pointer,
							uint32 stack_size, uint32 priority, void * ftask_param)
{
	OS_ERR err;
	CPU_TS ts;
	int32 retval = OSAL_ERR_NONE;
	int32 i, search_id = -1;	// CS : Redundant Condition 

	if ( (task_name == 0) || (function_pointer == 0) ||(stack_pointer ==0))
	{
		retval = OSAL_ERR_INVALID_PARAMETER;
	}
	else
	{
		/* obtain sema. wait forever*/
		(void)OSSemPend((OS_SEM *)&osal_obj_sem,
			(OS_TICK )0,
			(OS_OPT )OS_OPT_PEND_BLOCKING,
			(CPU_TS *)&ts,
			(OS_ERR *)&err);
		if (err == OS_ERR_NONE)
		{
			/*search free table*/
			for(i = 0; i < OSAL_MAX_TASK; i++)
			{
				if(OSAL_Task_Obj[i].used == 0)
				{
					search_id = i;
					break;
				}
			}

			if ( search_id >= 0)// CS : Redundant Condition 
			{
				CPU_CHAR * pTaskName;
				CPU_STK * pStackPointer;
				OSAL_MemCopy(&pTaskName, &task_name, 4);
				OSAL_MemCopy(&pStackPointer, &stack_pointer, 4);
				OSTaskCreate((OS_TCB *)&OSAL_Task_Obj[search_id].Tcb, 
								(CPU_CHAR *)pTaskName,
								(OS_TASK_PTR )function_pointer,
								(void *)ftask_param,
								(OS_PRIO )priority,
								(CPU_STK *)pStackPointer,
								(CPU_STK_SIZE)0,
								(CPU_STK_SIZE)stack_size,
								(OS_MSG_QTY )0, // not use task queue
								(OS_TICK )0, // time slice default tick rate/10
								(void *)0,
								(OS_OPT )(OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
								(OS_ERR *)&err);
				if ( err == OS_ERR_NONE)
				{
					OSAL_Task_Obj[search_id].used = 1;
					*task_id = search_id;
				}
				else
				{
					retval = OSAL_ERR_INIT_TASK;
				}
			}
			else
			{
				retval = OSAL_ERR_NO_SPACE;
			}
			/*release sema*/
			(void)OSSemPost((OS_SEM *)&osal_obj_sem,
				(OS_OPT )OS_OPT_POST_NONE,
				(OS_ERR *)&err);
		}
	}

	return retval;
}

int32 OSAL_TaskDelete(uint32 task_id)
{
	return 0;
}

void OSAL_TaskDelay(uint32 millisecond)
{
	OS_ERR err;
	uint32 ticks = 0;
	
	ticks = (millisecond/((1000 + (OSCfg_TickRate_Hz-1))/OSCfg_TickRate_Hz));
	
	OSTimeDly((OS_TICK )ticks, (OS_OPT  )OS_OPT_TIME_DLY, (OS_ERR *)&err);
}

int32 OSAL_QueueCreate(uint32 *queue_id, const uint8 *queue_name, uint32 queue_depth, uint32 data_size, uint32 flags)
{
	OS_ERR err;
	CPU_TS ts;
	int32 retval = OSAL_ERR_NONE;
	int32 i, search_id = -1;// CS : Redundant Condition 	
	
	if ( (queue_name == 0) || (queue_depth < 1))
	{
		retval = OSAL_ERR_INVALID_PARAMETER;
	}
	else
	{
		/* obtain sema. wait forever*/
		(void)OSSemPend((OS_SEM *)&osal_obj_sem,
			(OS_TICK )0,
			(OS_OPT )OS_OPT_PEND_BLOCKING,
			(CPU_TS *)&ts,
			(OS_ERR *)&err);
		if ( err == OS_ERR_NONE)
		{
			/*search free table*/
			for(i = 0; i < OSAL_MAX_QUEUE; i++)
			{
				if(OSAL_Queue_Obj[i].used == 0)
				{
					search_id = i;
					break;
				}
			}

			if ( search_id >= 0)// CS : Redundant Condition 
			{
				CPU_CHAR * pQueueName;
				OSAL_MemCopy(&pQueueName, &queue_name, 4);
				// Queue
				OSQCreate ((OS_Q *)&OSAL_Queue_Obj[search_id].queue,
							(CPU_CHAR *)pQueueName,
							(OS_MSG_QTY )queue_depth,
							(OS_ERR *)&err);
				if ( err == OS_ERR_NONE)
				{
					OSAL_Queue_Obj[search_id].used = 1;
					*queue_id = search_id;
				}
				else
				{
					retval = OSAL_ERR_QUEUE;
				}
			}
			else
			{
				retval = OSAL_ERR_NO_SPACE;
			}
			/*release sema*/
			(void)OSSemPost((OS_SEM *)&osal_obj_sem,
				(OS_OPT )OS_OPT_POST_NONE,
				(OS_ERR *)&err);
		}
		else
		{
			retval = OSAL_ERR_QUEUE;
		}
	}
	return retval;
}

int32 OSAL_QueueDelete( uint32 queue_id)
{
	int32 ret = OSAL_ERR_NOT_SUPPORT;
#if OS_CFG_Q_DEL_EN > 0u
	OS_ERR err;
	if ( OSAL_Queue_Obj[queue_id].used == 1)
	{
		OSQDel((OS_Q *)&OSAL_Queue_Obj[queue_id].queue, OS_OPT_DEL_ALWAYS, &err);
		if (err == OS_ERR_NONE) 
		{
	                OSAL_Queue_Obj[queue_id].used = 0;
			ret = OSAL_ERR_NONE;
		}
		else
		{
			ret = OSAL_ERR_DEL;
		}
	}
	else
	{
		ret = OSAL_ERR_INVALID_PARAMETER;
	}
	
#endif                    
	return ret;
}

int32 OSAL_QueueGet( uint32 queue_id, void *data, uint32 size, uint32 *size_copied, int32 timeout, uint32 options)
{
	OS_ERR err;
	CPU_TS ts;
	//OS_OPT opt; //set but not used
	int32 ret = 0;
	OS_MSG_SIZE msg_copied = 0;
	CPU_INT08U * queue_data;
	if ((OSAL_Queue_Obj[queue_id].used == 1) && (data != 0) && (size_copied != 0))
	{
		/* set but not used
		if ( (options & 0x00000001) == OSAL_API_OPT_BLOCKING) //CS : Redundant Condition 
		{
			opt = OS_OPT_PEND_BLOCKING;
		}
		else if( (options & 0x00008000) ==OSAL_API_OPT_NON_BLOCKING)  //CS : Redundant Condition 
		{
			opt = OS_OPT_PEND_NON_BLOCKING;
		}
		else
		{
			opt = OS_OPT_PEND_BLOCKING;
		}
		*/
		queue_data = OSQPend((OS_Q *)&OSAL_Queue_Obj[queue_id].queue,
					(OS_TICK )timeout,
					(OS_OPT )OS_OPT_PEND_BLOCKING,
					(OS_MSG_SIZE *)&msg_copied,
					(CPU_TS *)&ts,
					(OS_ERR *)&err);
		if ((err == OS_ERR_NONE) && (queue_data != 0) && (msg_copied > 0)) 
		{
	               OSAL_MemCopy(data,queue_data, msg_copied);
			*size_copied = (uint32)msg_copied	;
			ret = OSAL_ERR_NONE;
		}
		else
		{
			ret = OSAL_ERR_QUEUE;
		}
	}
	else
	{
		ret = OSAL_ERR_INVALID_PARAMETER;
	}
	
	return ret;
}
int32  OSAL_QueuePut( uint32 queue_id, void *data, uint32 size, uint32 flags, int32 timeout, uint32 options)
{
	
	OS_ERR err;
	//CPU_TS ts; //unused variable
	int32 ret = 0;
	//CPU_INT08U * queue_data; //unused variable

	if ((OSAL_Queue_Obj[queue_id].used == 1) && (data != 0) && (size > 0))
	{
		OSQPost ((OS_Q *)&OSAL_Queue_Obj[queue_id].queue,
				(void *)data,
				(OS_MSG_SIZE)size,
				(OS_OPT )OS_OPT_POST_FIFO,
				(OS_ERR *)&err);
		
		if (err == OS_ERR_NONE)  
		{
			ret = OSAL_ERR_NONE;
		}
		else
		{
			ret = OSAL_ERR_QUEUE;
		}
	}
	else
	{
		ret = OSAL_ERR_INVALID_PARAMETER;
	}
	
	return ret;		
}

int32 OSAL_SemaCreate(uint32 *sem_id, const uint8 *sem_name, uint32 sem_initial_value, uint32 options)
{
	OS_ERR err;
	CPU_TS ts;
	int32 retval = OSAL_ERR_NONE;
	int32 i, search_id = -1;	// CS : Redundant Condition 
	
	if (sem_name == 0)
	{
		retval = OSAL_ERR_INVALID_PARAMETER;
	}
	else
	{
		/* obtain sema. wait forever*/
		(void)OSSemPend((OS_SEM *)&osal_obj_sem,
			(OS_TICK )0,
			(OS_OPT )OS_OPT_PEND_BLOCKING,
			(CPU_TS *)&ts,
			(OS_ERR *)&err);
		if ( err == OS_ERR_NONE)
		{
			/*search free table*/
			for(i = 0; i < OSAL_MAX_SEMA; i++)
			{
				if(OSAL_Sema_Obj[i].used == 0)
				{
					search_id = i;
					break;
				}
			}

			if ( search_id >= 0)// CS : Redundant Condition 
			{
				CPU_CHAR * pSemaName;
				OSAL_MemCopy(&pSemaName, &sem_name, 4);
				// Semaphore
				OSSemCreate  ((OS_SEM *)&OSAL_Sema_Obj[search_id].semaphore,
					          (CPU_CHAR    *)pSemaName,
					          (OS_SEM_CTR   )sem_initial_value,
					          (OS_ERR      *)&err);
				
				if ( err == OS_ERR_NONE)
				{
					OSAL_Sema_Obj[search_id].used = 1;
					*sem_id = search_id;
				}
				else
				{
					retval = OSAL_ERR_SEMA;
				}
			}
			else
			{
				retval = OSAL_ERR_NO_SPACE;
			}
			/*release sema*/
			(void)OSSemPost((OS_SEM *)&osal_obj_sem,
				(OS_OPT )OS_OPT_POST_NONE,
				(OS_ERR *)&err);
		}
		else
		{
			retval = OSAL_ERR_SEMA;
		}
	}
	return retval;

}

int32 OSAL_SemaDelete( uint32 sem_id )
{
	int32 ret = OSAL_ERR_NOT_SUPPORT;
#if OS_CFG_SEM_DEL_EN > 0u
	OS_ERR err;
	if ( OSAL_Sema_Obj[sem_id].used == 1)
	{
		(void)OSSemDel((OS_SEM *)&OSAL_Sema_Obj[sem_id].semaphore, OS_OPT_DEL_ALWAYS, &err);
		if (err == OS_ERR_NONE) 
		{
	                OSAL_Sema_Obj[sem_id].used = 0;
			ret = OSAL_ERR_NONE;
		}
		else
		{
			ret = OSAL_ERR_DEL;
		}
	}
	else
	{
		ret = OSAL_ERR_INVALID_PARAMETER;
	}
	
#endif                      
	return ret;
}

int32 OSAL_SemaObtain( uint32 sem_id, int32 timeout, uint32 options)
{
	OS_ERR err;
	CPU_TS ts;
	OS_OPT opt; // CS : Useless Assignment
	int32 ret;
	
	if (OSAL_Sema_Obj[sem_id].used == 1)
	{
		if ( options == OSAL_API_OPT_BLOCKING) //CS : Redundant Condition 
		{
			opt = OS_OPT_PEND_BLOCKING;
		}
		else if( options ==OSAL_API_OPT_NON_BLOCKING)  //CS : Redundant Condition 
		{
			opt = OS_OPT_PEND_NON_BLOCKING;
		}
		else
		{
			opt = OS_OPT_PEND_NON_BLOCKING;
		}
			
		(void)OSSemPend((OS_SEM *)&OSAL_Sema_Obj[sem_id].semaphore,
						(OS_TICK )0,
						(OS_OPT )opt,
						(CPU_TS *)&ts,
						(OS_ERR *)&err);
		if (err == OS_ERR_NONE)
		{
			ret = OSAL_ERR_NONE;
		}
		else
		{
			ret = OSAL_ERR_SEMA;
		}
	}
	else
	{
		ret = OSAL_ERR_INVALID_PARAMETER;
	}
	
	return ret;

}
int32 OSAL_SemaRelease( uint32 sem_id )
{
	OS_ERR err;
	//CPU_TS ts; //unused variable
	int32 ret;
	
	if (OSAL_Sema_Obj[sem_id].used == 1)
	{
		(void)OSSemPost((OS_SEM *)&OSAL_Sema_Obj[sem_id].semaphore,
					(OS_OPT )OS_OPT_POST_NONE,
					(OS_ERR *)&err);
		if (err == OS_ERR_NONE)
		{
			ret = OSAL_ERR_NONE;
		}
		else
		{
			ret = OSAL_ERR_SEMA;
		}
	}
	else
	{
		ret = OSAL_ERR_INVALID_PARAMETER;
	}
	
	return ret;
}

int32 OSAL_EventCreate(uint32 *event_id, const uint8 *event_name, uint32 event_initial_value,  int32* native_err)
{
	OS_ERR err;
	CPU_TS ts;
	int32 retval = OSAL_ERR_NONE;
	int32 i, search_id = -1;	// CS : Redundant Condition 
	
	if (event_name == 0)
	{
		retval = OSAL_ERR_INVALID_PARAMETER;
	}
	else
	{
		/* obtain sema. wait forever*/
		(void)OSSemPend((OS_SEM *)&osal_obj_sem,
			(OS_TICK )0,
			(OS_OPT )OS_OPT_PEND_BLOCKING,
			(CPU_TS *)&ts,
			(OS_ERR *)&err);
		if ( err == OS_ERR_NONE)
		{
			/*search free table*/
			for(i = 0; i < OSAL_MAX_EVENT; i++)
			{
				if(OSAL_Event_Obj[i].used == 0)
				{
					search_id = i;
					break;
				}
			}

			if ( search_id >= 0)// CS : Redundant Condition 
			{
				CPU_CHAR * pEventName;
				OSAL_MemCopy(&pEventName, &event_name, 4);

				// Event flags
				OSFlagCreate((OS_FLAG_GRP  *)&OSAL_Event_Obj[search_id].event,
							(CPU_CHAR     *)pEventName,
							(OS_FLAGS)event_initial_value,
							&err);
				
				
				if ( err == OS_ERR_NONE)
				{
					OSAL_Event_Obj[search_id].used = 1;
					*event_id = search_id;
				}
				else
				{
					retval = OSAL_ERR_EVENT;
				}
				
				if ( native_err != 0) // uC/OS error
				{
					*native_err = err;
				}

			}
			else
			{
				retval = OSAL_ERR_NO_SPACE;
			}
			/*release sema*/
			(void)OSSemPost((OS_SEM *)&osal_obj_sem,
				(OS_OPT )OS_OPT_POST_NONE,
				(OS_ERR *)&err);
		}
		else
		{
			retval = OSAL_ERR_EVENT;
		}
	}
	
	return retval;
}

int32 OSAL_EventDelete(uint32 event_id,  int32* native_err)
{
	int32 ret = OSAL_ERR_NOT_SUPPORT;
#if OS_CFG_FLAG_DEL_EN > 0u
	OS_ERR err;
	if ( OSAL_Event_Obj[event_id].used == 1)
	{
		(void)OSFlagDel((OS_FLAG_GRP *)&OSAL_Event_Obj[event_id].event, OS_OPT_DEL_ALWAYS, &err);
		if (err == OS_ERR_NONE) 
		{
	                OSAL_Event_Obj[event_id].used = 0;
			ret = OSAL_ERR_NONE;
		}
		else
		{
			ret = OSAL_ERR_DEL;
		}

		if ( native_err != 0) // uC/OS error
		{
			*native_err = err;
		}
		
	}
	else
	{
		ret = OSAL_ERR_INVALID_PARAMETER;
	}
#endif
	return ret;
}

int32 OSAL_SetEvent(uint32 event_id, uint32 event, uint32 options,  int32* native_err)
{
	OS_ERR err;
	//CPU_TS ts; //unused varialbe
	//uint32 flags;//CS:Unused Value 
	 OS_OPT        opt;
	int32 ret = OSAL_ERR_NONE;
	
	if (OSAL_Event_Obj[event_id].used == 1)
	{
		if ( (options & 0x00000001ul) ==OSAL_EVENT_SET_OPT_FLAG_SET)
		{
			opt = OS_OPT_POST_FLAG_SET;
		}
		else if( (options & 0x00000001ul) ==OSAL_EVENT_SET_OPT_FLAG_CLR)
		{
			opt = OS_OPT_POST_FLAG_CLR;
		}
		else
		{
			opt = OS_OPT_POST_FLAG_SET;
		}
	
		//flags = OSFlagPost((OS_SEM *)&OSAL_Event_Obj[event_id].event, event, opt, &err);
		(void)OSFlagPost((OS_FLAG_GRP *)&OSAL_Event_Obj[event_id].event, event, opt, &err);//CS:Unused Value 
		
		if (err == OS_ERR_NONE) 
		{
			ret = OSAL_ERR_NONE;
		}
		else
		{
			ret = OSAL_ERR_EVENT;
		}

		if ( native_err != 0) // uC/OS error
		{
			*native_err = err;
		}

	}
	else
	{
		ret = OSAL_ERR_EVENT;
	}
	
	return ret;
}

uint32 OSAL_GetEvent(uint32 event_id, uint32 event, uint32 timeout, uint32 options, int32 *err, int32* native_err)
{

	OS_ERR ucos_err;
	CPU_TS ts;
	uint32 flags;
	
	if (OSAL_Event_Obj[event_id].used == 1)
	{
		OS_OPT opt;
		opt = (OS_OPT)((options) & 0xFFFF);
		flags = OSFlagPend((OS_FLAG_GRP *)&OSAL_Event_Obj[event_id].event, event, 
				timeout, opt,
				(CPU_TS *)&ts, (OS_ERR *)&ucos_err);
		if ( err != 0)
		{
			if (ucos_err != OS_ERR_NONE)
			{
				if ( ucos_err ==OS_ERR_TIMEOUT)
				{
					*err = OSAL_ERR_TIMEOUT;  
				}
				else
				{
					*err = OSAL_ERR_EVENT;  
				}
				flags = 0;
			}
			else
			{
				*err = OSAL_ERR_NONE;  
			}
		}
		else
		{
			flags = 0;
			//*err = OSAL_ERR_INVALID_PARAMETER;   // CS : Null Pointer Dereference 
		}
		if ( native_err != 0) // uC/OS error
		{
			*native_err = ucos_err;
		}
	}
	else
	{
		flags = 0;
		*err = OSAL_ERR_INIT;  
	}
	
	return flags;
}


void OSAL_MemSet( void *pmem, uint8 val, int32   size)
{
	if ( (pmem != 0) && (size > 0))
	{
		#ifdef OSAL_MEM_FUNC_IMPL
		Mem_Set(pmem,val,size);
		#else
		memset(pmem,val,size);
		#endif
	}
}

void OSAL_MemCopy(  void *pdest, const  void *psrc, uint32   size)
{
	if ( (pdest != 0) && (psrc !=0 ) &&(size > 0))
	{
		#ifdef OSAL_MEM_FUNC_IMPL
		Mem_Copy(pdest,(const  void *)psrc,(CPU_SIZE_T)size);
		#else
		memcpy(pdest,(const  void *)psrc,(CPU_SIZE_T)size);
		#endif
	}
}

int32 OSAL_MemCmp(const  void * pmem1, const  void *pmem2, uint32   size)
{
	int32 iRet = OSAL_ERR_NONE;
	if ( (pmem1 != 0) && (pmem2 !=0 ) &&(size > 0))
	{
		CPU_BOOLEAN ret;
		#ifdef OSAL_MEM_FUNC_IMPL
		ret = Mem_Cmp((const  void *)pmem1,(const  void *)pmem2,(CPU_SIZE_T)size);
		if ( ret != 0)
		{
			iRet = -1;
		}
		#else
		iRet = memcmp((const  void *)pmem1,(const  void *)pmem2,(CPU_SIZE_T)size);
		#endif
	}
	return iRet;
}

/*String*/
int8 * OSAL_StrCopy(int8 *dest_str, const int8 *src_srt)
{
	int8 * ret = 0;
	if ( (dest_str !=0) && (src_srt !=0))
	{
		#ifdef OSAL_STRING_FUN_IMPL
		ret = Str_Copy((CPU_CHAR  *)dest_str, (const  CPU_CHAR  *)src_srt);
		#else
		
		#endif
	}
	return ret;
}


int16 OSAL_StrCmp(const int8 *p1, const int8 *p2)
{
	int16 ret = -1;
	if ( (p1 !=0) && (p2 !=0))
	{
		#ifdef OSAL_STRING_FUN_IMPL
		ret = Str_Cmp((const  CPU_CHAR  *)p1,(const  CPU_CHAR  *)p2);
		#else
		
		#endif
	}
	return ret;
}

int16 OSAL_StrNCmp(const int8 *p1, const int8 *p2, int32 len)
{
	int16 ret = -1;
	if ( (p1 !=0) && (p2 !=0) && (len>0))
	{
		#ifdef OSAL_STRING_FUN_IMPL
		ret = Str_Cmp_N((const  CPU_CHAR  *)p1,(const  CPU_CHAR  *)p2, len);
		#else
		
		#endif
	}
	return ret;
}

uint32 OSAL_StrLen(const int8 *pstr)
{
	uint32 ret = 0;
	if ( pstr !=0)
	{
		#ifdef OSAL_STRING_FUN_IMPL
		ret = Str_Len((const  CPU_CHAR  *)pstr);
		#else
		
		#endif
	}
	return ret;
}

