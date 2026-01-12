/****************************************************************************
 *   FileName    : app_cfg.h
 *   Description : configuration of micom application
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
#ifndef  _APP_CFG_H_
#define  _APP_CFG_H_

/*
*********************************************************************************************************
*                                            TASK STACK SIZES
*                             Size of the task stacks (# of WARD entries)
*********************************************************************************************************
*/

#define  APP_TASK_USER_STK_SIZE                         128
#define  APP_TASK_NORMAL_STK_SIZE                   128 /* normal measn that task has no deep fucnction call or large local variable/array */
#define  APP_TASK_MEDIUM_STK_SIZE                   256 /* medium measn that task has some fucnction call or small local variables/arrays */


/*
*********************************************************************************************************
*                                    SYSTEM SERVICE CONFIGURE:
*********************************************************************************************************
*/
#define SERVICE_CONSOLE_EN			1u  //for console service
#define SERVICE_NVMMANAGER_EN			0u  //for Non Volatile Memory service
#define SERVICE_IPC_EN			1u  //for Inter processor Communication service
#define SERVICE_HSMMANAGER_EN	        0u  //for HSM service

/*
*********************************************************************************************************
*                                     Supported APP CONFIGURATION
*********************************************************************************************************
*/
#define POWERMANAGER_APP (0)  //for power manager applicaiton
#define CONSOLE_DEMO_APP (0)  //for console(uart) demo applicaiton
#define VEHICLE_SIGNAL_DEMO_APP (0)  //for vehicle signal demo applicaiton (only for DEMO)
#define KEY_APP (1)  //for key(ADC+Rotary) manager applicaiton
#if (KEY_APP == 1)
#define KEY_SEND_TO_MULTIFUL_CORE //this feature is supported only for tcc803x device
#endif
#define SDM_SAMPLE_APP (1) ////for sdm bypass applicaiton

#define SYSTEM_MONITORING_APP (1) //for system monitoring applicaiton
#define NVM_MANAGER_APP (0)  //for Non Volatile Memory applicaiton
#define APP_MAIN_TIMER	(0)//HW Timer

#if (POWERMANAGER_APP == 1)
#define FEATURE_PWDN_WAIT	0  //0=direct power down mode, 1=wait for entering the power down mode till expired time defined as "PWDN_WAIT_TIME"
#define PWDN_WAIT_TIME		300  //10ms * 300 = 3sec
#endif


/*
*********************************************************************************************************
*                                     SYSTEM FUNCTIONS
*********************************************************************************************************
*/

#endif
