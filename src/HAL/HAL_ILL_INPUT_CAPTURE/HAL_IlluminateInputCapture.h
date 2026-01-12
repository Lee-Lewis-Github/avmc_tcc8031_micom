/****************************************************************************
 *   FileName    : HAL_IlluminateInputCapture.h
 *   Description : HAL illuminate signal capture using TC_IC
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
*    2016/11/14     0.1            created                      hskim
*******************************************************************************/

#ifndef __HAL_ILL_INPUT_CAPTURE_H__
#define __HAL_ILL_INPUT_CAPTURE_H__

typedef struct
{
	uint32 gILLCAPTUREStatus;
	uint32 gILLCAPTUREOpenOptions;
} Hal_ILLCAPTURE_Type;

enum
{
	HAL_IO_ILL_CAPTURE_GET_PREIOD = 1,
	HAL_IO_ILL_CAPTURE_GET_DUTY,
	HAL_IO_ILL_CAPTURE_IOCTL_MAX
};


extern Hal_ILLCAPTURE_Type  ILLCAPTURE_Main;
extern int32 ILLCAPTURE_Open(uint32 OPTIONS);
extern int32 ILLCAPTURE_Read(uint8 *buff, uint32 size);
extern int32 ILLCAPTURE_Write(const uint8 *buff, uint32 size);
extern int32 ILLCAPTURE_Close(void);
extern int32 ILLCAPTURE_Ioctl(uint32 OPT,  void* PAR1,  void* PAR2, void* PAR3, void* PAR4);
#endif /* __HAL_ILL_INPUT_CAPTURE_H__ */

