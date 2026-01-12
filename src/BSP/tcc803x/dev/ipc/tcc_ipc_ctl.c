/****************************************************************************************
 *   FileName    : tcc_ipc_ctl.c
 *   Description :
 ****************************************************************************************
 *
 *   TCC Version 1.0
 *   Copyright (c) Telechips Inc.
 *   All rights reserved

This source code contains confidential information of Telechips.
Any unauthorized use without a written permission of Telechips including not limited
to re-distribution in source or binary form is strictly prohibited.
This source code is provided AS IS and nothing contained in this source code
shall constitute any express or implied warranty of any kind, including without limitation,
any warranty of merchantability, fitness for a particular purpose or non-infringement of any patent,
copyright or other third party intellectual property right.
No warranty is made, express or implied, regarding the information accuracy,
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
#include "tcc_ipc_buffer.h"
#include "tcc_ipc_os.h"
#include "tcc_ipc_mbox.h"
#include "tcc_ipc_cmd.h"
#include "tcc_ipc_ctl.h"
#include "debug.h"
#include <tcc_robust.h>
#include "fwug.h"
#include <lvds_initializer.h>
#include "HSMManagerA53.h"

//#define IPC_DBG
#ifdef IPC_DBG
#define IPC_DEBUG(fmt, args...)   printf(fmt, ## args)
#else
#define IPC_DEBUG(fmt, args...)   do {} while(0)
#endif

static IPC_UCHAR gIPCRingBuffer[IPC_CH_MAX][MAX_IPC_RING_BUFF_SIZE];

IpcHandler 	gIPCHandler[IPC_CH_MAX];

//extern MboxDataReg mboxData[IPC_CH_MAX];//Msg(4:3447) 'mboxData' has external linkage but this declaration is not in a header file. MISRA-C:2004 Rule 8.8

static struct tcc_ipc_ctrtask_info ipcCtrTaskInfo[IPC_CH_MAX];

static IPC_INT32 ipc_write_data(IPC_CH ch, const IPC_UINT32 *cmd, const IPC_UCHAR *buff, const IPC_UINT32 size); //QAC
static IPC_INT32 ipc_read_data(IPC_CH ch, IPC_UCHAR *buff, IPC_UINT32 size,IPC_UINT32 flag);
static void ipc_init_stack(IPC_CH ch);
static IPC_INT32 ipc_control_task_create(IPC_CH ch);
static void ipc_control_task_del(IPC_CH ch);
static void ipc_set_status(IPC_CH ch, IpcStatus status);
static void ipc_set_buffer(IPC_CH ch);
static void ipc_receive_ctlcmd(IPC_CH ch, const MboxMsgReg  * pMsg);
static void ipc_receive_writecmd(IPC_CH ch, const MboxMsgReg  * pMsg);
//static void ipc_test_uboot(IPC_CH ch, const MboxMsgReg  * pMsg);
#ifdef IPC_CA53_NS
static void ipc_ca53_ns_receive_message(IPC_CH ch, const MboxMsgReg *mboxMsg);
static void ipc_ca53_ns_control_task (void *p_arg);
#endif
#ifdef IPC_CA7_NS
static void ipc_ca7_ns_receive_message(IPC_CH ch, const MboxMsgReg *mboxMsg);
static void ipc_ca7_ns_control_task (void *p_arg);
#endif
#ifdef IPC_CM4_NS
static void ipc_cm4_ns_receive_message(IPC_CH ch, const MboxMsgReg *mboxMsg);
static void ipc_cm4_ns_control_task (void *p_arg);
#endif

static struct tcc_ipc_mbox ipc_ctr_mbox[IPC_CH_MAX] = {
#ifdef IPC_CA53_S
	{ IPC_CH_CA53_S, HwMBox0_CA53_S_BASE, HwMBox0_CR5_S_BASE, INT_MBOX0_SLV_S, /* make callback function */},
#endif
#ifdef IPC_CA53_NS
	{ IPC_CH_CA53_NS, HwMBox0_CA53_NS_BASE, HwMBox0_CR5_NS_BASE, INT_MBOX0_SLV_NS, ipc_ca53_ns_receive_message},
#endif
#ifdef IPC_CA7_S
	{ IPC_CH_CA7_S, HwMBox1_CA7_S_BASE, HwMBox1_CR5_S_BASE, INT_MBOX1_SLV_S, /* make callback function */},
#endif
#ifdef IPC_CA7_NS
	{ IPC_CH_CA7_NS, HwMBox1_CA7_NS_BASE, HwMBox1_CR5_NS_BASE, INT_MBOX1_SLV_NS, ipc_ca7_ns_receive_message},
#endif
#ifdef IPC_CM4_NS
	{ IPC_CH_CM4_NS, HwMBox2_CM4_NS_BASE, HwMBox2_CR5_NS_BASE, INT_MBOX2_SLV, ipc_cm4_ns_receive_message },
#endif
};

IPC_INT32 ipc_initialize(IPC_CH ch, IPC_UINT8 intLevel)
{
	IPC_INT32 ret = IPC_SUCCESS;

	gIPCHandler[ch].ipcStatus = IPC_INIT;

	ipc_os_resouce_init(ch);
	ipc_set_buffer(ch);

	ret =ipc_control_task_create(ch);
	if(ret == IPC_SUCCESS)
	{
		IPC_DEBUG("%s, ipc %d initialized\n", __func__, ch);
		(void)ipc_mailbox_init(ch, gIPCHandler[ch].mboxReg.mbox1_base,gIPCHandler[ch].mboxReg.mbox0_base,gIPCHandler[ch].mboxReg.irq, intLevel, ipc_ctr_mbox[ch].receive_cb);
		(void)ipc_send_open(ch);
		gIPCHandler[ch].ipcStatus = IPC_OPENED;
#ifdef IPC_CM4_NS
		if(ch == IPC_CH_CM4_NS)
		{
			ipc_set_status(ch, IPC_READY);
		}
#endif
	}
	
	return ret;
}

void ipc_release(IPC_CH ch)
{
	ipc_read_wake_up(ch);			/* wake up pending thread */

	(void)ipc_send_close(ch);
	ipc_mailbox_deinit(ch);
	ipc_os_resouce_release(ch);
	ipc_control_task_del(ch);
}

static IPC_INT32 ipc_write_sys_ctrl(IPC_CH ch, IPC_UINT32 *cmd, IPC_UCHAR *buff, IPC_UINT32 size, IPC_UINT32 isAck)
{
    return ipc_send_sys_ctrl(ch, cmd, buff, size, isAck);
}

static IPC_INT32 ipc_write_data(IPC_CH ch, const IPC_UINT32 *cmd, const IPC_UCHAR *buff, const IPC_UINT32 size) //QAC
{
	IPC_INT32 ret = IPC_ERR_COMMON;

	if((cmd != NULL) && (size <= MAX_IPC_FIFO_SIZE))
	{
		if((cmd[0] == IPC_APP_ID_A53MR) || (cmd[0] == IPC_APP_ID_HSM)){
			ret = ipc_send_write(ch, cmd, buff, size, 0);
		}else{
			ret = ipc_send_write(ch, cmd, buff, size, gIPCHandler[ch].ipcOption.isAck);
		}
		if(ret ==0 )
		{
			ret = size;
		}
		else
		{
			ret = IPC_ERR_TIMEOUT;
		}
	}
	return ret;
}

IPC_INT32 ipc_write(IPC_CH ch, const IPC_UINT32 *cmd, const IPC_UCHAR *buff, const IPC_UINT32 size) //QAC
{
	IPC_INT32 ret = IPC_ERR_COMMON;

	if((cmd != NULL)&&(size > 0))
	{
		if((*cmd == IPC_APP_ID_IPC) && (gIPCHandler[ch].ipcStatus < IPC_READY)) //USER IPC
		{
			ret = IPC_ERR_NOTREADY;
		}
		else
		{
			ipc_write_lock(ch);
			ret = ipc_write_data(ch, cmd, buff, size);
			ipc_write_unlock(ch);
		}
	}

	return ret;
}

static IPC_INT32 ipc_read_data(IPC_CH ch, IPC_UCHAR *buff, IPC_UINT32 size,IPC_UINT32 flag)
{
	IPC_INT32 ret = 0;	//return read size

	if((buff != NULL)&&(size > 0))
	{
		IPC_UINT32 dataSize, readSize;
		IPC_UINT32 isReadAll = 0;

		ipc_common_lock(ch);
		gIPCHandler[ch].vTime = gIPCHandler[ch].setParam.vTime;
		gIPCHandler[ch].vMin = gIPCHandler[ch].setParam.vMin;
		ipc_common_unlock(ch);

		if(IPC_O_BLOCK != (flag & IPC_O_BLOCK))
		{
			gIPCHandler[ch].isWait = 0;
		}
		else
		{
			if((gIPCHandler[ch].vTime == 0) &&(gIPCHandler[ch].vMin == 0))
			{
				gIPCHandler[ch].vTime = MAX_READ_TIMEOUT;
				gIPCHandler[ch].vMin = size;
				isReadAll = 1;
			}
			else if(gIPCHandler[ch].vTime == 0)
			{
				gIPCHandler[ch].vTime = MAX_READ_TIMEOUT;
			}
			else if(gIPCHandler[ch].vMin == 0)
			{
				gIPCHandler[ch].vMin =1;
			}
			else
			{
				;
			}

			gIPCHandler[ch].isWait = 1;
		}

		ipc_rbuffer_lock(ch);
		dataSize = ipc_buffer_data_available(&gIPCHandler[ch].readRingBuffer);
		ipc_rbuffer_unlock(ch);

		if(dataSize < size)
		{
			if(gIPCHandler[ch].isWait == 1)
			{
				(void)ipc_read_wait_event_timeout(ch, gIPCHandler[ch].vTime*100);

				ipc_rbuffer_lock(ch);
				dataSize = ipc_buffer_data_available(&gIPCHandler[ch].readRingBuffer);
				ipc_rbuffer_unlock(ch);

				if((dataSize < gIPCHandler[ch].vMin)&&(isReadAll==0))
				{
					readSize = 0;
				}
				else
				{
					if(dataSize <= size)
					{
						readSize = dataSize;
					}
					else
					{
						readSize = size;
					}
				}
			}
			else
			{
				readSize = dataSize;
			}
		}
		else
		{
			readSize = size;
		}

		if(readSize !=0)
		{
			ipc_rbuffer_lock(ch);
			ret = ipc_pop_buffer(&gIPCHandler[ch].readRingBuffer, buff, readSize);
			ipc_rbuffer_unlock(ch);
			if(ret == IPC_BUFFER_OK)
			{
				ret = readSize;
			}
			else
			{
				ret = IPC_ERR_READ;
			}
		}
	}

	if(gIPCHandler[ch].isWait == 1)
	{
		ipc_read_clear_event(ch);
	}
	
	return ret;
}


IPC_INT32 ipc_read(IPC_CH ch, IPC_UCHAR *buff, IPC_UINT32 size, IPC_UINT32 flag)
{
	IPC_INT32 ret = IPC_ERR_COMMON;

	if((buff != NULL)&&(size > 0))
	{
		ipc_read_lock(ch);
		if(gIPCHandler[ch].ipcStatus < IPC_READY)
		{
			ret = IPC_ERR_NOTREADY;
		}
		else
		{
			ret = ipc_read_data(ch, buff, size, flag);
		}
		ipc_read_unlock(ch);
	}

	return ret;
}

IPC_INT32 ipc_ping_test(IPC_CH ch, tcc_ipc_ping_info * pingInfo)
{
	IPC_INT32 ret = IPC_ERR_COMMON;
	IpcHandler *pIPCHandler = &gIPCHandler[ch];

	if(pingInfo != NULL)
	{
		ret = IPC_SUCCESS;
		/* Check IPC */
		if(pIPCHandler->ipcStatus <= IPC_INIT)
		{
			pingInfo->pingResult = IPC_PING_ERR_INIT;
			ret = IPC_ERR_COMMON;
		}

		if(ret == IPC_SUCCESS)
		{
			if(pIPCHandler->ipcStatus < IPC_READY)
			{
				ret = IPC_ERR_NOTREADY;
			}
			#if 0 //codesonar
			else
			{
				ret = IPC_SUCCESS;
			}
			#endif
		}

		if(ret == IPC_SUCCESS)
		{
			IPC_INT32 startTime, endTime;
			
			ipc_write_lock(ch);

			startTime = ipc_get_msec();

			ret = ipc_send_ping(ch);
			if(ret == IPC_SUCCESS)
			{
				pingInfo->pingResult = IPC_PING_SUCCESS;
			}
			else
			{
				if(ret == IPC_ERR_TIMEOUT)
				{
					pingInfo->pingResult = IPC_PING_ERR_RESPOND;
				}
				else if (ret == IPC_ERR_RECEIVER_NOT_SET)
				{
					pingInfo->pingResult = IPC_PING_ERR_RECEIVER_MBOX;
				}
				else if (ret == IPC_ERR_RECEIVER_DOWN)
				{
					pingInfo->pingResult = IPC_PING_ERR_SEND;
				}
				else if (ret == IPC_ERR_NOTREADY)
				{
					pingInfo->pingResult = IPC_PING_ERR_NOT_READY;
				}
				else
				{
					pingInfo->pingResult = IPC_PING_ERR_SENDER_MBOX;
				}
				ret = IPC_ERR_NOTREADY;
			}

			ipc_write_unlock(ch);
			
			endTime =  ipc_get_msec();

			pingInfo->responseTime = (uint32)(endTime - startTime); //msec
		}
	}
	return ret;
}

void ipc_flush(IPC_CH ch)
{
	ipc_rbuffer_lock(ch);
	ipc_buffer_flush(&gIPCHandler[ch].readRingBuffer);
	ipc_rbuffer_unlock(ch);
}

void ipc_struct_init(IPC_CH ch, IpcHandler *ipcHandler)
{
	ipcHandler->ipcStatus = IPC_NULL;

	ipcHandler->mboxReg.mbox0_base = ipc_ctr_mbox[ch].base0; //AP
	ipcHandler->mboxReg.mbox1_base = ipc_ctr_mbox[ch].base1; //MICOM
	ipcHandler->mboxReg.irq = ipc_ctr_mbox[ch].irq;

	ipcHandler->setParam.vTime = 0;
	ipcHandler->setParam.vMin= 0;
	ipcHandler->vTime = 0;
	ipcHandler->vMin = 0;
	ipcHandler->isWait =0;
}

static void ipc_set_status(IPC_CH ch, IpcStatus status)
{
	gIPCHandler[ch].ipcStatus = status;
}

IpcStatus ipc_get_status(IPC_CH ch)
{
	return gIPCHandler[ch].ipcStatus;
}

static void ipc_set_buffer(IPC_CH ch)
{	
	ipc_wbuffer_lock(ch);
	ipc_buffer_init(&gIPCHandler[ch].readRingBuffer, (IPC_UCHAR*)&(gIPCRingBuffer[ch]), MAX_IPC_RING_BUFF_SIZE);
	ipc_wbuffer_unlock(ch);
}

static void ipc_init_stack(IPC_CH ch)
{
	OSAL_MemSet((void*)ipcCtrTaskInfo[ch].IPC_ControlTaskStk, 0x00, IPC_TASK_START_STK_SIZE);
}

static IPC_INT32 ipc_control_task_create(IPC_CH ch)
{
	IPC_INT32 ret = IPC_SUCCESS;	//codesonar

	ipc_init_stack(ch);

#ifdef IPC_CA53_NS
	if(ch == IPC_CH_CA53_NS)
	{
		ret = OSAL_QueueCreate((uint32 *)&(ipcCtrTaskInfo[ch].ipcControlQID), (const uint8 *)"CA53 Control Queue", MAX_QUEUE_DEPTH, sizeof(MboxMsgReg), 0);
		if ( ret == OSAL_ERR_NONE)
		{
			ret = OSAL_TaskCreate((uint32 * )&(ipcCtrTaskInfo[ch].IPC_ControlTask_ID), (const uint8 *)"CA53 control task",
							(OSAL_TASK_PTR)ipc_ca53_ns_control_task, (const uint32 *)&(ipcCtrTaskInfo[ch].IPC_ControlTaskStk[0]),
							IPC_TASK_START_STK_SIZE, IPC_CONTROL_TASK_PRIO, 0);
		}
	}
#endif
#ifdef IPC_CA7_NS
	if(ch == IPC_CH_CA7_NS)
	{
		ret = OSAL_QueueCreate((uint32 *)&(ipcCtrTaskInfo[ch].ipcControlQID), (const uint8 *)"CA7 Control Queue", MAX_QUEUE_DEPTH, sizeof(MboxMsgReg), 0);
		if ( ret == OSAL_ERR_NONE)
		{
			ret = OSAL_TaskCreate((uint32 * )&(ipcCtrTaskInfo[ch].IPC_ControlTask_ID), (const uint8 *)"CA7 control task",
							(OSAL_TASK_PTR)ipc_ca7_ns_control_task, (const uint32 *)&(ipcCtrTaskInfo[ch].IPC_ControlTaskStk[0]),
							IPC_TASK_START_STK_SIZE, IPC_CONTROL_TASK_PRIO, 0);
		}
	}
#endif
#ifdef IPC_CM4_NS
	if(ch == IPC_CH_CM4_NS)
	{
		ret = OSAL_QueueCreate((uint32 *)&(ipcCtrTaskInfo[ch].ipcControlQID), (const uint8 *)"CM4 Control Queue", MAX_QUEUE_DEPTH, sizeof(MboxMsgReg), 0);
		if ( ret == OSAL_ERR_NONE)
		{
			ret = OSAL_TaskCreate((uint32 * )&(ipcCtrTaskInfo[ch].IPC_ControlTask_ID), (const uint8 *)"CM4 control task",
							(OSAL_TASK_PTR)ipc_cm4_ns_control_task, (const uint32 *)&(ipcCtrTaskInfo[ch].IPC_ControlTaskStk[0]),
							IPC_TASK_START_STK_SIZE, IPC_CONTROL_TASK_PRIO, 0);
		}
	}
#endif

	if(ret != OSAL_ERR_NONE)
	{
		ret = IPC_ERR_COMMON;
	}

	return ret;

}

static void ipc_control_task_del(IPC_CH ch)
{
	(void) OSAL_QueueDelete(ipcCtrTaskInfo[ch].ipcControlQID);
	(void) OSAL_TaskDelete(ipcCtrTaskInfo[ch].IPC_ControlTask_ID);
}

static void ipc_receive_ctlcmd(IPC_CH ch, const MboxMsgReg  * pMsg)
{
	if(pMsg != NULL)
	{
		IPC_UINT32 	seqID = pMsg->reg[1];
		IpcCmdID	cmdID = (IpcCmdID)(pMsg->reg[2] & CMD_ID_MASK); //GHC Warning : enumerated type mixed with another type
		IPC_UINT32	ack = gIPCHandler[ch].ipcOption.isAck;

		switch(cmdID)
		{
			case IPC_OPEN:
				ipc_set_status(ch, IPC_READY);
				if(ack == IPC_O_ACK)
				{
					(void)ipc_send_ack(ch, seqID, CTL_CMD, pMsg->reg[2]);
				}
				break;
			case IPC_CLOSE:
				gIPCHandler[ch].ipcStatus = IPC_INIT;
				OSAL_MemSet((IPC_UCHAR*)&(gIPCRingBuffer[ch]), 0, MAX_IPC_RING_BUFF_SIZE);
				ipc_buffer_overflow_wake_up(ch, READ_BUF_CLOSE_BIT);
				break;
			case IPC_SEND_PING:
				if(ack == IPC_O_ACK)
				{
					(void)ipc_send_ack(ch, seqID, CTL_CMD, pMsg->reg[2]);
				}
				break;
			case IPC_ACK:
			default:
				break;
		}
	}
}

/*receive read cmd : other prosseor write my read buffer */
static void ipc_receive_writecmd(IPC_CH ch, const MboxMsgReg  * pMsg)
{
	IPC_INT32 ret =IPC_BUFFER_ERROR;
	
	if(pMsg != NULL)
	{
		IPC_UINT32 	seqID = pMsg->reg[1];
		IpcCmdID	cmdID = (IpcCmdID)(pMsg->reg[2] & CMD_ID_MASK);//GHC Warning : enumerated type mixed with another type
		IPC_UINT32	ack = gIPCHandler[ch].ipcOption.isAck;

		switch(cmdID)
		{
			case IPC_WRITE:
				{
					IPC_UINT32 readSize;
					IPC_UINT32 idx;

					readSize = pMsg->reg[3];
					idx = pMsg->sel_dataIdx;

					if(idx < MAX_MBOX_DATA_IDX)
					{
						if((readSize > 0) && (readSize <= MAX_IPC_FIFO_SIZE))
						{
							IPC_UINT32 freeSpace;
							IPC_UCHAR * buffer = (IPC_UCHAR *) &(mboxData[ch].data[idx]);
							IPC_RINGBUF * pRingBuffer = &gIPCHandler[ch].readRingBuffer;

							ipc_rbuffer_lock(ch);

							freeSpace = ipc_buffer_free_space(&gIPCHandler[ch].readRingBuffer);
							if(freeSpace > readSize)
							{
								ret = ipc_push_buffer(pRingBuffer, buffer,readSize);

								if(ret  > 0)
								{
									ret = IPC_SUCCESS;
								}
								else
								{
									ret = IPC_ERR_BUFFER;
								}
							}
							else
							{
								ipc_buffer_overflow_wake_up(ch, READ_BUF_OVERFLOW_BIT);
								ret = ipc_push_buffer_overwrite(pRingBuffer, buffer, readSize);
								if(ret  > 0)
								{
									ret = IPC_SUCCESS;
								}
								else
								{
									ret = IPC_ERR_BUFFER;
								}
							}
							ipc_rbuffer_unlock(ch);
						}
					}
					if(ret ==IPC_BUFFER_OK)
					{
						if(ack == IPC_O_ACK)
						{
							ret = ipc_send_ack(ch, seqID, WRITE_CMD, pMsg->reg[2]);
						}
						
						if((ack == IPC_O_ACK) && (ret <0))
						{
							ret =IPC_ERR_RECEIVER_DOWN;
						}
						else
						{
							if(gIPCHandler[ch].isWait ==1)
							{
								IPC_INT32  dataSize;
								dataSize = ipc_buffer_data_available(&gIPCHandler[ch].readRingBuffer);
								if(gIPCHandler[ch].vMin  <= (IPC_UINT32)dataSize )
								{
									ipc_read_wake_up(ch);
								}
							}
						}
					}
				}
				break;
			default:
				break;
		}
	}
}

/* GHC Warning : declared but never referenced
static void ipc_test_uboot(IPC_CH ch, const MboxMsgReg  * pMsg)
{
	if(pMsg != NULL)
	{
		static IPC_UINT8 gIPCUbootBuffer[MAX_IPC_FIFO_SIZE];
		IPC_UINT32 cmd[8];
		IPC_INT32 ret;
		IPC_UINT32 idx;
		IPC_UCHAR * buffer;

		idx = pMsg->sel_dataIdx;
		
		if(idx < MAX_MBOX_DATA_IDX)
		{
			OSAL_MemSet(gIPCUbootBuffer, 0, MAX_IPC_FIFO_SIZE);
			
			buffer = (IPC_UCHAR *) &(mboxData[ch].data[idx]);

			OSAL_MemCopy(gIPCUbootBuffer, buffer, MAX_IPC_FIFO_SIZE);

			cmd[0] = pMsg->reg[0];
			cmd[1] = pMsg->reg[1];
			cmd[2] = pMsg->reg[2];
			cmd[3] = pMsg->reg[3];
			cmd[4] = pMsg->reg[4];
			cmd[5] = pMsg->reg[5];
			cmd[6] = pMsg->reg[6];
			cmd[7] = pMsg->reg[7];
			
			ret = ipc_write(ch, cmd, gIPCUbootBuffer, MAX_IPC_FIFO_SIZE);
			if(ret < IPC_SUCCESS) {
				IPC_DEBUG("%s, U-BOOT WRITE - ERROR\n", __func__);
			} else {
				IPC_DEBUG("%s, U-BOOT WRITE - SUCCESS\n", __func__);
			}
		}
	}

}
*/

static void ipc_telechips_sys_ctrl(IPC_CH ch, const MboxMsgReg  * pMsg)
{  
    int idx = 0; 
    IPC_UCHAR *buffer = NULL;
    IPC_UINT32 userType = 0;
    IPC_UINT32 size = 0;
    IPC_UINT32 cmd[8] = {0x00, };

	if(pMsg != NULL)
	{
        // Test Code Area
        userType = pMsg->reg[1] & CMD_USER_MASK;
        if (pMsg->sel_dataIdx < MAX_MBOX_DATA_IDX)
        {
            size = mboxData[ch].data_size * sizeof(IPC_UINT32); 
            buffer = (IPC_UCHAR *) &(mboxData[ch].data[pMsg->sel_dataIdx]); // From Data FiFo if needed.
        }
        else
        {
            size = 0;
            IPC_DEBUG("%s, Invalid data index[%d]\n", __func__, pMsg->sel_dataIdx);
        }

        IPC_DEBUG("%s, userType[%d] [%8X]\n", __func__, userType, userType);
        IPC_DEBUG("%s, received cmd  fifo : 0x", __func__);
        for (idx = 0; idx < MAX_MBOX_CMD_FIFO_CNT; idx++)
        {
            IPC_DEBUG("%08X", pMsg->reg[idx]);
            if (idx == MAX_MBOX_CMD_FIFO_CNT - 1)
                IPC_DEBUG("\n");
        }
        IPC_DEBUG("%s, received data fifo : 0x", __func__);
        for (idx = 0; idx < MAX_MBOX_DATA_FIFO_CNT; idx++)
        {
            IPC_DEBUG("%08X", buffer[idx]);
            if (idx == MAX_MBOX_DATA_FIFO_CNT -1)
                IPC_DEBUG("\n");
        }

        switch (userType)
        {
            case TCC_SYS_TST00:
                break;
		case TCC_SYS_LVDS_CMD:
		#ifndef TCC_IPC_SDK_V180_LVDS
				ipc_lvds_ctrl(ch, pMsg);
		#endif
				break;
            default:
                IPC_DEBUG("%s, Undefined UserType [%u]\n", __func__, userType);
        }

        // For Echo Test 
        cmd[0] = pMsg->reg[0];        
        cmd[1] = pMsg->reg[1];        
        cmd[2] = pMsg->reg[2];
        cmd[3] = pMsg->reg[3];    
        cmd[4] = pMsg->reg[4];    
        cmd[5] = pMsg->reg[5];    
        cmd[6] = pMsg->reg[6];    
        cmd[7] = pMsg->reg[7];    

        ipc_write_sys_ctrl(ch, cmd, buffer, size, IPC_O_NONACK);  
        // The End of Test Code Area
	}
    else
    {
        IPC_DEBUG("%s, Invalid Parameter : pMsg is null\n", __func__);
    }
}

static void ipc_custom_sys_ctrl(IPC_CH ch, const MboxMsgReg  * pMsg)
{
    int idx = 0;
    IPC_UCHAR *buffer = NULL;
    IPC_UINT32 userType = 0;
    IPC_UINT32 size = 0;
    IPC_UINT32 cmd[8] = {0x00, };

	if(pMsg != NULL)
	{
        // Test Code Area
        userType = pMsg->reg[1] & CMD_USER_MASK;
        if (pMsg->sel_dataIdx < MAX_MBOX_DATA_IDX)
        {
            size = mboxData[ch].data_size * sizeof(IPC_UINT32); 
            buffer = (IPC_UCHAR *) &(mboxData[ch].data[pMsg->sel_dataIdx]); // From Data FiFo if needed.
        }
        else
        {
            size = 0;
            IPC_DEBUG("%s, Invalid data index[%d]\n", __func__, pMsg->sel_dataIdx);
        }

        IPC_DEBUG("%s, userType[%d] [0x%8X]\n", __func__, userType, userType);
        IPC_DEBUG("%s, received cmd  fifo : 0x", __func__);
        for (idx = 0; idx < MAX_MBOX_CMD_FIFO_CNT; idx++)
        {
            IPC_DEBUG("%08X", pMsg->reg[idx]);
            if (idx == MAX_MBOX_CMD_FIFO_CNT - 1)
                IPC_DEBUG("\n");
        }
        IPC_DEBUG("%s, received data fifo size[%d] : 0x", __func__, size);
        for (idx = 0; idx < MAX_MBOX_DATA_FIFO_CNT; idx++)
        {
            IPC_DEBUG("%08X", buffer[idx]);
            if (idx == MAX_MBOX_DATA_FIFO_CNT -1)
                IPC_DEBUG("\n");
        }

        switch (userType)
        {
            case CST_SYS_TST00:
                break;
            case CST_SYS_TST01:
                break; 
            default:
                IPC_DEBUG("%s, Undefined UserType [%u]\n", __func__, userType);
        }
       
        // For Echo Test 
        cmd[0] = pMsg->reg[0];        
        cmd[1] = pMsg->reg[1];        
        cmd[2] = pMsg->reg[2];
        cmd[3] = pMsg->reg[3];    
        cmd[4] = pMsg->reg[4];    
        cmd[5] = pMsg->reg[5];    
        cmd[6] = pMsg->reg[6];    
        cmd[7] = pMsg->reg[7];    

        ipc_write_sys_ctrl(ch, cmd, buffer, size, IPC_O_NONACK);  
        // The End of Test Code Area
	}
    else
    {
        IPC_DEBUG("%s, Invalid Parameter : pMsg is null\n", __func__);
    }
}

#ifdef IPC_CA53_NS
static void ipc_ca53_ns_receive_message(IPC_CH ch, const MboxMsgReg *mboxMsg)
{
	static MboxMsgReg  ReceivedMsg[MAX_CMD_TYPE]; //QAC
	
	if(mboxMsg != NULL)
	{
		IpcCmdType	cmdType;
		IpcCmdID	cmdID ;
		IpcCmdID	srcCmdID;
		IPC_UINT32	appID;
		IPC_UINT32	ack;
		IPC_UINT8	sendMsg = false;

		appID = mboxMsg->reg[0];
		cmdType = (IpcCmdType)((mboxMsg->reg[2] & CMD_TYPE_MASK ) >>16);//GHC Warning : enumerated type mixed with another type
		cmdID = (IpcCmdID)(mboxMsg->reg[2] & CMD_ID_MASK);//GHC Warning : enumerated type mixed with another type
		srcCmdID = (IpcCmdID)(mboxMsg->reg[3]);//GHC Warning : enumerated type mixed with another type

		ack = gIPCHandler[IPC_CH_CA53_NS].ipcOption.isAck;

		if((appID == IPC_APP_ID_UBOOT) || (appID == IPC_APP_ID_ARMTF) || (appID == IPC_APP_ID_A53MR))//Msg(4:3397) Binary operator other than + - * / % used with binary operator of different precedence. Extra parentheses recommended. MISRA-C:2004 Rule 12.1
		{
			cmdType = (IpcCmdType)(0); //GHC Warning : enumerated type mixed with another type
			sendMsg = true;
		}
		else if(appID == IPC_APP_ID_FWUG)
		{
			cmdType = (IpcCmdType)(0); //GHC Warning : enumerated type mixed with another type
			sendMsg = true;
		}
		else if(appID == IPC_APP_ID_HSM)
		{
			cmdType = 0;
			sendMsg = true;
		}
		else if(appID == IPC_APP_ID_IPC)
		{
			if(cmdType < MAX_CMD_TYPE)
			{
				if((ack == IPC_O_ACK) && (cmdID == IPC_ACK) && (srcCmdID != IPC_OPEN))
				{
					ipc_cmd_wake_up(ch, cmdType,mboxMsg->reg[1]) ;
				}
				else if((ack == IPC_O_ACK) && (cmdID == IPC_ACK))
				{
					ipc_set_status(ch, IPC_READY);
				}
				else
				{
					sendMsg = true;
				}
			}
		}
		else
		{
			/* unknown app id */
		}

		if(sendMsg == true)
		{
			ReceivedMsg[cmdType].reg[0] = mboxMsg->reg[0];
			ReceivedMsg[cmdType].reg[1] = mboxMsg->reg[1];
			ReceivedMsg[cmdType].reg[2] = mboxMsg->reg[2];
			ReceivedMsg[cmdType].reg[3] = mboxMsg->reg[3];
			ReceivedMsg[cmdType].reg[4] = mboxMsg->reg[4];
			ReceivedMsg[cmdType].reg[5] = mboxMsg->reg[5];
			ReceivedMsg[cmdType].reg[6] = mboxMsg->reg[6];
			ReceivedMsg[cmdType].reg[7] = mboxMsg->reg[7];
			ReceivedMsg[cmdType].sel_dataIdx = mboxMsg->sel_dataIdx;

			(void)OSAL_QueuePut(ipcCtrTaskInfo[ch].ipcControlQID,  (void *)&ReceivedMsg[cmdType], sizeof(MboxMsgReg), 0, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
		}
	}
}

static void ipc_ca53_ns_control_task(void *p_arg)
{
	MboxMsgReg	cpyMsg;
	//int32 i;//unused
	uint32 msgSize;
	int32 err = OSAL_ERR_NONE;

	cpyMsg.reg[0] = 0x0;
	cpyMsg.reg[1] = 0x0;
	cpyMsg.reg[2] = 0x0;
	cpyMsg.reg[3] = 0x0;
	cpyMsg.reg[4] = 0x0;
	cpyMsg.reg[5] = 0x0;
	cpyMsg.reg[6] = 0x0;
	cpyMsg.reg[7] = 0x0;
	cpyMsg.sel_dataIdx = 0x0;

	while(1)
	{
		msgSize = 0;
		err = OSAL_QueueGet(ipcCtrTaskInfo[IPC_CH_CA53_NS].ipcControlQID, (void *)&cpyMsg, sizeof(MboxMsgReg), (uint32 *)&msgSize, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);

		if((err == OSAL_ERR_NONE)&&(msgSize > 0))
		{
			IpcCmdType cmdType = 0;
			IPC_UINT32 appIden = 0;

			appIden = cpyMsg.reg[0];
			cmdType = (IpcCmdType)((cpyMsg.reg[2] & CMD_TYPE_MASK ) >> 16); //fix casting error

			if(appIden == IPC_APP_ID_UBOOT)
			{
#ifndef TCC_IPC_SDK_V180_LVDS
				IPC_UINT16 sysType = 0;
		            sysType = (cpyMsg.reg[1] & CMD_SYS_MASK) >> 16;
		                switch (sysType)
		                {
		                    case TCC_SYS_TYPE:
		                        ipc_telechips_sys_ctrl(IPC_CH_CA53_NS, (const MboxMsgReg *)&cpyMsg);
		                        break;
		                    case CST_SYS_TYPE:
		                        ipc_custom_sys_ctrl(IPC_CH_CA53_NS, (const MboxMsgReg *)&cpyMsg);
		                        break;
		                    default:
		                        IPC_DEBUG("%s, Invalid sysType : %u\n", __func__, sysType);
		                }
#else
				ipc_lvds_ctrl(IPC_CH_CA53_NS, (const MboxMsgReg *)&cpyMsg);
#endif
			}
			else if(appIden == IPC_APP_ID_FWUG)
			{
				uint32 cmd;
				cmd = cpyMsg.reg[1];

				FWUG_Start(cmd);
			}
			else if(appIden == IPC_APP_ID_HSM)
			{
				IPC_UINT32 readSize = cpyMsg.reg[4];
				IPC_UINT32 idx = cpyMsg.sel_dataIdx;
				IPC_UINT8 *buffer = (IPC_UINT8 *) &(mboxData[IPC_CH_CA53_NS].data[idx]);
				TCCTHSM_ReceiveMboxData(buffer, readSize);
			}
			else if(appIden == IPC_APP_ID_IPC)
			{
				switch(cmdType)
				{
					case CTL_CMD:
						ipc_receive_ctlcmd(IPC_CH_CA53_NS, (const MboxMsgReg *)&cpyMsg);
						break;
					case WRITE_CMD:
						ipc_receive_writecmd(IPC_CH_CA53_NS, (const MboxMsgReg *)&cpyMsg);
						break;
					default:
						break;
				}
			}
			else if(appIden == IPC_APP_ID_ARMTF)
			{
				RebootCmdType RebootType;
				RebootType = (RebootCmdType)((cpyMsg.reg[2] & CMD_TYPE_MASK ) >>16);//GHC Warning : enumerated type mixed with another type
				switch(RebootType)
				{
					case CMD_A53_REBOOT:
						IPC_DEBUG("[%s] Coretex-A53 Reset Request\n", __func__);
						robust_a53_reboot(appIden);
						break;
					default:
						break;
				}
			}else if (appIden == IPC_APP_ID_A53MR)
			{
				RebootCmdType RebootType;
				RebootType = (RebootCmdType)((cpyMsg.reg[2] & CMD_TYPE_MASK ) >>16);//GHC Warning : enumerated type mixed with another type
				switch(RebootType)
				{
					case CMD_A7S_MCP:
						IPC_DEBUG("[%s] Coretex-A7S MEMCPY Done\n", __func__);
						a7s_wakeup();
						break;
					default:
						break;
				}

			}

			else
			{
				/* unknown app id */
			}
		}
	}
}

#endif

#ifdef IPC_CA7_NS
static void ipc_ca7_ns_receive_message(IPC_CH ch, const MboxMsgReg *mboxMsg)
{
	static MboxMsgReg  ReceivedMsg[MAX_CMD_TYPE]; //QAC
	if(mboxMsg != NULL)
	{
		IpcCmdType	cmdType;
		IpcCmdID	cmdID ;
		IpcCmdID	srcCmdID;
		IPC_UINT32	appID;
		IPC_UINT32	ack;

		appID = mboxMsg->reg[0];
		cmdType = (IpcCmdType)((mboxMsg->reg[2] & CMD_TYPE_MASK ) >>16);//GHC Warning : enumerated type mixed with another type
		cmdID = (IpcCmdID)(mboxMsg->reg[2] & CMD_ID_MASK);//GHC Warning : enumerated type mixed with another type
		srcCmdID = (IpcCmdID)(mboxMsg->reg[3]);//GHC Warning : enumerated type mixed with another type

		ack = gIPCHandler[IPC_CH_CA7_NS].ipcOption.isAck;


		if((appID == IPC_APP_ID_UBOOT) || (appID == IPC_APP_ID_A7SR))
		{
			ReceivedMsg[0].reg[0] = mboxMsg->reg[0];
			ReceivedMsg[0].reg[1] = mboxMsg->reg[1];
			ReceivedMsg[0].reg[2] = mboxMsg->reg[2];
			ReceivedMsg[0].reg[3] = mboxMsg->reg[3];
			ReceivedMsg[0].reg[4] = mboxMsg->reg[4];
			ReceivedMsg[0].reg[5] = mboxMsg->reg[5];
			ReceivedMsg[0].reg[6] = mboxMsg->reg[6];
			ReceivedMsg[0].reg[7] = mboxMsg->reg[7];
			ReceivedMsg[0].sel_dataIdx = mboxMsg->sel_dataIdx;

			(void)OSAL_QueuePut(ipcCtrTaskInfo[ch].ipcControlQID,  (void *)&ReceivedMsg[0], sizeof(MboxMsgReg), 0, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
		}
		else if(appID == IPC_APP_ID_IPC)
		{
			if(cmdType < MAX_CMD_TYPE)
			{
				if((ack == IPC_O_ACK) && (cmdID == IPC_ACK) && (srcCmdID != IPC_OPEN))
				{
					ipc_cmd_wake_up(ch, cmdType,mboxMsg->reg[1]) ;
				}
				else if((ack == IPC_O_ACK) && (cmdID == IPC_ACK))
				{
					ipc_set_status(ch, IPC_READY);
				}
				else
				{
					ReceivedMsg[cmdType].reg[0] = mboxMsg->reg[0];
					ReceivedMsg[cmdType].reg[1] = mboxMsg->reg[1];
					ReceivedMsg[cmdType].reg[2] = mboxMsg->reg[2];
					ReceivedMsg[cmdType].reg[3] = mboxMsg->reg[3];
					ReceivedMsg[cmdType].reg[4] = mboxMsg->reg[4];
					ReceivedMsg[cmdType].reg[5] = mboxMsg->reg[5];
					ReceivedMsg[cmdType].reg[6] = mboxMsg->reg[6];
					ReceivedMsg[cmdType].reg[7] = mboxMsg->reg[7];
					ReceivedMsg[cmdType].sel_dataIdx = mboxMsg->sel_dataIdx;

					(void)OSAL_QueuePut(ipcCtrTaskInfo[ch].ipcControlQID,  (void *)&ReceivedMsg[cmdType], sizeof(MboxMsgReg), 0, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
				}
			}
		}
		else
		{
			/* unknown app id */
		}
	}
}

static void ipc_ca7_ns_control_task(void *p_arg)
{
	MboxMsgReg	cpyMsg;
	//int32 i;//unused
	uint32 msgSize;
	int32 err = OSAL_ERR_NONE;

	cpyMsg.reg[0] = 0x0;
	cpyMsg.reg[1] = 0x0;
	cpyMsg.reg[2] = 0x0;
	cpyMsg.reg[3] = 0x0;
	cpyMsg.reg[4] = 0x0;
	cpyMsg.reg[5] = 0x0;
	cpyMsg.reg[6] = 0x0;
	cpyMsg.reg[7] = 0x0;
	cpyMsg.sel_dataIdx = 0x0;

	while(1)
	{
		msgSize = 0;
		err = OSAL_QueueGet(ipcCtrTaskInfo[IPC_CH_CA7_NS].ipcControlQID, (void *)&cpyMsg, sizeof(MboxMsgReg), (uint32 *)&msgSize, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);

		if((err == OSAL_ERR_NONE)&&(msgSize > 0))
		{
			IpcCmdType cmdType;
			IPC_UINT32 appID;
			
			cmdType = (IpcCmdType)((cpyMsg.reg[2] & CMD_TYPE_MASK ) >>16);//GHC Warning : enumerated type mixed with another type
			appID = cpyMsg.reg[0];

			if(appID == IPC_APP_ID_UBOOT)
			{
				//ipc_test_uboot(IPC_CH_CA7_NS, (const MboxMsgReg *)&cpyMsg);
			}
			else if(appID == IPC_APP_ID_IPC)
			{
				switch(cmdType)
				{
					case CTL_CMD:
						ipc_receive_ctlcmd(IPC_CH_CA7_NS, (const MboxMsgReg *)&cpyMsg);
						break;
					case WRITE_CMD:
						ipc_receive_writecmd(IPC_CH_CA7_NS, (const MboxMsgReg *)&cpyMsg);
						break;
					default:
						break;
				}
			}
			else if (appID == IPC_APP_ID_A7SR)
			{
				RebootCmdType RebootType;
				RebootType = (RebootCmdType)((cpyMsg.reg[2] & CMD_TYPE_MASK ) >>16); //GHC Warning : enumerated type mixed with another type
				switch(RebootType)
				{
					case CMD_A7S_REBOOT:
						IPC_DEBUG("Robust Coretex-A7 Reset Request %x \n", appID);
						robust_a7s_reboot(appID);
						break;
					default:
						break;
				}

			}
			else
			{
				/* unknown app id */
			}
		}
	}
}

#endif

#ifdef IPC_CM4_NS
static void ipc_cm4_ns_receive_message(IPC_CH ch, const MboxMsgReg *mboxMsg)
{
	static MboxMsgReg  ReceivedMsg; //QAC

	if(mboxMsg != NULL)
	{
		ReceivedMsg.reg[0] = mboxMsg->reg[0];
		ReceivedMsg.reg[1] = mboxMsg->reg[1];
		ReceivedMsg.reg[2] = mboxMsg->reg[2];
		ReceivedMsg.reg[3] = mboxMsg->reg[3];
		ReceivedMsg.reg[4] = mboxMsg->reg[4];
		ReceivedMsg.reg[5] = mboxMsg->reg[5];
		ReceivedMsg.reg[6] = mboxMsg->reg[6];
		ReceivedMsg.reg[7] = mboxMsg->reg[7];

		(void)OSAL_QueuePut(ipcCtrTaskInfo[ch].ipcControlQID,  (void *)&ReceivedMsg, sizeof(MboxMsgReg), 0, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
	}
}

static void ipc_cm4_ns_control_task(void *p_arg)
{
    IPC_CH ch = IPC_CH_CM4_NS;
	MboxMsgReg	cpyMsg;
	uint32 msgSize = 0;
	int32 err = OSAL_ERR_NONE;

	cpyMsg.reg[0] = 0x0;
	cpyMsg.reg[1] = 0x0;
	cpyMsg.reg[2] = 0x0;
	cpyMsg.reg[3] = 0x0;
	cpyMsg.reg[4] = 0x0;
	cpyMsg.reg[5] = 0x0;
	cpyMsg.reg[6] = 0x0;
	cpyMsg.reg[7] = 0x0;

	while(1)
	{
		err = OSAL_QueueGet(ipcCtrTaskInfo[IPC_CH_CM4_NS].ipcControlQID, (void *)&cpyMsg, sizeof(MboxMsgReg), (uint32 *)&msgSize, OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);

		if((err == OSAL_ERR_NONE)&&(msgSize > 0))
		{
	        IPC_INT32 ret =IPC_BUFFER_ERROR;
			IPC_UINT32 readSize;

			readSize = cpyMsg.reg[4];
			if((readSize > 0) && (readSize <= MAX_IPC_FIFO_SIZE))
			{
				IPC_UINT32 freeSpace = 0;
				//IPC_UCHAR buffer[MAX_IPC_FIFO_SIZE] = {0, }; //QAC Msg(4:0686) Array has fewer initializers than its declared size.
				IPC_UCHAR buffer[MAX_IPC_FIFO_SIZE];
				IPC_RINGBUF * pRingBuffer = &gIPCHandler[ch].readRingBuffer;

				OSAL_MemSet((void *)buffer, 0x00, MAX_IPC_FIFO_SIZE);
				ipc_rbuffer_lock(ch);
				freeSpace = ipc_buffer_free_space(&gIPCHandler[ch].readRingBuffer);
				if(freeSpace > readSize)
				{
					ipc_mailbox_get_data(ch, buffer, readSize);
					ret = ipc_push_buffer(pRingBuffer, buffer, readSize);
					if(ret  > 0)
					{
						ret = IPC_SUCCESS;
					}
					else
					{
						ret = IPC_ERR_BUFFER;
					}
				}
				else
				{
					ipc_buffer_overflow_wake_up(ch, READ_BUF_OVERFLOW_BIT);
					ret = ipc_push_buffer_overwrite(pRingBuffer, buffer, readSize);
					if(ret  > 0)
					{
						ret = IPC_SUCCESS;
					}
					else
					{
						ret = IPC_ERR_BUFFER;
					}
				}
				ipc_rbuffer_unlock(ch);
			}

			if(ret == IPC_BUFFER_OK)
			{
				if(gIPCHandler[ch].isWait ==1)
				{
					IPC_INT32  dataSize;
					dataSize = ipc_buffer_data_available(&gIPCHandler[ch].readRingBuffer);
					if(gIPCHandler[ch].vMin  <= (IPC_UINT32)dataSize )
					{
						ipc_read_wake_up(ch);
					}
				}
			}
		}
	}
}

#endif

