/****************************************************************************
 *   FileName    : eeprom.h
 *   Description : eeprom I/O Driver
 ****************************************************************************
 *
 *   TCC Version 1.0
 *   Copyright (c) Telechips, Inc.
 *   ALL RIGHTS RESERVED
 ****************************************************************************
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
****************************************************************************/
#ifndef _EEPROM_H_

#define _EEPROM_H_

//#define USE_EEPROM

#ifdef  USE_EEPROM
///////////////////////////////////////////////////////////
//
//	for I2C Controller
//
//////////////////////////////////////////////////////////
#define HwIOBUS             0x16000000		// TCC8020

//=================================//
//  I2C Channel Control Registers  //
//=================================//
typedef struct {
  uint32  CH0   : 16;  //M0
  uint32  CH1   : 16;  //M1
} CHCFG0;

typedef struct {
  uint32  CH2   : 16;  //M2
  uint32  CH3   : 16;  //M3
} CHCFG1;

typedef struct {
  uint32  CH4   : 16;  //M4
  uint32  CH5   : 16;  //M5
} CHCFG2;


typedef struct {
  uint32  CH6   : 16;  //M6
  uint32  CH7   : 16;  //M7
} CHCFG3;

typedef struct {
  uint32  CH8   : 16;  //S0
  uint32  CH9   : 16;  //S1
} CHCFG4;

typedef struct {
  uint32  CH10  : 16;  //S2
  uint32  CH11  : 16;  //S3
} CHCFG5;

typedef union {
  uint32   nCHCFG0;
  CHCFG0 bCHCFG0;
} CHCFG0_U;

typedef union {
  uint32   nCHCFG1;
  CHCFG1 bCHCFG1;
} CHCFG1_U;

typedef union {
  uint32   nCHCFG2;
  CHCFG2 bCHCFG2;
} CHCFG2_U;

typedef union {
  uint32   nCHCFG3;
  CHCFG3 bCHCFG3;
} CHCFG3_U;

typedef union {
  uint32   nCHCFG4;
  CHCFG4 bCHCFG4;
} CHCFG4_U;

typedef union {
  uint32   nCHCFG5;
  CHCFG5 bCHCFG5;
} CHCFG5_U;


// Channel IRQ Status Register
typedef struct {
  uint32  MIRQ0 : 1;
  uint32  MIRQ1 : 1;
  uint32  MIRQ2 : 1;
  uint32  MIRQ3 : 1;
  uint32  MIRQ4 : 1;
  uint32  MIRQ5 : 1;
  uint32  MIRQ6 : 1;
  uint32  MIRQ7 : 1;
  uint32  SIRQ0 : 1;
  uint32  SIRQ1 : 1;
  uint32  SIRQ2 : 1;
  uint32  SIRQ3 : 1;
  uint32        :20;
} IRQSTR;

typedef union {
  uint32   nIRQSTR;
  IRQSTR bIRQSTR;
} IRQSTR_U;

typedef struct {
  CHCFG0_U     uCHCFG0;  // 0x00
  CHCFG1_U     uCHCFG1;  // 0x04
  CHCFG2_U     uCHCFG2;  // 0x08
  CHCFG3_U     uCHCFG3;  // 0x0C
  CHCFG4_U     uCHCFG4;  // 0x10
  CHCFG5_U     uCHCFG5;  // 0x14
  uint32         :32;  // 0x14
  IRQSTR_U     uIRQSTR;  // 0x1C
} I2CCFG;



//========================//
//  I2C Master Registers  //
//========================//
// TCC8960 has eight  I2C master
// TCC8930 has four I2C master

// Timing Register
typedef struct {
  uint32  FC    : 5;
  uint32  CS    : 1;
  uint32        : 2;
  uint32  RC    : 8;
  uint32        :16;
} TIME;

typedef union {
  uint32  nTIME;
  TIME  bTIME;
} TIME_U;

// Status Register
typedef struct {
  uint32  IF    : 1; // intr flag ( 1 for pending )
  uint32  TIP   : 1; // transfer completed ( 1 for transferring )
  uint32  STR   : 1;
  uint32        : 2;
  uint32  AL    : 1; // arbitration lost ( 1 for lost )
  uint32  BUSY  : 1; // '1' after START signal detected,
                   // '0' for STOP
  uint32  RXACK : 1; // acknowledge received ( 0 for no-ack )
  uint32        :24;
} STS;

typedef union {
  uint32  nSTATUS;
  STS   bSTATUS;
} MSTAT_U;

// Receive Register
typedef struct {
  uint32  RXDATA :16;
  uint32         :16;
} RXDAT;

typedef union {
  uint32  nRXDATA;
  RXDAT bRXDATA;
} RXDATA_U;

// Command Register
typedef struct {
  uint32  IACK  : 1;	// intr ack ( writing '1' for clear )
  //uint32        : 2;
  uint32        : 1;
  uint32  DEL   : 1;	// delay condition generation
  uint32  ACK	  : 1;	// sent acknowledge ( 1 for disabled )
  uint32  WR    : 1;	// write to slave
  uint32  RD    : 1;	// read from slave
  uint32  STO	  : 1;	// stop condition generation
  uint32  STA	  : 1;	// start condition generation
  uint32        :24;
} CMD;

typedef union {
  uint32  nCOMMAND;
  CMD   bCOMMAND;
} COMMAND_U;

// Transmit Register
typedef struct {
  uint32  TXDATA :16;
  uint32         :16;
} TXDAT;

typedef union {
  uint32  nTXDATA;
  TXDAT bTXDATA;
} TXDATA_U;

// Control Register
typedef struct {
  uint32        : 5;
  uint32  MODE  : 1;
  uint32  IEN	  : 1;
  uint32  EN    : 1;
  uint32        :24;
} CTRL_I2C;

typedef union {
  uint32  	nCONTROL;
  CTRL_I2C  bCONTROL;
} CONTROL_U;

// Prescale Register
typedef struct {
  uint32  CPD   :16;
  uint32        :16;
} PRES;

typedef union {
  uint32  nPRESCALE;
  PRES  bPRESCALE;
} PRESCALE_U;

typedef struct {
  uint32  DLY   :16;
  uint32        :16;
} DLY;

typedef union {
  uint32 nDLY;
  DLY  bDLY;
} DLY_U;

typedef struct {
  PRESCALE_U   uPRESCALE;  // 0x00
  CONTROL_U    uCONTROL;   // 0x04
  TXDATA_U     uTXDATA;    // 0x08
  COMMAND_U    uCOMMAND;   // 0x0C
  RXDATA_U     uRXDATA;    // 0x10
  MSTAT_U      uSTATUS;    // 0x14
  TIME_U       uTIME;      // 0x18
  DLY_U        uDLY;       // 0x1C
} I2CM;

//=======================//
//  I2C Slave Registers  //
//=======================//
// TCC8960 has four I2C slave

// Data Buffer 1
typedef struct {
  uint32  DB4   : 8;
  uint32  DB5   : 8;
  uint32  DB6   : 8;
  uint32  DB7   : 8;
} MB1;

typedef union {
  uint32  nMB1;
  MB1   bMB1;
} MB1_U;

// Data Buffer 0
typedef struct {
  uint32  DB0   : 8;
  uint32  DB1   : 8;
  uint32  DB2   : 8;
  uint32  DB3   : 8;
} MB0;

typedef union {
  uint32  nMB0;
  MB0   bMB0;
} MB0_U;

// Buffer Valid Flag Register
typedef struct {
  uint32  MBFR  : 8;
  uint32        : 8;
  uint32  MBFT  : 8;
  uint32        : 8;
} MBF;

typedef union {
  uint32  nMBF;
  MBF   bMBF;
} MBF_U;

// Status Register
typedef struct {
  uint32  SADR  : 8;
  uint32		    : 8;
  uint32  SMCS  : 7;
  uint32  DDIR	: 1;
  uint32        : 8;
} STAT;

typedef union {
  uint32  nSTAT;
  STAT  bSTAT;
} STAT_U;

// Interrupt Register
typedef struct {
  uint32  IRQEN   :14;
  uint32          : 2;
  uint32  IRQSTAT :14;
  uint32          : 2;
} INT;

typedef union {
  uint32  nINT;
  INT   bINT;
} INT_U;

// Address Register
typedef struct {
	uint32	    	: 1;
	uint32	ADDR	: 7;
	uint32		    :24;
} ADDR;

typedef union {
  uint32  nADDR;
  ADDR  bADDR;
} ADDR_U;

// Control register
typedef struct {
  uint32	EN	  : 1;
  uint32	AM	  : 1; //address mode
  uint32	CLR	  : 1; //FIFO control (clear)
  uint32	SDA	  : 1; //SDA control
  uint32	WS    : 1; //SCL wait control
  uint32	RCLR  : 1; //Clear int
  uint32	WSM	  : 1; //SCL wait for MB
  uint32 	drqm  : 1; //DRQ control for MB
  uint32 	RXTH  : 2;
  uint32		  : 2;
  uint32	TXTH  : 2;
  uint32		  : 2;
  uint32	DRQEN : 4;
  uint32	FC	  : 9;
  uint32  FM    : 1; //Counter(Filter) Control
  uint32	SLV   : 2; //Master Signal Control
} CTL;

typedef union {
  uint32  nCTL;
  CTL   bCTL;
} CTL_U;

// Data Port register
typedef struct {
  uint32  PORT : 8;
  uint32       : 8;
  uint32  RXVC : 3;
  uint32       : 5;
  uint32  TXVC : 3;
  uint32       : 5;
} PORT;

typedef union {
  uint32  nPORT;
  PORT  bPORT;
} PORT_U;

typedef struct {
  PORT_U       uPORT;  // 0x80
  CTL_U        uCTL;   // 0x84
  ADDR_U       uADDR;  // 0x88
  INT_U        uINT;   // 0x8C
  STAT_U       uSTAT;  // 0x90
  uint32         undef1; // 0x94
  uint32         undef2; // 0x98
  MBF_U        uMBF;   // 0x9C
  MB0_U        uMB0;   // 0xA0
  MB1_U        uMB1;   // 0xA4
} I2CS;

typedef	struct	_I2C_CH {
	uint32	nPRESCALE;			// 16 bits data [15:00]
	union	{
		uint32	nCONTROL;
		struct	_I2C_CONTROL {
			uint32	_reser0	: 5;
			uint32	MODE	: 1;
			uint32	IEN	: 1;
			uint32	EN	: 1;
			uint32	_undef0	:24;
		}	bCONTROL;
	}	uCONTROL;
	uint32	nTXDATA;			// 16 bits data [15:00]
	union	{
		uint32	nCOMMAND;
		struct	_I2C_COMMAND {
			uint32	IACK	: 1;	// interrupt acknowledge ( writing '1' for clear )
			uint32	_reser0	: 1;
			//uint32	_reser0	: 2;
			//uint32    DEL : 0;	// delay condition generation
			uint32     : 1;	// delay condition generation
			uint32	ACK	: 1;	// sent acknowledge ( 1 for disabled )
			uint32	WR	: 1;	// write to slave
			uint32	RD	: 1;	// read from slave
			uint32	STO	: 1;	// stop condition generation
			uint32	STA	: 1;	// start condition generation
			uint32	_undef0	:24;
		}	bCOMMAND;
	}	uCOMMAND;
	uint32	nRXDATA;			// 16 bits data [15:00]
	union	{
		uint32	nSTATUS;
		struct	_I2C_STATUS {
			uint32	IF	: 1;	// interrupt flag ( 1 for pending )
			uint32	TIP	: 1;	// transfer completed ( 0 for transferring )
  			uint32  	STR   : 1; // delay completed ( '1' duing delay counting)
			uint32	_undef0	: 2;
			//uint32	_undef0	: 3;
			uint32	AL	: 1;	// arbitration lost ( 1 for lost arbitration )
			uint32	BUSY	: 1;	// '1' after START signal detected, '0' for STOP
			uint32	RXACK	: 1;	// acknowledge received ( 0 for no-ack )
			uint32	_undef1	:24;
		}	bSTATUS;
	}	uSTATUS;
	union	{
		uint32	nTIME;
		struct	_I2C_TIME {
			uint32	FC	: 5;
			uint32 	CS	: 1;
			uint32		: 2;
			uint32	RC	: 8;
			uint32		: 16;
		}	bTIME;
	}	uTIME ;
	uint32	undef0[9];
}	I2C_CH;



typedef struct _I2C{
	I2C_CH	pCH0;
	I2C_CH	pCH1;
	union	{
		uint32	nPORT;
		struct _I2C_PORTS {
			uint32		PORT : 8;
			uint32			 : 8;
			uint32		RXVC : 3;
			uint32			 : 5;
			uint32        TXVC : 3;
			uint32			 : 5;
		} bPORT;
	}	uPORT;
	union	{
		uint32	nCTL;
		struct _I2C_CTL {
			uint32	EN	: 1;
			uint32		: 1;
			uint32	CLR : 1;
			uint32	SDA	: 1;
			uint32	WS  : 1;
			uint32	RCLR: 1;
			uint32		: 2;
			uint32 	RXTH: 2;
			uint32		: 2;
			uint32	TXTH: 2;
			uint32		: 2;
			uint32	DRQEN : 4;
			uint32	FC	: 5;
			uint32		: 5;
			uint32	SLV : 2;
		} bCTL;
	}	uCTL;
	union	{
		uint32	nADDR;
		struct _I2C_ADDR {
			uint32		: 1;
			uint32	ADDR: 7;
			uint32		:24;
		} bADDR;
	}	uADDR;
	union {
		uint32	nINT;
		struct _I2C_INT {
			uint32	IRQEN: 12;
			uint32		:  4;
			uint32	IRQSTAT : 12;
			uint32		: 4;
		} bINT;
	} uINT;
	union {
		uint32	nSTAT;
		struct _I2C_STAT {
			uint32 SADR 	: 8;
			uint32		:15;
			uint32 DDIR	: 1;
			uint32		: 8;
		} bSTAT;
	} uSTAT;
	uint32  tempp[2];
	union {
		uint32	nMBF;
		struct _I2C_MBF {
			uint32	MBFR : 8;
			uint32		 : 8;
			uint32	MBRT : 8;
			uint32 		 : 8;
		} bMBF;
	} uMBF;
//	uint8 DATA[7];
	union {
		uint32  nDATA0;
	} uDATA0;
	union {
		uint32  nDATA1;
	} uDATA1;
} I2C;

#define I2C_PORT0 0
#define I2C_PORT1 1
#define I2C_PORT2 2
#define I2C_PORT3 3
#define I2C_PORT4 4
#define I2C_PORT5 5
#define I2C_PORT6 6
#define I2C_PORT7 7
#define I2C_PORT8 8
#define I2C_PORT9 9
#define I2C_PORT10 10
#define I2C_PORT11 11

#define I2CM_CH0 0
#define I2CM_CH1 1
#define I2CM_CH2 2
#define I2CM_CH3 3
#define I2CM_CH4 4
#define I2CM_CH5 5
#define I2CM_CH6 6
#define I2CM_CH7 7
#define I2CS_CH0 8
#define I2CS_CH1 9
#define I2CS_CH2 10
#define I2CS_CH3 11
//
#define I2C_8BIT  0
#define I2C_16BIT 1

#define	I2C_START	((0x1)<<7)
#define	I2C_STOP	((0x1)<<6)
#define	I2C_RD		((0x1)<<5)
#define	I2C_WR		((0x1)<<4)
#define	I2C_ACK		((0x1)<<3)
#define	I2C_DELAY	((0x1)<<2)
#define	I2C_IACK	((0x1)<<0)

volatile I2C_CH *gpI2CM;
uint32 eeprom_init(void);
void eeprom_write(uint32 address, const uint8 *ucBuffer, uint32 write_size);
void eeprom_read(uint32 address, uint8 *ucBuffer, uint32 read_size);
static void IO_I2C_Wait(void);
static void IO_I2C_Stop(void);
static void IO_I2C_Write(uint32 uDATA, uint32 uCMD);
static uint32 IO_I2C_ReadBYTE(uint32 last);
//void delay1u (uint32 n);
uint32 IO_I2C_Read(uint32 last);
//uint32 IO_I2C_PortConfig(uint32 nCh);
//extern void __nop(void);
#endif
#endif
