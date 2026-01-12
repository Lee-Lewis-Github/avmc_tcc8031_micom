/****************************************************************************
 *   FileName    : Main.h
 *   Description : Main Application Start Entry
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

/*
*********************************************************************************************************
*                                                 MODULE
*
* Note(s) : (1) This header file is protected from multiple pre-processor inclusion through use of the
*               GLOBALS present pre-processor macro definition.
*********************************************************************************************************
*/

#ifndef  _MAIN_H_
#define  _MAIN_H_

typedef enum{
	MAIN_BOOT_START_S = 0,
	MCU_BOOT_DONE_S,
	DRAM_INIT_DONE_S,
	EMMC_INIT_DONE_S,	
	DISP_INIT_DONE_S,
	EARLYCAM_INIT_DONE_S,	
	MAIN_KERNEL_INIT_START_S,	// final.. add up above
	IPC_DONE_S,
	DEMO_APP_LAUNCH_S,
	BOOT_SEQUENCE_MAX_S
} BOOT_SEQUENCE_S;

#define BOOT_CHECK_ELAPSED_TIME 8 //(ms) can't check HW init time & S-NOR init time by SW. 

// Boot Time Stamp Code
#define BOOT_TIMER_INIT_TIME		(BOOT_CHECK_ELAPSED_TIME) + (18) //(ms) startup.s => first timer interrupt
#define BOOT_START 			0x544F4F42 // "BOOT"
#define MCU_BOOT_DONE 		0x4B4F434D // "MCOK"
#define DRAM_INIT_DONE 		0x4D415244 // "DRAM"
#define EMMC_INIT_DONE 		0x434D4D45 // "EMMC"
#define DISP_INIT_DONE 		0x50534944 // "DISP"
#define EARLYCAM_INIT_DONE 	0x4D414352 // "RCAM"
#define MAIN_KERNEL_INIT_START 	0x4E52454B // "KERN"

/*
*********************************************************************************************************
*                                            GLOBAL DEFINITIONS
*********************************************************************************************************
*/
typedef struct
{
	// SDK Software version
	uint8 sw_major_version;
	uint8 sw_minor_version;
	uint8 sw_patch_version;
	uint8 sw_version_reserve;
} Sdk_VersionInfoType;

extern void cmain (void);
extern int32 AppGetBootSequence(void);
extern uint32 AppGetBootTimeStamp(BOOT_SEQUENCE_S seq);
extern void AppSetBootTimeStamp(BOOT_SEQUENCE_S seq, uint32 ts);
extern void SDK_GetVersionInfo(Sdk_VersionInfoType * pVersion);

#endif //_MAIN_H_