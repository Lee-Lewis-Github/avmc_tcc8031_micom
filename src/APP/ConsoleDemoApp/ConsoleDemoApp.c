/****************************************************************************
 *   FileName    : ConsoleDemoApp.c
 *   Description : Demo Application for console function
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


#define  APP_MODULE
#include <types.h>
#include <osal.h>
#include <app_cfg.h>
#if (CONSOLE_DEMO_APP ==1)
#include "debug.h"
#include <bsp.h>
#include <bsp_int.h>
#include <Console.h>
#include <tcc_wdt.h> //QAC
#include <HAL_API.h>
#include <HAL_IPC.h>
#include <NVMManager.h>
#include <HSMManagerA53.h>
#include "ConsoleDemoApp.h"
#include "suspend.h"
#include "tcc_ipc_protocol.h"
#include <reg_phys.h>
#if defined(TCC803x)
#include "fwug.h"
#endif

//static  uint32   ConsoleDemoAppTaskID; //QAC -File scope static
//static  uint32  ConsoleDemoAppTaskStk[APP_TASK_NORMAL_STK_SIZE];//QAC -File scope static

#define CONSOLE_DEMO_NO_INIT 	0
#define CONSOLE_DEMO_INIT 		1
#define CONSOLE_DEMO_PREPAIRED 	2
#define CONSOLE_DEMO_RUN 		3
#define CONSOLE_DEMO_STOP 		4
#define CONSOLE_DEMO_FINISH 		5

#define TEST_STR_LEN 20 //Compile Warning

#define CMD_NAME "console"

static int8 ascii_char;
static int8 ConsoleDemoState = CONSOLE_DEMO_NO_INIT;
static int8 ConsoleDemoTestCase = 0;
//static COMMANDLIST gConsoleDemoCommandList; //QAC -File scope static
//Static APIs
static void ConsoleDemoCommandList(uint8 argc, void * argv[]);
static void ConsoleDemoTask(void *p_arg);
//

static void ConsoleDemoCommandList(uint8 argc, void * argv[]) //QAC const for argv[]
{
	if (OSAL_StrCmp(argv[0],CMD_NAME)==0)
	{
		if ( (argc == 2) && (argv[1] != 0))
		{
			if(OSAL_StrCmp(argv[1],"start")==0)
			{
				ConsoleWriteBytes((const uint8 *)"Console Demo Start\r\n",20);
				ConsoleDemoState = CONSOLE_DEMO_RUN;
			}
			else if (OSAL_StrCmp(argv[1],"stop")==0)
			{
				ConsoleWriteBytes((const uint8 *)"Console Demo Stop\r\n",19);
				ConsoleDemoState = CONSOLE_DEMO_STOP;
			}
			else if (OSAL_StrCmp(argv[1],"end")==0)
			{
				ConsoleWriteBytes((const uint8 *)"Console Demo End\r\n",18);
				ConsoleDemoState = CONSOLE_DEMO_FINISH;
			}
			else if(OSAL_StrCmp(argv[1],"reset")==0) // system reset test
			{
				ConsoleWriteBytes((const uint8 *)"Do Reset after 1 Sec !!!\r\n",26);
				OSAL_TaskDelay(1000);
				(void)tcc_wdt_init();
				tcc_wdt_reset();
				//BSP_IntSrcDis(INT_CB_WDT0);
			}
			else if(OSAL_StrCmp(argv[1],"halt")==0) // system halt test
			{
				ConsoleWriteBytes((const uint8 *)"System Halt 1 second after !!!\r\n",32);
				OSAL_TaskDelay(1000);
				System_Halt();
			}
			else if(OSAL_StrCmp(argv[1], "fwug_test")==0)
			{
				FWUG_CopyAndJump();
			}
#ifdef TCC803x 
			else if(OSAL_StrCmp(argv[1], "suspend")==0)
			{
				//static void __iomem *suspend;//warning. set but not used
				//static void __iomem *pmu;//warning. set but not used

				//suspend = (void __iomem *)TCC_PMU_BASE_MICOM + 0xa4;
				//pmu = (void __iomem *)TCC_PMU_BASE + 0x20;
				ConsoleWriteBytes((const uint8 *)"System suspend enterr\n",32);
				(void)tcc_suspend_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_RESERVE_DET_CMD2, NULL,1); //QAC
				(void)tcc_suspend_send_packet(IPC_SVC_CH_SUB, DEMO_SIGNAL_CMD1,DEMO_RESERVE_DET_CMD2, NULL,1); //QAC

#if 0
				ConsoleWriteBytes("System suspend enterr before \n",32);
				writel(0x800, pmu);
				writel(0x1, suspend);
				ConsoleWriteBytes("System suspend enterr after\n",32);
#endif

			}
			else if(OSAL_StrCmp(argv[1], (const int8 *)"suspend_enter")==0)
			{
				static void __iomem *suspend;
				static void __iomem *pmu;

				suspend = (void __iomem *)TCC_PMU_BASE_MICOM + 0xa4;
				pmu = (void __iomem *)TCC_PMU_BASE + 0x20;
				ConsoleWriteBytes((const uint8 *)"R5 suspend entern",32);

				writel(0x800, pmu);
				writel(0x1, suspend);
			}
#endif
			else //QAC if - else if - else
			{
				; // no statement
			}
		}
		else if ( (argc == 3) && (argv[1] != 0))
		{
			if(OSAL_StrCmp(argv[1],"test")==0)
			{
				OSAL_MemCopy(&ascii_char, argv[2], 1);
				ConsoleDemoState = CONSOLE_DEMO_RUN;
				ConsoleDemoTestCase = 1;
			}
#if (SERVICE_NVMMANAGER_EN == 1u)
			else if(OSAL_StrCmp(argv[1],"nvm_test")==0)
			{
				//#define TEST_STR_LEN 20 // GHC Warning : #define may not be used within a block
				uint8 str[TEST_STR_LEN];
				uint32 strLen = 0;
				int32 ret = 0;
				int16 cmp = 0;

				strLen = OSAL_StrLen(argv[2]);
				if(strLen > TEST_STR_LEN) {
					ConsoleWriteBytes((const uint8 *)"Please input less than 20 character !!!\r\n",41);
				} else {
					uint8 inputBuff[TEST_STR_LEN];
					OSAL_MemCopy(inputBuff, argv[2], strLen);
					ret = NVMM_Write(0, inputBuff, strLen);
					if(ret != NVMM_ERR_NONE) {
						ConsoleWriteBytes((const uint8 *)"NVM Test Fail !!!\r\n",19);
					} else {
						OSAL_MemSet(str, 0, TEST_STR_LEN);
						ret = NVMM_Read(0, str, strLen);
						if(ret != NVMM_ERR_NONE) {
							ConsoleWriteBytes((const uint8 *)"NVM Test Fail !!!\r\n",19);
						} else {
							cmp = OSAL_StrCmp(argv[2], (const int8 *)str);
							if(cmp == 0) {
								ConsoleWriteBytes((const uint8 *)"NVM Test Success !!!\r\n",22);
							} else {
								ConsoleWriteBytes((const uint8 *)"NVM Test Fail !!!\r\n",19);
							}
						}
						
					}
				}

				ConsoleDemoState = CONSOLE_DEMO_STOP;
			}
#endif
#if (SERVICE_HSMMANAGER_EN == 1u)
			else if(OSAL_StrCmp(argv[1], "hsm_test")==0)
			{
				TCCTHSM_Test((uint8*)argv[2]);
			}
#endif
#if (SERVICE_IPC_EN == 1u)
			else if(OSAL_StrCmp(argv[1], "ipc_ping")==0)
			{
				int32 halRet;
				
				if(OSAL_StrCmp(argv[2], "ca53")==0)
				{
					#ifdef IPC_CA53_NS
					halRet = HAL_Ioctl(ipc_ch_info[IPC_SVC_CH_MAIN].halHandle, IOCTL_IPC_PING_TEST, 0, 0, 0, 0);
					if(halRet == HAL_OK) {
						ConsoleWriteBytes((const uint8 *)"IPC ping test OK!\r\n",19);
					} else {
						ConsoleWriteBytes((const uint8 *)"IPC ping test FAIL!\r\n",21);
					}
					#else
					ConsoleWriteBytes((const uint8 *)"IPC CA53 is not supported!\r\n",28);
					#endif
				}
				if(OSAL_StrCmp(argv[2], "ca7")==0)
				{
					#ifdef IPC_CA7_NS
					halRet = HAL_Ioctl(ipc_ch_info[IPC_SVC_CH_SUB].halHandle, IOCTL_IPC_PING_TEST, 0, 0, 0, 0);
					if(halRet == HAL_OK) {
						ConsoleWriteBytes((const uint8 *)"IPC ping test OK!\r\n",19);
					} else {
						ConsoleWriteBytes((const uint8 *)"IPC ping test FAIL!\r\n",21);
					}
					#else
					ConsoleWriteBytes((const uint8 *)"IPC CA7 is not supported!\r\n",27);
					#endif
				}
				
			}
#endif
			else //QAC if - else if - else
			{
				; // no statement
			}
		}
		else //QAC if - else if - else
		{
			; // no statement
		}

	}
}

static void ConsoleDemoTask(void *p_arg)
{
	int8 serviceState;
	//int32 ret32s;//warning. set but not used
	uint16 delay =1;
	static COMMANDLIST gConsoleDemoCommandList;//QAC -File scope static
	
	while (BSP_TRUE) {
		switch(ConsoleDemoState)
		{
			case CONSOLE_DEMO_NO_INIT:
				//wait for running console service.
				serviceState = ConsoleServiceState();
				if ( serviceState == 1)
				{ //QAC
					ConsoleDemoState = CONSOLE_DEMO_INIT;
				}
				break;
			case CONSOLE_DEMO_INIT:
				OSAL_MemSet(&gConsoleDemoCommandList,0x00,sizeof(COMMANDLIST));
				(void)AddConsoleCommand(&gConsoleDemoCommandList, (uint8 *)CMD_NAME, (CmdFuncType *)ConsoleDemoCommandList,(uint8 *)"Console Demo Command");
				ConsoleDemoState = CONSOLE_DEMO_PREPAIRED;
				break;
			case CONSOLE_DEMO_PREPAIRED:
				break;
			case CONSOLE_DEMO_RUN:
				{
					int32 i, sendByte = 512;
					switch (ConsoleDemoTestCase)
					{
						case 1: // echo reply
							ConsoleWriteBytes((const uint8 *)"\r\nEcho Start\r\n",14UL);
							for( i =0; i < sendByte; i++)
							{
								ConsoleWriteBytes((const uint8 *)&ascii_char,1UL);
							}
							ConsoleWriteBytes((const uint8 *)"\r\nEcho End\r\n",12UL);
							delay = 1000; // 1S delay
							break;
						default:
							break;
					}
				}
				break;
			case CONSOLE_DEMO_STOP:
				break;
			case CONSOLE_DEMO_FINISH:
				break;
			default:
				break;
		}
		OSAL_TaskDelay(delay);
	}
}

void ConsoleDemoAppCreate(void)
{
	//int32 err; // CS: Unused Value 
	static  uint32   ConsoleDemoAppTaskID; //QAC -File scope static
	static  uint32  ConsoleDemoAppTaskStk[APP_TASK_NORMAL_STK_SIZE];//QAC -File scope static
	
	(void)OSAL_TaskCreate(&ConsoleDemoAppTaskID, (const uint8 *)"Con Demo Task", (OSAL_TASK_PTR)ConsoleDemoTask, 
						(const void *)&ConsoleDemoAppTaskStk[0], APP_TASK_NORMAL_STK_SIZE, CONSOLE_DEMO_APP_PRIORITY, 0);

	#if 0 // CS : Empty if Statement
	if ( err != OSAL_ERR_NONE)
	{
		; //todo something for error
	}
	#endif

}

#endif

