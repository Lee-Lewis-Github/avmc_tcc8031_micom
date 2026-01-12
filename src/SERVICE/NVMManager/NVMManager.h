/****************************************************************************
 *   FileName    : NVMManager.h
 *   Description :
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

#ifndef _NVMMANAGER_H_
#define _NVMMANAGER_H_

/****************** NVM Items ******************/
#define NVMM_ITEM_PWR_SIZE 4

#define NVMM_ITEM_PWR_BODY_BATT "BATT"
#define NVMM_ITEM_PWR_BODY_ACC "ACC "


/* ITEM[0-1] : ITEM size info, ITEM[2-255] : ITEM */
#define NVMM_ITEM_MAINAP_TOTAL_SIZE 0x100
#define NVMM_ITEM_MAINAP_HEADER_SIZE 0x2
#define NVMM_ITEM_MAINAP_BODY_SIZE NVMM_ITEM_MAINAP_TOTAL_SIZE-NVMM_ITEM_MAINAP_HEADER_SIZE

typedef enum
{
	NVMM_ITEM_PWR = 0,
	NVMM_ITEM_MAINAP = 0x100, //0x100 ~ 0x1F00
	NVMM_ITEM_MAX = 0x2000
} NVMM_ITEM_ADDR;

enum
{
	NVMM_STATE_IDLE,
	NVMM_STATE_DEVICE_BUSY,
	NVMM_STATE_IPC_BUSY,
	NVMM_STATE_MAX
};

enum
{
	NVMM_ERR_INVALID_PARAM = -4,
	NVMM_ERR_INITIALIZE_FAIL = -3,
	NVMM_ERR_READ_FAIL = -2,
	NVMM_ERR_WRITE_FAIL = -1,
	NVMM_ERR_NONE = 0
};

typedef struct NVMM_INFO_TYPE
{
	uint32 target;
	uint32 currentState;
	HAL_HANDLE NVMHalHandle;
} NVMM_INFO;

extern int32 NVMM_Init(uint32 target);
extern int32 NVMM_Read(uint16 addr, uint8* buffer, uint32 size);
extern int32 NVMM_Write(uint16 addr, uint8* buffer, uint32 size);
extern int32 NVMM_Deinit(uint32 target);
#if 0
extern uint32 NVMM_GetRemainSize(uint32 target);
extern uint32 NVMM_GetUsedSize(uint32 target);
extern uint32 NVMM_GetCurrentAddr(uint32 target);
#endif
#endif	/* _NVMMANAGER_H_ */
