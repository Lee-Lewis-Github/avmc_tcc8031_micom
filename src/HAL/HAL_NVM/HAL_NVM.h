/****************************************************************************
 *   FileName    : HAL_NVM.h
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
/******************************************************************************
*  yyyy/mm/dd     ver            descriptions                Author
*	---------	--------   ---------------       -----------------
*    2017/04/05     0.1            created                      bskim
*******************************************************************************/

#ifndef __HAL_NVM_H__
#define __HAL_NVM_H__

typedef struct NVM_INFO_TYPE
{
	uint32 blockSize;
	uint32 totalBlockCount;
	uint32 totalSize;
	uint32 remainSize;
	uint32 usedSize;
	uint32 currentAddr;
	uint32 currentState;
	uint32 target;
} NVM_INFO;

typedef struct
{
	uint32 gHALNVMStatus;
	uint32 gHALNVMOpenOptions;
	NVM_INFO NVMInfo;
} Hal_NVMType;

enum
{
	NVM_TYPE_FRAM,
	NVM_TYPE_NAND,
	NVM_TYPE_MAX
};

enum
{
	HAL_IO_NVM_INIT_NVM_INFO = 0,
	HAL_IO_NVM_READ,
	HAL_IO_NVM_WRITE,
	HAL_IO_NVM_MAX,
};

extern int32 NVM_Open(uint32 OPTIONS); //QAC
extern int32 NVM_Read(uint8 *buff, uint32 size);
extern int32 NVM_Write(const uint8 *buff, uint32 size);
extern int32 NVM_Close(void);
extern int32 NVM_Ioctl(uint32 OPT, void* PAR1, void* PAR2, void* PAR3, void* PAR4); //QAC

#endif /* __HAL_NVM_H__ */

