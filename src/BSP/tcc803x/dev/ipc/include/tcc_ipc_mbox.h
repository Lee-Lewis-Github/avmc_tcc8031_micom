/****************************************************************************************
 *   FileName    : tcc_ipc_mbox.h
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

#ifndef __TCC_IPC_MBOX_H__
#define __TCC_IPC_MBOX_H__

#define HwMBox0_CA53_S_BASE			(0x1BA00000) /* CA53 -> CR5 */
#define HwMBox0_CR5_S_BASE				(0x1B800000) /* CR5 -> CA53 */

#define HwMBox0_CA53_NS_BASE			(0x1BA10000) /* CA53 -> CR5 */
#define HwMBox0_CR5_NS_BASE			(0x1B810000) /* CR5 -> CA53 */

#define HwMBox1_CA7_S_BASE				(0x1BA20000) /* CA7 -> CR5 */
#define HwMBox1_CR5_S_BASE				(0x1B820000) /* CR5 -> CA7 */

#define HwMBox1_CA7_NS_BASE			(0x1BA30000) /* CA7 -> CR5 */
#define HwMBox1_CR5_NS_BASE			(0x1B830000) /* CR5 -> CA7 */

#define HwMBox2_CM4_NS_BASE			(0x1BA40000) /* CM4 -> CR5 */
#define HwMBox2_CR5_NS_BASE			(0x1B840000) /* CR5 -> CM4 */


/*******************************************************************************
*    MailBox CTR Register Field Define
********************************************************************************/
#define D_FLUSH_BIT		IPC_Hw7
#define FLUSH_BIT		IPC_Hw6
#define OEN_BIT			IPC_Hw5
#define IEN_BIT			IPC_Hw4

#define INT_LEVEL_0		0x0UL
#define INT_LEVEL_2		0x1UL
#define INT_LEVEL_4		0x2UL
#define INT_LEVEL_8		0x3UL


/*******************************************************************************
*    MailBox Register Define (Base Addr = 0x1BA10000[main], 0x1B810000[sub])
********************************************************************************/
typedef struct {
    uint32 DATA           :32;
} MBOX_DATA_IDX_TYPE;

typedef union {
	uint32			nREG;
	MBOX_DATA_IDX_TYPE      bREG;
}	MBOX_CTL_xxx_TYPE;

typedef struct {
	uint32 MEMP		:1;
	uint32	MFUL		:1;
	uint32 				:2;
	uint32 MCOUNT        :4;
	uint32 				:8;
	uint32 SEMP		:1;
	uint32 SFUL		:1;
	uint32 				:2;
	uint32 SCOUNT		:4;
	uint32 				:8;
}	MBOX_STR_IDX_TYPE;

typedef struct {
	uint32 LEVEL			:2;
	uint32                :2;
	uint32 IEN            :1;
	uint32 OEN            :1;
	uint32 FLUSH          :1;
	uint32 D_FLUSH          :1;
	uint32                :24;
}	MBOX_CTL_IDX_TYPE;

typedef union {
	uint32           nREG;
	MBOX_STR_IDX_TYPE       bREG;
}	MBOX_STR_TYPE;

typedef struct {
	uint32 MCOUNT		:16;
	uint32				:14;
	uint32 MFUL			:1;
	uint32 MEMP			:1;
}	MBOX_DT_STR_IDX_TYPE;

typedef struct {
	uint32 SCOUNT		:16;
	uint32				:14;
	uint32 SFUL			:1;
	uint32 SEMP			:1;
}	MBOX_DR_STR_IDX_TYPE;

typedef union {
	uint32           nREG;
	MBOX_DT_STR_IDX_TYPE       bREG;
}	MBOX_DT_STR_TYPE;

typedef union {
	uint32           nREG;
	MBOX_DR_STR_IDX_TYPE       bREG;
}	MBOX_DR_STR_TYPE;

typedef union {
	uint32           nREG;
	MBOX_CTL_IDX_TYPE       bREG;
}	MBOX_CTL_016_TYPE;

typedef struct {
	uint32 TXD            :32;
}	MBOX_TXD_IDX_TYPE;

typedef union {
	uint32           nREG;
	MBOX_TXD_IDX_TYPE       bREG;
}	MBOX_CTL_TXD_TYPE;

typedef struct {
	uint32 RXD            :32;
}	MBOX_RXD_IDX_TYPE;

typedef union {
	uint32           nREG;
	MBOX_RXD_IDX_TYPE       bREG;
}	MBOX_CTL_RXD_TYPE;


typedef struct _MAILBOX {
	MBOX_CTL_TXD_TYPE    uMBOX_TX0;	// 0x0000
	MBOX_CTL_TXD_TYPE    uMBOX_TX1;	// 0x0004
	MBOX_CTL_TXD_TYPE    uMBOX_TX2; 	// 0x0008
	MBOX_CTL_TXD_TYPE    uMBOX_TX3; 	// 0x000C
	MBOX_CTL_TXD_TYPE    uMBOX_TX4;	// 0x0010
	MBOX_CTL_TXD_TYPE    uMBOX_TX5;	// 0x0014
	MBOX_CTL_TXD_TYPE    uMBOX_TX6;	// 0x0018
	MBOX_CTL_TXD_TYPE    uMBOX_TX7;	// 0x001C
	MBOX_CTL_RXD_TYPE    uMBOX_RX0;	// 0x0020
	MBOX_CTL_RXD_TYPE    uMBOX_RX1;	// 0x0024
	MBOX_CTL_RXD_TYPE    uMBOX_RX2;	// 0x0028
	MBOX_CTL_RXD_TYPE    uMBOX_RX3;	// 0x002C
	MBOX_CTL_RXD_TYPE    uMBOX_RX4;	// 0x0030
	MBOX_CTL_RXD_TYPE    uMBOX_RX5;	// 0x0034
	MBOX_CTL_RXD_TYPE    uMBOX_RX6;	// 0x0038
	MBOX_CTL_RXD_TYPE    uMBOX_RX7;	// 0x003C
	MBOX_CTL_016_TYPE    uMBOX_CTL_016;	// 0x0040
	MBOX_STR_TYPE		 uMBOX_STR;		// 0x0044
	MBOX_CTL_xxx_TYPE	uMBOX_DUMMY_018;	// 0x0048
	MBOX_CTL_xxx_TYPE	uMBOX_DUMMY_019;	// 0x004C
	MBOX_DT_STR_TYPE	uMBOX_TXFIFO_STR;	// 0x0050
	MBOX_DR_STR_TYPE	uMBOX_RXFIFO_STR;	// 0x0054
	MBOX_CTL_xxx_TYPE	uMBOX_DUMMY_022;	// 0x0058
	MBOX_CTL_xxx_TYPE	uMBOX_DUMMY_023;	// 0x005C
	MBOX_CTL_TXD_TYPE	uMBOX_TXFIFO;		// 0x0060
	MBOX_CTL_xxx_TYPE	uMBOX_DUMMY_025;	// 0x0064
	MBOX_CTL_xxx_TYPE	uMBOX_DUMMY_026;	// 0x0068
	MBOX_CTL_xxx_TYPE	uMBOX_DUMMY_027;	// 0x006C
	MBOX_CTL_RXD_TYPE	uMBOX_RXFIFO;		// 0x0070
} MAILBOX, *PMAILBOX;


#define MAX_MBOX_DATA_IDX	2
#define MAX_MBOX_CMD_FIFO_CNT	8
#define MAX_MBOX_DATA_FIFO_CNT	128

typedef struct {
	IPC_UINT32 reg[MAX_MBOX_CMD_FIFO_CNT];
	IPC_UINT32 sel_dataIdx;
}MboxMsgReg;

typedef struct {
	IPC_UINT32 cur_dataIdx;
    IPC_UINT32 data_size;
	IPC_UINT32 data[MAX_MBOX_DATA_IDX][MAX_MBOX_DATA_FIFO_CNT];
}MboxDataReg;

typedef void (*ipc_mbox_receive)(IPC_CH ch, const MboxMsgReg * );

IPC_INT32 ipc_mailbox_init(IPC_CH ch, IPC_UINT32 myMBoxBase, IPC_UINT32 otherMBoxBase,IPC_UINT32 irqNum, IPC_UINT8 intLevel, ipc_mbox_receive handler);
void ipc_mailbox_deinit(IPC_CH ch);
IPC_INT32 ipc_mailbox_send(IPC_CH ch, const MboxMsgReg * pMsg, IPC_UINT32 usTimeOut);
IPC_INT32 ipc_mailbox_send_open(IPC_CH ch, const MboxMsgReg * pMsg, IPC_UINT32 usTimeOut); //for only open
IPC_INT32 ipc_mailbox_send_close(IPC_CH ch, const MboxMsgReg * pMsg, IPC_UINT32 usTimeOut);
IPC_INT32 ipc_mailbox_send_data(IPC_CH ch, const MboxMsgReg * pMsg, const IPC_UCHAR *buff, const IPC_UINT32 size, IPC_UINT32 usTimeOut); //QAC
void ipc_mailbox_get_data(IPC_CH ch, IPC_UCHAR * buff, IPC_UINT32 size);
IPC_UINT32 ipc_mailbox_get_data_size(IPC_CH ch);

extern MboxDataReg mboxData[IPC_CH_MAX];//Msg(4:3408) 'mboxData' has external linkage but is being defined without any previous declaration. MISRA-C:2004 Rule 8.8

#endif /* __TCC_IPC_MBOX_H__ */
