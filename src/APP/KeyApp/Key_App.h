/****************************************************************************
 *   FileName    : Key_App.h
 *   Description : Key Application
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


#ifndef  _KEY_APP_H_
#define _KEY_APP_H_

/*
*********************************************************************************************************
*                                                 EXTERNS
*********************************************************************************************************
*/
#define KEY_APP_TASK_STK_SIZE			256

#define KEY_STAT_RELEASED			0
#define KEY_STAT_PRESSED			1

#define KEY_TIME_LIMIT					30

extern void KeyAppCreate(void);

#endif /* _KEY_APP_H_ */

