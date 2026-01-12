/****************************************************************************
 *   FileName    : HAL_CODEC.h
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
*    2016/12/06     0.1            created                      KBS
*******************************************************************************/

#ifndef __HAL_CODEC_H__
#define __HAL_CODEC_H__

typedef struct
{
	uint32 gCODECStatus;
	uint32 gCODECChannel;
	uint32 gCODECOpenOptions;
} Hal_CODECType;

enum
{
	HAL_IO_CODEC_READ = 1,
	HAL_IO_CODEC_WRITE
};


extern int32 CODEC_Open(uint32 OPTIONS);
extern int32 CODEC_Read(uint8 *buff, uint32 size);
extern int32 CODEC_Write(const uint8 *buff, uint32 size);
extern int32 CODEC_Close(void);
extern int32 CODEC_Ioctl(uint32 OPT, void* PAR1, void* PAR2, void* PAR3, void* PAR4);
#endif /* __HAL_CODEC_H__ */

