/****************************************************************************************
 *   FileName    : tcc_ipc_ctl.h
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

#ifndef __TCC_IPC_CTL_H__
#define __TCC_IPC_CTL_H__

#define MAX_READ_TIMEOUT       50      //ms

#define PING_DATA_SIZE			64
#define PING_RESPONSE_SIGN		0x5A

#define MAX_IPC_RING_BUFF_SIZE	2048
#define MAX_IPC_FIFO_SIZE	512

#define IPC_TASK_START_STK_SIZE 256

#define MAX_QUEUE_DEPTH     4

typedef struct _IpcMsgInfo{
	IPC_UINT32 _seqID;		/* sequential ID */
	IPC_UINT32 cmdType;
	IPC_UINT32 cmdID;
	IPC_UINT32 data1;
	IPC_UINT32 data2;
	IPC_UINT32 data3;
	IPC_UINT32 data4;
	IPC_UINT32 data5;
	IPC_UINT32 data6;
}IpcMsgInfo;

typedef enum {
	IPC_NULL =0,
	IPC_INIT,
	IPC_OPENED,
	IPC_READY,			/*Buffer setting completed*/
	IPC_MAX_STATUS,
} IpcStatus;

typedef enum {
	IPC_BUF_NULL =0,
	IPC_BUF_READY,
	IPC_BUF_BUSY,
	IPC_BUF_MAX_STATUS,
} IpcBufferStatus;

typedef struct _IpcBufferInfo{
	IPC_UINT32	startAddr;
	IPC_UINT32 	bufferSize;
	IpcBufferStatus	status;
}IpcBufferInfo;

typedef struct _IpcMboxReg {
    IPC_UINT32 mbox0_base;
    IPC_UINT32 mbox1_base;
    IPC_UINT32 irq;
} IpcMboxReg;

typedef struct _IpcHandler{
	IpcStatus		ipcStatus;

	IPC_RINGBUF readRingBuffer;

	IpcMboxReg	mboxReg;

	IPC_UINT32	isWait;
	IPC_UINT32	vTime;
	IPC_UINT32	vMin;

	tcc_ipc_ctl_param	setParam;

	IPC_OPTION ipcOption;
}IpcHandler;

struct tcc_ipc_ctrtask_info {
	IPC_UINT32 ipcControlQID;
	IPC_UINT32 IPC_ControlTask_ID;
	IPC_UINT32 IPC_ControlTaskStk[IPC_TASK_START_STK_SIZE];
};

struct tcc_ipc_mbox {
	IPC_UINT32 ch;		// MBOX Channel
	addr_t base0;		// MBOX0 BASE
	addr_t base1;		// MBOX1 BASE
	IPC_UINT32 irq;		// irq number
	ipc_mbox_receive receive_cb;
};

extern IpcHandler 	gIPCHandler[IPC_CH_MAX];

void ipc_struct_init(IPC_CH ch, IpcHandler *ipcHandler);
IpcStatus ipc_get_status(IPC_CH ch);
IPC_INT32 ipc_initialize(IPC_CH ch, IPC_UINT8 intLevel);
void ipc_release(IPC_CH ch);
IPC_INT32 ipc_write(IPC_CH ch, const IPC_UINT32 *cmd, const IPC_UCHAR *buff, const IPC_UINT32 size); //QAC
IPC_INT32 ipc_read(IPC_CH ch, IPC_UCHAR *buff, IPC_UINT32 size, IPC_UINT32 flag);
IPC_INT32 ipc_ping_test(IPC_CH ch, tcc_ipc_ping_info * pingInfo);
void ipc_flush(IPC_CH ch);
#endif /* __TCC_IPC_CTL_H__ */
