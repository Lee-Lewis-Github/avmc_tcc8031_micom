/****************************************************************************************
 *   FileName    : tcc_ipc_cmd.c
 *   Description :
 ****************************************************************************************
 *
 *   TCC Version 1.0
 *   Copyright (c) Telechips Inc.
 *   All rights reserved

This source code contains confidential information of Telechips.
Any unauthorized use without a written permission of Telechips including not limited
to re-distribution in source or binary form is strictly prohibited.
This source code is provided "AS IS" and nothing contained in this source code
shall constitute any express or implied warranty of any kind, including without limitation,
any warranty of merchantability, fitness for a particular purpose or non-infringement of any patent,
copyright or other third party intellectual property right.
No warranty is made, express or implied, regarding the information's accuracy,
completeness, or performance.
In no event shall Telechips be liable for any claim, damages or other liability arising from,
out of or in connection with this source code or the use in the source code.
This source code is provided subject to the terms of a Mutual Non-Disclosure Agreement
between Telechips and Company.
*
****************************************************************************************/
#include <types.h>
#include <bsp_int.h>
#include "tcc_ipc_typedef.h"
#include "tcc_ipc.h"
#include "tcc_ipc_os.h"
#include "tcc_ipc_mbox.h"
#include "tcc_ipc_cmd.h"

#define OPEN_MBOX_TIMEOUT		5	//ms
#define MBOX_TIMEOUT		100	//ms
#define ACK_TIMEOUT			500	//ms

static IPC_UINT32 get_sequential_ID(IPC_CH ch);

static IPC_UINT32 get_sequential_ID(IPC_CH ch)
{
	static IPC_UINT32 sendSeqID[IPC_CH_MAX]={
//QAC : Msg(4:0686) Array has fewer initializers than its declared size. Default initialization is applied to the remainder of the array elements. MISRA-C:2004 Rule 9.2; REFERENCE - ISO-6.5.7 Semantics		
#ifdef IPC_CA53_S 
	0,
#endif
#ifdef IPC_CA53_NS
	0,
#endif
#ifdef IPC_CA7_S
	0,
#endif
#ifdef IPC_CA7_NS
	0,
#endif
#ifdef IPC_CM4_NS
	0
#endif
	};
	ipc_common_lock(ch);
	sendSeqID[ch]++;
	if(sendSeqID[ch] == 0xFFFFFFFFU)
	{
		sendSeqID[ch] = 1;
	}
	ipc_common_unlock(ch);

	return sendSeqID[ch];
}

IPC_INT32 ipc_send_open(IPC_CH ch)
{
	IPC_INT32 ret = IPC_ERR_COMMON;
	MboxMsgReg sendMsg;

#ifdef IPC_CM4_NS
	if(ch == IPC_CH_CM4_NS)
	{
		ret = IPC_SUCCESS;    
	}
	else
#endif
	{
		sendMsg.reg[0] = 1;
		sendMsg.reg[1] = get_sequential_ID(ch);
		sendMsg.reg[2] = (CTL_CMD<<16)|(IPC_OPEN);
		sendMsg.reg[3] = 0;
		sendMsg.reg[4] = 0;
		sendMsg.reg[5] = 0;
		sendMsg.reg[6] = 0;
		sendMsg.reg[7] = 0;

		ret = ipc_mailbox_send_open(ch, &sendMsg, OPEN_MBOX_TIMEOUT);
	}
	
	return ret;
}

IPC_INT32 ipc_send_close(IPC_CH ch)
{
	IPC_INT32 ret = IPC_ERR_COMMON;
	MboxMsgReg sendMsg;

#ifdef IPC_CM4_NS
	if(ch == IPC_CH_CM4_NS)
	{
		ret = IPC_SUCCESS;    
	}
	else
#endif
	{
		sendMsg.reg[0] = 1;
		sendMsg.reg[1] = get_sequential_ID(ch);
		sendMsg.reg[2] = (CTL_CMD<<16)|(IPC_CLOSE);
		sendMsg.reg[3] = 0;
		sendMsg.reg[4] = 0;
		sendMsg.reg[5] = 0;
		sendMsg.reg[6] = 0;
		sendMsg.reg[7] = 0;

		ret = ipc_mailbox_send_close(ch, &sendMsg, MBOX_TIMEOUT);
	}
	
	return ret;
}

IPC_INT32 ipc_send_sys_ctrl(IPC_CH ch, IPC_UINT32 *cmd, IPC_UCHAR *buff, IPC_UINT32 size, IPC_UINT32 isAck)
{
    int idx = 0;
	IPC_INT32 ret = IPC_ERR_COMMON;
	MboxMsgReg sendMsg;
    
    if(isAck == IPC_O_ACK)
    {
        // If you want to wait ack, cmd[1] must be sequence Id. 
        if (cmd != NULL)
    	    ipc_cmd_wake_preset(ch, WRITE_CMD, cmd[1]);
    }
   
    for (idx = 0; idx < 8; idx++)
        sendMsg.reg[idx] = cmd[idx];

    ret = ipc_mailbox_send_data(ch, &sendMsg, buff, size, MBOX_TIMEOUT);
    
    if((isAck == IPC_O_ACK) && (ret == IPC_SUCCESS))
    {
    	ret = ipc_cmd_wait_event_timeout(ch, WRITE_CMD,ACK_TIMEOUT);
    }
	
	return ret;
}

IPC_INT32 ipc_send_write(IPC_CH ch, const IPC_UINT32 *cmd, const IPC_UCHAR *buff, const IPC_UINT32 size, IPC_UINT32 isAck) //QAC
{
	IPC_INT32 ret = IPC_ERR_COMMON;
	MboxMsgReg sendMsg;

#ifdef IPC_CM4_NS
	if(ch == IPC_CH_CM4_NS)
	{
		const IPC_UCHAR *pCmd = (const IPC_UCHAR *)cmd; //QAC
		sendMsg.reg[0] = *((const uint32 *)&pCmd[0]); //QAC : const
		sendMsg.reg[1] = *((const uint32 *)&pCmd[4]);
		sendMsg.reg[2] = *((const uint32 *)&pCmd[8]);
		sendMsg.reg[3] = *((const uint32 *)&pCmd[12]);
		sendMsg.reg[4] = *((const uint32 *)&pCmd[16]);
		sendMsg.reg[5] = *((const uint32 *)&pCmd[20]);
		sendMsg.reg[6] = *((const uint32 *)&pCmd[24]);
		sendMsg.reg[7] = *((const uint32 *)&pCmd[28]);

		ret = ipc_mailbox_send_data(ch, &sendMsg, buff, size, MBOX_TIMEOUT);
	}
	else
#endif
	{
		sendMsg.reg[0] = *(cmd+0);
		if(sendMsg.reg[0] != IPC_APP_ID_IPC)
		{
			sendMsg.reg[1] = *(cmd+1);
		}
		else
		{
			sendMsg.reg[1] = get_sequential_ID(ch);
		}
		sendMsg.reg[2] = *(cmd+2);
		sendMsg.reg[3] = *(cmd+3);
		sendMsg.reg[4] = *(cmd+4);
		sendMsg.reg[5] = *(cmd+5);
		sendMsg.reg[6] = *(cmd+6);
		sendMsg.reg[7] = *(cmd+7);

		if(isAck == IPC_O_ACK)
		{
			ipc_cmd_wake_preset(ch, WRITE_CMD, sendMsg.reg[1]);
		}
		
		ret = ipc_mailbox_send_data(ch, &sendMsg, buff, size, MBOX_TIMEOUT);
		
		if((isAck == IPC_O_ACK) && (ret == IPC_SUCCESS))
		{
			ret = ipc_cmd_wait_event_timeout(ch, WRITE_CMD,ACK_TIMEOUT);
		}
	}

	return ret;
}

IPC_INT32 ipc_send_ping(IPC_CH ch)
{
	IPC_INT32 ret = IPC_ERR_COMMON;
	MboxMsgReg sendMsg;

	sendMsg.reg[0] = 1;
	sendMsg.reg[1] = get_sequential_ID(ch);
	sendMsg.reg[2] = (CTL_CMD<<16)|(IPC_SEND_PING);
	sendMsg.reg[3] = 0;
	sendMsg.reg[4] = 0;
	sendMsg.reg[5] = 0;
	sendMsg.reg[6] = 0;
	sendMsg.reg[7] = 0;

	ipc_cmd_wake_preset(ch, CTL_CMD, sendMsg.reg[1]);
	ret = ipc_mailbox_send(ch, &sendMsg, MBOX_TIMEOUT);
	if(ret == IPC_SUCCESS)
	{
		ret = ipc_cmd_wait_event_timeout(ch, CTL_CMD, ACK_TIMEOUT);

	}
	return ret;
}

IPC_INT32 ipc_send_ack(IPC_CH ch, IPC_UINT32 seqID, IpcCmdType cmdType, IPC_UINT32 sourcCmd)
{
	IPC_INT32 ret = IPC_ERR_COMMON;
	MboxMsgReg sendMsg;

	sendMsg.reg[0] = 1;
	sendMsg.reg[1] = seqID;
	sendMsg.reg[2] = (cmdType<<16)|(IPC_ACK);
	sendMsg.reg[3] = sourcCmd;
	sendMsg.reg[4] = 0;
	sendMsg.reg[5] = 0;
	sendMsg.reg[6] = 0;
	sendMsg.reg[7] = 0;

	ret = ipc_mailbox_send(ch, &sendMsg, MBOX_TIMEOUT);
	return ret;
}

