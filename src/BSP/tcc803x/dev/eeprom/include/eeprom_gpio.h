/****************************************************************************
 *   FileName    : eeprom_gpio.h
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
#ifndef _EEPROM_GPIO_H
#define _EEPROM_GPIO_H

#define HwSMUBUS            0x14000000
#define HwGPIO              ((volatile GPIO         *)(HwSMUBUS  + 0x200000))

#define EIRQ_GPIOC_5	64

//===================================================//
//         Register structure for GP(ABCDEFG)        //
//===================================================//
typedef struct {
    uint32        P0      : 1;
    uint32        P1      : 1;
    uint32        P2      : 1;
    uint32        P3      : 1;
    uint32        P4      : 1;
    uint32        P5      : 1;
    uint32        P6      : 1;
    uint32        P7      : 1;
    uint32        P8      : 1;
    uint32        P9      : 1;
    uint32        P10     : 1;
    uint32        P11     : 1;
    uint32        P12     : 1;
    uint32        P13     : 1;
    uint32        P14     : 1;
    uint32        P15     : 1;
    uint32        P16     : 1;
    uint32        P17     : 1;
    uint32        P18     : 1;
    uint32        P19     : 1;
    uint32        P20     : 1;
    uint32        P21     : 1;
    uint32        P22     : 1;
    uint32        P23     : 1;
    uint32        P24     : 1;
    uint32        P25     : 1;
    uint32        P26     : 1;
    uint32        P27     : 1;
    uint32        P28     : 1;
    uint32        P29     : 1;
    uint32        P30     : 1;
    uint32        P31     : 1;
}   GPIO_BIT1;

typedef union {
    uint32        nReg;
    GPIO_BIT1   bReg;
}   GPIO_B1_U;

typedef struct {
    uint32        P0      : 2;
    uint32        P1      : 2;
    uint32        P2      : 2;
    uint32        P3      : 2;
    uint32        P4      : 2;
    uint32        P5      : 2;
    uint32        P6      : 2;
    uint32        P7      : 2;
    uint32        P8      : 2;
    uint32        P9      : 2;
    uint32        P10     : 2;
    uint32        P11     : 2;
    uint32        P12     : 2;
    uint32        P13     : 2;
    uint32        P14     : 2;
    uint32        P15     : 2;
    uint32        P16     : 2;
    uint32        P17     : 2;
    uint32        P18     : 2;
    uint32        P19     : 2;
    uint32        P20     : 2;
    uint32        P21     : 2;
    uint32        P22     : 2;
    uint32        P23     : 2;
    uint32        P24     : 2;
    uint32        P25     : 2;
    uint32        P26     : 2;
    uint32        P27     : 2;
    uint32        P28     : 2;
    uint32        P29     : 2;
    uint32        P30     : 2;
    uint32        P31     : 2;
}   GPIO_BIT2;

typedef union {
    uint32        nReg[2];
    GPIO_BIT2   bReg;
}   GPIO_B2_U;

typedef struct {
    uint32        P0      : 4;
    uint32        P1      : 4;
    uint32        P2      : 4;
    uint32        P3      : 4;
    uint32        P4      : 4;
    uint32        P5      : 4;
    uint32        P6      : 4;
    uint32        P7      : 4;
    uint32        P8      : 4;
    uint32        P9      : 4;
    uint32        P10     : 4;
    uint32        P11     : 4;
    uint32        P12     : 4;
    uint32        P13     : 4;
    uint32        P14     : 4;
    uint32        P15     : 4;
    uint32        P16     : 4;
    uint32        P17     : 4;
    uint32        P18     : 4;
    uint32        P19     : 4;
    uint32        P20     : 4;
    uint32        P21     : 4;
    uint32        P22     : 4;
    uint32        P23     : 4;
    uint32        P24     : 4;
    uint32        P25     : 4;
    uint32        P26     : 4;
    uint32        P27     : 4;
    uint32        P28     : 4;
    uint32        P29     : 4;
    uint32        P30     : 4;
    uint32        P31     : 4;
}   GPIO_BIT4;

typedef union {
    uint32        nReg[4];
    GPIO_BIT4   bReg;
}   GPIO_B4_U;

typedef struct {
    GPIO_B1_U   uDAT;  // pGPx + 0x000 : Data
    GPIO_B1_U   uCON;  // pGPx + 0x004 : Output enable
    GPIO_B1_U   uSET;  // pGPx + 0x008 : OR func. on output data
    GPIO_B1_U   uCLR;  // pGPx + 0x00C : BIC func. on output data
    GPIO_B1_U   uXOR;  // pGPx + 0x010 : XOR func. on output data
    GPIO_B2_U   uCD;   // pGPx + 0x014 : Driver strength
    GPIO_B1_U   uPE;   // pGPx + 0x01C : PU/PD Enable func.
    GPIO_B1_U   uPS;   // pGPx + 0x020 : PU/PD Selection func.
    GPIO_B1_U   uIEN;  // pGPx + 0x024 : Input buffer Enable func.
    GPIO_B1_U   uIS;   // pGPx + 0x028 : Schimitt Input func.
    GPIO_B1_U   uSR;   // pGPx + 0x02C : Fast Slew Rate func.
    GPIO_B4_U   uFNC;  // pGPx + 0x030 : Port Configuration
} GPGROUP;

typedef struct {
    uint32        EINT0   : 8;
    uint32        EINT1   : 8;
    uint32        EINT2   : 8;
    uint32        EINT3   : 8;
    uint32        EINT4   : 8;
    uint32        EINT5   : 8;
    uint32        EINT6   : 8;
    uint32        EINT7   : 8;
    uint32        EINT8   : 8;
    uint32        EINT9   : 8;
    uint32        EINT10  : 8;
    uint32        EINT11  : 8;
    uint32        EINT12  : 8;
    uint32        EINT13  : 8;
    uint32        EINT14  : 8;
    uint32        EINT15  : 8;
}   EINTCFG;

typedef union {
    uint32        nReg[4];
    EINTCFG     bReg;
}   EINTCFG_U;

typedef struct {
    uint32                :12;
    uint32        GPO     :20;
    uint32        GPIS    : 1;
    uint32                :31;
    uint32        GPIP_L  :32;
    uint32        GPIP_H  :32;
    uint32                :32;
    uint32                :32;
}   ECIDCFG;

typedef union {
    uint32        nReg[6]; // 0x290~0x2A4
    ECIDCFG     bReg;
}   ECIDCFG_U;


typedef struct  {
  GPGROUP       pGPA;     // 0x000
  GPGROUP       pGPB;     // 0x040
  GPGROUP       pGPC;     // 0x080
  GPGROUP       pGPD;     // 0x0C0
  GPGROUP       pGPE;     // 0x100
  GPGROUP       pGPF;     // 0x140
  GPGROUP       pGPG;     // 0x180
  GPGROUP       pGPHDMI;  // 0x1C0   - removed
  GPGROUP       pGPSD1;   // 0x200   - removed
  GPGROUP       pGPSD0;   // 0x240
  EINTCFG_U     pEINTCFG; // 0x280
  ECIDCFG_U     pECIDCFG; // 0x290
  uint32          undef0[2];
  uint32          pEXTCLKCFG; // 0x2B0
  uint32          undef1[83];
  GPGROUP       pGPH;     // 0x400
  GPGROUP       pGPK;     // 0x440
} GPIO;

#endif

