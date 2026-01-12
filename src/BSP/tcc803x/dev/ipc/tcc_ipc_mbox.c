
/****************************************************************************************
 *   FileName    : tcc_ipc_mbox.c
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

typedef struct _mailbox_info{
	volatile PMAILBOX _pMyMBox;
	//volatile PMAILBOX _pOtherMBox; //checking other mbox is unavailable
	IPC_UINT32 		_irq;
	ipc_mbox_receive _receive_cb;
	IPC_UINT8 		_intLevel;
}mailbox_info;

static mailbox_info mboxInfo[IPC_CH_MAX]= {
#ifdef IPC_CA53_S
	{NULL,NULL,NULL_PTR,0},
#endif
#ifdef IPC_CA53_NS
	{NULL,NULL,NULL_PTR,0},
#endif
#ifdef IPC_CA7_S
	{NULL,NULL,NULL_PTR,0},
#endif
#ifdef IPC_CA7_NS
	{NULL,NULL,NULL_PTR,0},
#endif
#ifdef IPC_CM4_NS
	{NULL,NULL,NULL_PTR,0},
#endif
};

MboxDataReg mboxData[IPC_CH_MAX];

#ifdef IPC_CA53_NS
static void ipc_ca53_ns_mailbox_handler(void *arg);
#endif
#ifdef IPC_CA7_NS
static void ipc_ca7_ns_mailbox_handler(void *arg);
#endif
#ifdef IPC_CM4_NS
static void ipc_cm4_ns_mailbox_handler(void *arg);
#endif

static void ipc_mailbox_put_data(IPC_CH ch, const IPC_UCHAR *buff, const IPC_UINT32 size); //QAC

IPC_INT32 ipc_mailbox_init(IPC_CH ch, IPC_UINT32 myMBoxBase, IPC_UINT32 otherMBoxBase,IPC_UINT32 irqNum, IPC_UINT8 intLevel, ipc_mbox_receive handler)
{
	IPC_INT32 ret=-1;

	if(handler != NULL)
	{		
		mboxInfo[ch]._pMyMBox = (volatile PMAILBOX) myMBoxBase;
		mboxInfo[ch]._irq = irqNum;
		mboxInfo[ch]._receive_cb = handler;
		mboxInfo[ch]._intLevel = intLevel;

		/* FLUSH: 6bit, OEN: 5bit, IEN: 4bit, LEVEL: 1~0bit */
		BITSET(mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, FLUSH_BIT|D_FLUSH_BIT);

		/* register mbox rx interrupt handler	*/
#ifdef IPC_CA53_NS
		if(ch == IPC_CH_CA53_NS) {
			(void)ipc_request_irq(irqNum, ipc_ca53_ns_mailbox_handler);
			ret = 0;
		}
#endif
#ifdef IPC_CA7_NS
		if(ch == IPC_CH_CA7_NS) {
			(void)ipc_request_irq(irqNum, ipc_ca7_ns_mailbox_handler);
			ret = 0;
		}
#endif
#ifdef IPC_CM4_NS
		if(ch == IPC_CH_CM4_NS) {
			(void)ipc_request_irq(irqNum, ipc_cm4_ns_mailbox_handler);
			ret = 0;
		}
#endif
		BITSET(mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, (uint32)(mboxInfo[ch]._intLevel|IEN_BIT));
	}

	return ret;
}

void ipc_mailbox_deinit(IPC_CH ch)
{
	mboxInfo[ch]._receive_cb = NULL;
	if(mboxInfo[ch]._pMyMBox != NULL)
	{
		(void)ipc_free_irq(mboxInfo[ch]._irq);
		mboxInfo[ch]._irq =0;
		BITCLR(mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, IEN_BIT|OEN_BIT|FLUSH_BIT|D_FLUSH_BIT);
	}
	mboxInfo[ch]._pMyMBox = NULL;
}

IPC_INT32 ipc_mailbox_send(IPC_CH ch, const MboxMsgReg * pMsg, IPC_UINT32 usTimeOut) //SEND CMD
{
	IPC_INT32 ret = IPC_ERR_NOTREADY;
	ipc_mbox_lock(ch);
	if(mboxInfo[ch]._pMyMBox != NULL)
	{
		IPC_UINT32  timeOut = usTimeOut;
		ret =IPC_SUCCESS;

		/* my mbox ready*/
		if(mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.bREG.LEVEL > 0UL)
		{
			while((mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP == 0UL)
				&&(timeOut>0))
			{
				ipc_mdelay(1);
				timeOut--;
			}
			
			/* If delay time is too long, ipc may already be release.*/
			if(mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP == 0UL) {
				BITSET( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, FLUSH_BIT); //Flush CMD FIFO
			}
			
			if(mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP != 0)
			{
				BITCLR( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, OEN_BIT); //OEN low

				if(mboxInfo[ch]._intLevel >= INT_LEVEL_2)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX0.nREG = pMsg->reg[0];
					mboxInfo[ch]._pMyMBox->uMBOX_TX1.nREG = pMsg->reg[1];
				}
				if(mboxInfo[ch]._intLevel >= INT_LEVEL_4)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX2.nREG = pMsg->reg[2];
					mboxInfo[ch]._pMyMBox->uMBOX_TX3.nREG = pMsg->reg[3];
				}
				if(mboxInfo[ch]._intLevel == INT_LEVEL_8)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX4.nREG = pMsg->reg[4];
					mboxInfo[ch]._pMyMBox->uMBOX_TX5.nREG = pMsg->reg[5];
					mboxInfo[ch]._pMyMBox->uMBOX_TX6.nREG = pMsg->reg[6];
					mboxInfo[ch]._pMyMBox->uMBOX_TX7.nREG = pMsg->reg[7];
				}

				BITSET( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, OEN_BIT); //OEN high
			}
			else
			{
				ret = IPC_ERR_RECEIVER_DOWN;
			}
		}
		else
		{
			ret = IPC_ERR_RECEIVER_NOT_SET;
		}
	}
	ipc_mbox_unlock(ch);
	
	return ret;
}

IPC_INT32 ipc_mailbox_send_open(IPC_CH ch, const MboxMsgReg * pMsg, IPC_UINT32 usTimeOut) //for only open
{
	IPC_INT32 ret = IPC_ERR_NOTREADY;

	ipc_mbox_lock(ch);
	if(mboxInfo[ch]._pMyMBox != NULL)
	{
		IPC_UINT32  timeOut = usTimeOut;
		ret =IPC_SUCCESS;

		/* my mbox ready*/
		if(mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.bREG.LEVEL > 0UL) 
		{
			/* AP might be reading data */
			while(((mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP == 0) && (mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MFUL == 0))
				&&(timeOut>0))
			{
				ipc_mdelay(1);
				timeOut--;
			}

			/* If delay time is too long, ipc may already be release.*/
			if(mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP == 0UL)
			{
				BITSET( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, FLUSH_BIT); //Flush CMD FIFO
			}
			
			if(mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP != 0UL)
			{
				BITCLR( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, OEN_BIT); //OEN low
				
				if(mboxInfo[ch]._intLevel >= INT_LEVEL_2)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX0.nREG = pMsg->reg[0];
					mboxInfo[ch]._pMyMBox->uMBOX_TX1.nREG = pMsg->reg[1];
				}
				if(mboxInfo[ch]._intLevel >= INT_LEVEL_4)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX2.nREG = pMsg->reg[2];
					mboxInfo[ch]._pMyMBox->uMBOX_TX3.nREG = pMsg->reg[3];
				}
				if(mboxInfo[ch]._intLevel == INT_LEVEL_8)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX4.nREG = pMsg->reg[4];
					mboxInfo[ch]._pMyMBox->uMBOX_TX5.nREG = pMsg->reg[5];
					mboxInfo[ch]._pMyMBox->uMBOX_TX6.nREG = pMsg->reg[6];
					mboxInfo[ch]._pMyMBox->uMBOX_TX7.nREG = pMsg->reg[7];
				}

				BITSET( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, OEN_BIT); //OEN high
			}
			else
			{
				ret = IPC_ERR_RECEIVER_DOWN;
			}
		}
		else
		{
			ret = IPC_ERR_COMMON;
		}
	}
	ipc_mbox_unlock(ch);
	
	return ret;
}

IPC_INT32 ipc_mailbox_send_close(IPC_CH ch, const MboxMsgReg * pMsg, IPC_UINT32 usTimeOut)
{
	IPC_INT32 ret = IPC_ERR_NOTREADY;
	ipc_mbox_lock(ch);
	if(mboxInfo[ch]._pMyMBox != NULL)
	{
		IPC_UINT32  timeOut = usTimeOut;
		ret =IPC_SUCCESS;

		/* my mbox ready*/
		if(mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.bREG.LEVEL > 0UL)
		{
			while((mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP == 0UL)
				&&(timeOut>0))
			{
				ipc_mdelay(1);
				timeOut--;
			}

			/* If delay time is too long, ipc may already be release.*/
			if(mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP == 0UL)
			{
				BITSET( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, FLUSH_BIT); //Flush CMD FIFO
			}
			
			if(mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP != 0UL)
			{
				BITCLR( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, OEN_BIT); //OEN low

				if(mboxInfo[ch]._intLevel >= INT_LEVEL_2)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX0.nREG = pMsg->reg[0];
					mboxInfo[ch]._pMyMBox->uMBOX_TX1.nREG = pMsg->reg[1];
				}
				if(mboxInfo[ch]._intLevel >= INT_LEVEL_4)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX2.nREG = pMsg->reg[2];
					mboxInfo[ch]._pMyMBox->uMBOX_TX3.nREG = pMsg->reg[3];
				}
				if(mboxInfo[ch]._intLevel == INT_LEVEL_8)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX4.nREG = pMsg->reg[4];
					mboxInfo[ch]._pMyMBox->uMBOX_TX5.nREG = pMsg->reg[5];
					mboxInfo[ch]._pMyMBox->uMBOX_TX6.nREG = pMsg->reg[6];
					mboxInfo[ch]._pMyMBox->uMBOX_TX7.nREG = pMsg->reg[7];
				}

				BITSET( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, OEN_BIT); //OEN high
			}
			else
			{
				ret = IPC_ERR_RECEIVER_DOWN;
			}
		}
		else
		{
			ret = IPC_ERR_COMMON;
		}
	}
	ipc_mbox_unlock(ch);
	
	return ret;
}

IPC_INT32 ipc_mailbox_send_data(IPC_CH ch, const MboxMsgReg * pMsg, const IPC_UCHAR *buff, const IPC_UINT32 size, IPC_UINT32 usTimeOut) //QAC
{
	IPC_INT32 ret = IPC_ERR_NOTREADY;
	ipc_mbox_lock(ch);
	if(mboxInfo[ch]._pMyMBox != NULL)
	{
		IPC_UINT32  timeOut = usTimeOut;
		ret =IPC_SUCCESS;

		/* my mbox ready*/
		if(mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.bREG.LEVEL > 0UL)
		{
			while(((mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP == 0) || (mboxInfo[ch]._pMyMBox->uMBOX_TXFIFO_STR.bREG.MEMP == 0))
				&&(timeOut>0))
			{
				ipc_mdelay(1);
				timeOut--;
			}
			
			/* If delay time is too long, ipc may already be release.*/
			if(mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP == 0UL) {
				BITSET( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, FLUSH_BIT); //Flush CMD FIFO
			}
			if(mboxInfo[ch]._pMyMBox->uMBOX_TXFIFO_STR.bREG.MEMP == 0) {
				BITSET( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, D_FLUSH_BIT); //Flush DATA FIFO
			}
			
			if((mboxInfo[ch]._pMyMBox->uMBOX_STR.bREG.MEMP != 0UL)&&(mboxInfo[ch]._pMyMBox->uMBOX_TXFIFO_STR.bREG.MEMP != 0UL))
			{
				BITCLR( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, OEN_BIT); //OEN low

				if(size != 0)
				{
					ipc_mailbox_put_data(ch, buff, size); //put data to DATA FIFO
				}

				/* put data to CMD FIFO */
				if(mboxInfo[ch]._intLevel >= INT_LEVEL_2)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX0.nREG = pMsg->reg[0];
					mboxInfo[ch]._pMyMBox->uMBOX_TX1.nREG = pMsg->reg[1];
				}
				if(mboxInfo[ch]._intLevel >= INT_LEVEL_4)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX2.nREG = pMsg->reg[2];
					mboxInfo[ch]._pMyMBox->uMBOX_TX3.nREG = pMsg->reg[3];
				}
				if(mboxInfo[ch]._intLevel == INT_LEVEL_8)
				{
					mboxInfo[ch]._pMyMBox->uMBOX_TX4.nREG = pMsg->reg[4];
					mboxInfo[ch]._pMyMBox->uMBOX_TX5.nREG = pMsg->reg[5];
					mboxInfo[ch]._pMyMBox->uMBOX_TX6.nREG = pMsg->reg[6];
					mboxInfo[ch]._pMyMBox->uMBOX_TX7.nREG = pMsg->reg[7];
				}

				BITSET( mboxInfo[ch]._pMyMBox->uMBOX_CTL_016.nREG, OEN_BIT); //OEN high
			}
			else
			{
				ret = IPC_ERR_RECEIVER_DOWN;
			}
		}
		else
		{
			ret = IPC_ERR_RECEIVER_NOT_SET;
		}
	}
	ipc_mbox_unlock(ch);
	
	return ret;
}

static void ipc_mailbox_put_data(IPC_CH ch, const IPC_UCHAR *buff, const IPC_UINT32 size) //QAC //PUT to DATA FIFO
{
	const IPC_UCHAR *pBuff = (const IPC_UCHAR *)buff;
	
	IPC_UINT32 tempBuff = 0;
	IPC_UINT8 offset = 0;
	IPC_UINT32 i;
	IPC_UINT32 wsize = sizeof(IPC_UINT32);
	IPC_UINT32 wmask = (wsize - 1);
	
	for(i=(size/wsize); i>0; i--)
	{
		mboxInfo[ch]._pMyMBox->uMBOX_TXFIFO.nREG = *(const IPC_UINT32 *)pBuff;
		pBuff += wsize;
	}
	
	if((size&wmask) != 0)
	{
		for(i=(size&wmask); i>0; i--)
		{
			tempBuff |= (((IPC_UINT32)(*pBuff++)) & 0x000000FF) << offset;
			offset += 8; //one byte
		}
		mboxInfo[ch]._pMyMBox->uMBOX_TXFIFO.nREG = tempBuff;
	}
}

void ipc_mailbox_get_data(IPC_CH ch, IPC_UCHAR * buff, IPC_UINT32 size) //GET from DATA FIFO
{
	IPC_UINT32 *pBuff = (IPC_UINT32 *)buff;
	
	IPC_UINT32 temp = 0;
	IPC_UINT32 offset = 0;
	IPC_UINT32 i;
	IPC_UINT32 wsize = sizeof(IPC_UINT32);
	IPC_UINT32 wmask = (wsize - 1);

	for(i=0; i<(size/wsize); i++)
	{
		pBuff[i] = mboxInfo[ch]._pMyMBox->uMBOX_RXFIFO.nREG;
	}
	
	offset=i*wsize;
	
	if((size&wmask) != 0)
	{
		temp = mboxInfo[ch]._pMyMBox->uMBOX_RXFIFO.nREG;

		for(i=0; i<(size&wmask); i++)
		{
			buff[i+offset] = (temp&0xff);
			temp = (temp>>8);
		}
	}
}

IPC_UINT32 ipc_mailbox_get_data_size(IPC_CH ch)
{
	IPC_UINT32 size;

	size = mboxInfo[ch]._pMyMBox->uMBOX_RXFIFO_STR.bREG.SCOUNT;

	return size;
}

#ifdef IPC_CA53_NS
static void ipc_ca53_ns_mailbox_handler(void *arg)
{
	MboxMsgReg mboxMsg;
	IPC_UINT32	dataCount;
	IPC_UINT32	idx = 0;
	IPC_UINT32 i;

	/* get data fifo count */
	dataCount = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RXFIFO_STR.bREG.SCOUNT;
    mboxData[IPC_CH_CA53_NS].data_size = dataCount;

	/* get data fifo */
	if((dataCount > 0) && (dataCount <= MAX_MBOX_DATA_FIFO_CNT))
	{
		if(mboxData[IPC_CH_CA53_NS].cur_dataIdx < (MAX_MBOX_DATA_IDX-1)) {
			mboxData[IPC_CH_CA53_NS].cur_dataIdx++;
		} else {
			mboxData[IPC_CH_CA53_NS].cur_dataIdx = 0;
		}
		idx = mboxData[IPC_CH_CA53_NS].cur_dataIdx;
		
		for(i=0; i<dataCount; i++)
		{
			mboxData[IPC_CH_CA53_NS].data[idx][i] = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RXFIFO.nREG;
		}
	}

	/* get cmd fifo */
	mboxMsg.reg[0] = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RX0.nREG;
	mboxMsg.reg[1] = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RX1.nREG;
	mboxMsg.reg[2] = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RX2.nREG;
	mboxMsg.reg[3] = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RX3.nREG;
	mboxMsg.reg[4] = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RX4.nREG;
	mboxMsg.reg[5] = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RX5.nREG;
	mboxMsg.reg[6] = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RX6.nREG;
	mboxMsg.reg[7] = mboxInfo[IPC_CH_CA53_NS]._pMyMBox->uMBOX_RX7.nREG;
	mboxMsg.sel_dataIdx = idx;

	if(mboxInfo[IPC_CH_CA53_NS]._receive_cb!= NULL)
	{
		mboxInfo[IPC_CH_CA53_NS]._receive_cb(IPC_CH_CA53_NS, &mboxMsg);
	}
}
#endif
#ifdef IPC_CA7_NS
static void ipc_ca7_ns_mailbox_handler(void *arg)
{
	MboxMsgReg mboxMsg;
	IPC_UINT32	dataCount;
	IPC_UINT32	idx = 0;
	IPC_UINT32 i;

	/* get data fifo count */
	dataCount = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RXFIFO_STR.bREG.SCOUNT;

	/* get data fifo */
	if((dataCount > 0) && (dataCount <= MAX_MBOX_DATA_FIFO_CNT))
	{
		if(mboxData[IPC_CH_CA7_NS].cur_dataIdx < (MAX_MBOX_DATA_IDX-1)) {
			mboxData[IPC_CH_CA7_NS].cur_dataIdx++;
		} else {
			mboxData[IPC_CH_CA7_NS].cur_dataIdx = 0;
		}
		idx = mboxData[IPC_CH_CA7_NS].cur_dataIdx;
		
		for(i=0; i<dataCount; i++)
		{
			mboxData[IPC_CH_CA7_NS].data[idx][i] = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RXFIFO.nREG;
		}
	}

	/* get cmd fifo */
	mboxMsg.reg[0] = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RX0.nREG;
	mboxMsg.reg[1] = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RX1.nREG;
	mboxMsg.reg[2] = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RX2.nREG;
	mboxMsg.reg[3] = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RX3.nREG;
	mboxMsg.reg[4] = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RX4.nREG;
	mboxMsg.reg[5] = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RX5.nREG;
	mboxMsg.reg[6] = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RX6.nREG;
	mboxMsg.reg[7] = mboxInfo[IPC_CH_CA7_NS]._pMyMBox->uMBOX_RX7.nREG;
	mboxMsg.sel_dataIdx = idx;

	if(mboxInfo[IPC_CH_CA7_NS]._receive_cb!= NULL)
	{
		mboxInfo[IPC_CH_CA7_NS]._receive_cb(IPC_CH_CA7_NS, &mboxMsg);
	}
}
#endif
#ifdef IPC_CM4_NS
static void ipc_cm4_ns_mailbox_handler(void *arg)
{
	MboxMsgReg mboxMsg;

	mboxMsg.reg[0] = mboxInfo[IPC_CH_CM4_NS]._pMyMBox->uMBOX_RX0.nREG;		/* cmd */
	mboxMsg.reg[1] = mboxInfo[IPC_CH_CM4_NS]._pMyMBox->uMBOX_RX1.nREG;  	/* msg_len */
	mboxMsg.reg[2] = mboxInfo[IPC_CH_CM4_NS]._pMyMBox->uMBOX_RX2.nREG;
	mboxMsg.reg[3] = mboxInfo[IPC_CH_CM4_NS]._pMyMBox->uMBOX_RX3.nREG;
	mboxMsg.reg[4] = mboxInfo[IPC_CH_CM4_NS]._pMyMBox->uMBOX_RX4.nREG;
	mboxMsg.reg[5] = mboxInfo[IPC_CH_CM4_NS]._pMyMBox->uMBOX_RX5.nREG;
	mboxMsg.reg[6] = mboxInfo[IPC_CH_CM4_NS]._pMyMBox->uMBOX_RX6.nREG;
	mboxMsg.reg[7] = mboxInfo[IPC_CH_CM4_NS]._pMyMBox->uMBOX_RX7.nREG;

	if(mboxInfo[IPC_CH_CM4_NS]._receive_cb!= NULL)
	{
		mboxInfo[IPC_CH_CM4_NS]._receive_cb(IPC_CH_CM4_NS, &mboxMsg);
	}
}
#endif
