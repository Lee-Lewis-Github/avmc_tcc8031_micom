/****************************************************************************
 *   FileName    : Main.c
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
*                                             INCLUDE FILES
*********************************************************************************************************
*/
#include <types.h>
#include <version.h>
#include <bsp.h>
#include <app_cfg.h>
#include <HAL_API.h>
#include <HAL_devices.h>
#include <HAL_Timer.h>

#if (POWERMANAGER_APP == 1)
#include <PowerManager_App.h>
#endif
#if (VEHICLE_SIGNAL_DEMO_APP == 1)
#include <VehicleSignalDemoApp.h>
#endif
#if (SERVICE_IPC_EN == 1)
#include <HAL_IPC.h>
#include <IPC_Parser.h>
#endif
#if (KEY_APP == 1)
#include <Key_App.h>
#endif
#if (SYSTEM_MONITORING_APP ==1)
#include <SystemMonitoring_App.h>
#endif
#if (NVM_MANAGER_APP == 1u)
#include <NVMManager_App.h>
#endif
#if (CONSOLE_DEMO_APP == 1)
#include <ConsoleDemoApp.h>
#endif
#if (SDM_SAMPLE_APP == 1)
#include <SdmSample.h>
#endif



#include <osal.h>
#include <main.h>
#include <bsp_os.h>
#include "debug.h"

#include <Console.h>
#include "tcc_ipc_protocol.h"

/*
*********************************************************************************************************
*                                             LOCAL DEFINES
*********************************************************************************************************
*/

#define  APP_TASK_START_STK_SIZE                       256

/*
*********************************************************************************************************
*                                            LOCAL VARIABLES
*********************************************************************************************************
*/
static uint32 BootTimeStamp[BOOT_SEQUENCE_MAX_S] = {0,0,0,0,0,0,0,0,0};

static int32	AppStatus = -1;
/*
*********************************************************************************************************
*                                         FUNCTION PROTOTYPES
*********************************************************************************************************
*/

static void AppCheckInitTimeStamp(void);
static void AppTaskStart(void *p_arg);
static void AppTaskCreate(void);
#if (APP_MAIN_TIMER == 1u) // QAC modify
static int32 AppMainTimerHandle(int32 ch, void * param);
#endif


/*
*********************************************************************************************************
*                               DRAM PERIODIC CALIBRATION WORKAROUND
*********************************************************************************************************
*/
#define PZC_WA_ENABLE 				(1u)
#if(PZC_WA_ENABLE == 1u)
#define PZC_DEBUG				(0)
#define USE_HALT 				(1)
#define TCC_DMC_BASE				(0x13300000u)
#define TCC_NIC400_BASE				(0x13140000u)
static uint32 PZC_Init(void);
static int32 PZC_WA_Handler(int32 ch, void * param);
#endif
/*
*********************************************************************************************************
*                                                cmain()
*
* Description : This is the standard entry point for C code.  It is assumed that your code will call
*               main() once you have performed all necessary initialization.
*
* Arguments   : none
*
* Returns     : none
*********************************************************************************************************
*/

void cmain (void)
{
	static uint32 AppTaskStartID = 0;
	static uint32 AppTaskStartStk[APP_TASK_START_STK_SIZE];
	int32  err;

	(void) OSAL_InitOS();

	BSP_Init(); /* Initialize BSP functions */
	// print out sdk version string.
	printf("\nSDK Version: V%d.%d.%d\n",SDK_MAJOR_VERSION,SDK_MINOR_VERSION, SDK_PATCH_VERSION);

	HAL_InitializeDevices();

	// create the first app task...
	err = OSAL_TaskCreate(&AppTaskStartID, (const uint8 *)"App Task Start", (OSAL_TASK_PTR)AppTaskStart,
						&AppTaskStartStk[0], APP_TASK_START_STK_SIZE, APP_CFG_TASK_START_PRIO, 0);
	if ( err == OSAL_ERR_NONE)
	{
		// start woring os.... never return from this function
		(void) OSAL_StartOS();
	}
}

static void AppCheckInitTimeStamp(void)
{
	//static uint32 PrevBootFootPrint = BOOT_START;
	static uint32 ipc_ready = 1;
	int32 ret = 0;

#if 0 /* Disable Check between MP and MICOM */
	if ( AppStatus < MAIN_KERNEL_INIT_START_S)
	{
		if ( *(volatile uint32 *)SRAM_BOOT_SEQ_CHECK_BASE != PrevBootFootPrint)
		{
			if (*(volatile uint32 *)SRAM_BOOT_SEQ_CHECK_BASE == MCU_BOOT_DONE)
			{
				PrevBootFootPrint = MCU_BOOT_DONE;
				if( BootTimeStamp[MCU_BOOT_DONE_S] == 0) {
					BootTimeStamp[MCU_BOOT_DONE_S] = (uint32)(BSP_OS_GetTmrTickCnt()&0xFFFFFFFF);
				}
				AppStatus = MCU_BOOT_DONE_S;
			}
			else if (*(volatile uint32 *)SRAM_BOOT_SEQ_CHECK_BASE == DRAM_INIT_DONE)
			{
				PrevBootFootPrint = DRAM_INIT_DONE_S;
				if( BootTimeStamp[DRAM_INIT_DONE_S] == 0) {
					BootTimeStamp[DRAM_INIT_DONE_S] = (uint32)(BSP_OS_GetTmrTickCnt()&0xFFFFFFFF);
				}
				AppStatus = DRAM_INIT_DONE_S;
			}
 			else if (*(volatile uint32 *)SRAM_BOOT_SEQ_CHECK_BASE == EMMC_INIT_DONE)
			{
				PrevBootFootPrint = EMMC_INIT_DONE;
				if( BootTimeStamp[EMMC_INIT_DONE_S] == 0) {
					BootTimeStamp[EMMC_INIT_DONE_S] = (uint32)(BSP_OS_GetTmrTickCnt()&0xFFFFFFFF);
				}
				AppStatus = EMMC_INIT_DONE_S;
			}
			else if (*(volatile uint32 *)SRAM_BOOT_SEQ_CHECK_BASE == DISP_INIT_DONE)
			{
				PrevBootFootPrint = DISP_INIT_DONE;
				if( BootTimeStamp[DISP_INIT_DONE_S] == 0) {
					BootTimeStamp[DISP_INIT_DONE_S] = (uint32)(BSP_OS_GetTmrTickCnt()&0xFFFFFFFF);
				}
				AppStatus = DISP_INIT_DONE_S;
			}
			else if (*(volatile uint32 *)SRAM_BOOT_SEQ_CHECK_BASE == EARLYCAM_INIT_DONE)
			{
				PrevBootFootPrint = EARLYCAM_INIT_DONE;
				if( BootTimeStamp[EARLYCAM_INIT_DONE_S] == 0) {
					BootTimeStamp[EARLYCAM_INIT_DONE_S] = (uint32)(BSP_OS_GetTmrTickCnt()&0xFFFFFFFF);
				}
				AppStatus = EARLYCAM_INIT_DONE_S;

			}
			else if (*(volatile uint32 *)SRAM_BOOT_SEQ_CHECK_BASE == MAIN_KERNEL_INIT_START)
			{
				PrevBootFootPrint = MAIN_KERNEL_INIT_START;
				if( BootTimeStamp[MAIN_KERNEL_INIT_START_S] == 0) {
					BootTimeStamp[MAIN_KERNEL_INIT_START_S] = (uint32)(BSP_OS_GetTmrTickCnt()&0xFFFFFFFF);
				}
				AppStatus = MAIN_KERNEL_INIT_START_S; // checking complete
			}
			else
			{
				/* nothing */
			}
		}
	}
#else
	AppStatus = MAIN_KERNEL_INIT_START_S; // checking complete
#endif
	if ( ipc_ready == 0)
	{
#if (SERVICE_IPC_EN == 1)
#ifdef IPC_CA53_NS
		ret = HAL_Ioctl(ipc_ch_info[IPC_SVC_CH_MAIN].halHandle, IOCTL_IPC_ISREADY, (void *)&ipc_ready, 0, 0, 0); //QAC
#endif
		if(ret == 0) //CodeSonar
		{
			if ( (ipc_ready == 1) && (BootTimeStamp[IPC_DONE_S] == 0)) {
				BootTimeStamp[IPC_DONE_S] = (uint32)(BSP_OS_GetTmrTickCnt()&0xFFFFFFFF);
			}
		}
#endif
	}
}

/*
*********************************************************************************************************
*                                          STARTUP TASK
*
* Description : This is an example of a startup task.  As mentioned in the book's text, you MUST
*               initialize the ticker only once multitasking has started.
*
* Arguments   : p_arg   is the argument passed to 'AppTaskStart()' by 'OSTaskCreate()'.
*
* Returns     : none
*
* Notes       : 1) The first line of code is used to prevent a compiler warning because 'p_arg' is not
*                  used.  The compiler should not generate any code for this statement.
*********************************************************************************************************
*/


static  void  AppTaskStart (void *p_arg)
{
	#if (APP_MAIN_TIMER == 1u) // QAC modify
	static HAL_HANDLE TimerHalHandle;
	uint32 main_timer = HAL_IO_TIMER_CH_1;
	uint32 interval = 100;// 1sec
	#endif

	#if(PZC_WA_ENABLE == 1u)
	static HAL_HANDLE WATimerHandle;
	uint32 wa_timer = HAL_IO_TIMER_CH_2;
	uint32 wa_interval = 10000u;// 1sec
	uint32 pzc_on = 0u;
	#endif

	if(OSAL_TickTimerInitialized == false) {
		BSP_OS_TmrTickInit(OSAL_TickRate);                      /* Init uC/OS periodic time src (SysTick).              */
		OSAL_TickTimerInitialized = true;
	}

	(void) OSAL_InitOSFuctions();

	/* Service Init*/
	#if (SERVICE_CONSOLE_EN == 1u)
	InitializeConsole();
	#endif
	#if (SERVICE_IPC_EN == 1u)
	IPC_CreateIPCParserTask();
	#endif

	(void)SDMInit();

	/* Create application tasks */
	AppTaskCreate();

	#if (APP_MAIN_TIMER == 1u)
	/* Sample HW Timer init*/
	TimerHalHandle = HAL_Open(HAL_TIMER, 0);
	if (TimerHalHandle != 0)
	{
		(void)HAL_Ioctl(TimerHalHandle, HAL_IO_TIMER_STARTTIMER,(void *)&main_timer, &interval, AppMainTimerHandle, 0);
	}
	#endif

	while (1)
	{  /* Task body, always written as an infinite loop.       */
		#if(PZC_WA_ENABLE == 1u)
		if ( readl(TCC_DMC_BASE + 0x20u) == 1u && pzc_on == 0u ) // wait for DRAM Init
		{
			wa_interval = PZC_Init();
			WATimerHandle = HAL_Open(HAL_TIMER, 0);
			if ( WATimerHandle != 0u )
			{
				(void)HAL_Ioctl(WATimerHandle, HAL_IO_TIMER_STARTTIMER,(void *)&wa_timer, &wa_interval, PZC_WA_Handler, 0);
			}
			pzc_on = 1u;
		}
		#endif

		AppCheckInitTimeStamp();
		printf("\n MCU Idle !!!");
		OSAL_TaskDelay(5000);
	}
}

static void AppTaskCreate(void)
{
	#if (POWERMANAGER_APP == 1)
	PowerManagerAppTaskCreate();
	#endif

	#if (CONSOLE_DEMO_APP == 1)
	ConsoleDemoAppCreate();
	#endif

	#if (VEHICLE_SIGNAL_DEMO_APP == 1)
	VehicleSignalDemoAppCreate();
	#endif

	#if (KEY_APP == 1)
	KeyAppCreate();
	#endif

	#if (SYSTEM_MONITORING_APP ==1)
	SystemMonitoringAppTaskCreate();
	#endif

	#if (NVM_MANAGER_APP == 1)
	NVMManagerAppTaskCreate();
	#endif
}
#if (APP_MAIN_TIMER == 1u) // QAC modify
static int32 AppMainTimerHandle(int32 ch, void * param)
{
	//Main Timer Call Back
	return 0; //CS : Missing Return Statement
}
#endif

#if(PZC_WA_ENABLE == 1u)
/*
*********************************************************************************************************
*                                             PZC_Init()
*
* Description : This is function for initialization of PZC WA
*
* Arguments   : none
*
* Returns     : period of ZQ calibration
*********************************************************************************************************
*/
static uint32 PZC_Init(void)
{
	uint32 period = 0;

	writel(0xfd1fd078u, TCC_DMC_BASE + 0x760u);
	writel(0xb076829du, TCC_DMC_BASE + 0x764u);
	writel(0xc594f6b3u, TCC_DMC_BASE + 0x768u);
	writel(0x884369e4u, TCC_DMC_BASE + 0x76Cu);

	period = (uint32)((readl(TCC_DMC_BASE + 0x204u)&0xFFFF0000)>>16u);
	if ( period == 0u ) {
		period = 500000;
	} else if ( period == 1u ) {
		period = 1000000;
	} else if ( period == 2u ) {
		period = 2000000;
	} else {
		period = ((period*41666)/15625)*2;
	}

	return period;
}
/*
*********************************************************************************************************
*                                       PZC_WA_Handler()
*
* Description : This is function for PZC WA
*               PZC of DRAM IP has logic error, This S/W WA operates periodic ZQ calibration instead of IP's PZC
* Arguments   : timer channel, param

* Returns     : timer return value
*********************************************************************************************************
*/
static int32 PZC_WA_Handler(int32 ch, void * param)
{
	volatile int32 count = 0;
	uint32 temp;
	uint32 rankset;
	uint8 rank;

	temp = readl(TCC_DMC_BASE + 0x200u)&0x3u;
	if ( temp == 3u ) {
		rank = 2;
	} else if ( temp == 1u ) {
		rank = 1;
	}
	#if PZC_DEBUG
	printf("DRAM RANK = %d\n", rank);
	#endif

	rankset = readl(TCC_DMC_BASE + 0x10u) & 0x300u;
	if ( rank == 2 ){
		if ( rankset == 0x100u ) {
			rankset = 0x200u;
		} else if ( rankset == 0x200u ) {
			rankset = 0x100u;
		} else {
			rankset = 0x100u;
		}
	} else {
		rankset = 0x100u;
	}


	#if PZC_DEBUG
	printf("PZC_WA_Entry\n");
	#endif
	writel(0x10000000u, TCC_DMC_BASE + 0x200u); // Periodic ZQ, Write Training off
	writel(0x0u	, TCC_DMC_BASE + 0x324u); // Dynamic power down , self-refresh off

	if ( rank == 2 ) {
		writel(0x3b0u	, TCC_DMC_BASE + 0x10u); //self-refresh exit cmd
	} else {
		writel(0x1b0u	, TCC_DMC_BASE + 0x10u); //self-refresh exit cmd
	}

	writel(0x1u	, TCC_DMC_BASE + 0x14u); //cmd issuing

        writel(rankset|0x00u  , TCC_DMC_BASE + 0x10u); // ZQC start cmd
	writel(0x1u	, TCC_DMC_BASE + 0x14u); // cmd issuing
	writel(0x4000u	, TCC_DMC_BASE + 0x108u); // mr4 periodic off

	count = 500;
	while ( count-- ) { // about 1 us
		NOP_DELAY();
	}

	count = 0;
	writel(rankset|0x10u	, TCC_DMC_BASE + 0x10u); // ZQC Latch cmd
#if USE_HALT
	writel(0x1u	, TCC_NIC400_BASE + 0x3114u); // CA7 outstand control
	writel(0x80u	, TCC_NIC400_BASE + 0x310Cu); // CA7 outstand enable
	writel(0x1u	, TCC_NIC400_BASE + 0x2114u); // CA53 outstand control
	writel(0x80u	, TCC_NIC400_BASE + 0x210Cu); // CA53 outstand enable
	while ( (readl(TCC_DMC_BASE + 0x72Cu)&0x40000000) == 0u ) {
		//; // wait reqq empty
		count++;
		if ( count > 100 ) {
			break;
		}
	}
	writel(0x1u	, 0x1351001cu);
	while ( (readl(0x1351000Cu)&0xC00u) != 0xC00u ) {
		count++;
		if ( count > 100 ) {
			break;
		}
	}
	NOP_DELAY();
#else
	writel(0x1u	, TCC_NIC400_BASE + 0x3114u); // CA7 outstand control
	writel(0x80u	, TCC_NIC400_BASE + 0x310Cu); // CA7 outstand enable
	writel(0x1u	, TCC_NIC400_BASE + 0x2114u); // CA53 outstand control
	writel(0x80u	, TCC_NIC400_BASE + 0x210Cu); // CA53 outstand enable

	writel(0x0u	, TCC_MBUSCFG_BASE + 0x58u); // DDR outstand emergency => 0
	writel(0x0u	, TCC_MBUSCFG_BASE + 0x48u); // DDR outstand => 0
#endif

#if USE_HALT
#else
	while ( (readl(TCC_DMC_BASE + 0x72Cu)&0x40000000u) == 0u ) { // wait reqq empty
		if ( count > 2 ) {
			printf("dmc fifo empty wait , count = %d\n", count);
		}
		if ( count > 100 ) {
			break;
		}
		count++;
	}
#endif
	if ( count <= 100 ) {
		writel(0x1u	, TCC_DMC_BASE + 0x14u); // cmd issuing
	}

#if USE_HALT
	NOP_DELAY();
	writel(0x0u	 , 0x1351001cu);
	writel(0x0u	 , TCC_NIC400_BASE + 0x310Cu); // CA7 outstand disable
	writel(0x0u	 , TCC_NIC400_BASE + 0x210Cu); // CA53 outstand disable
#else
	writel(0x3f3f3f3fu, TCC_MBUSCFG_BASE + 0x58u); // DDR outstand emergency => 0
	writel(0x3f3f3f3fu, TCC_MBUSCFG_BASE + 0x48u); // DDR outstand => 0

	writel(0x0u	 , TCC_NIC400_BASE + 0x310Cu); // CA7 outstand disable
	writel(0x0u	 , TCC_NIC400_BASE + 0x210Cu); // CA53 outstand disable
#endif

	writel(0x14000u	 , TCC_DMC_BASE + 0x108u); // mr4 periodic enable
	if ( rank == 2 ) {
		writel(0x10000003u, TCC_DMC_BASE + 0x200u); // periodic write training on
	} else {
		writel(0x10000001u, TCC_DMC_BASE + 0x200u); // periodic write training on
	}
	writel(0x80008000u, TCC_DMC_BASE + 0x324u); // Dynamic power down & self-refresh on

	#if PZC_DEBUG
	printf("PZC_WA_End\n");
	#endif

	return 0; //CS : Missing Return Statement
}
#endif


int32 AppGetBootSequence(void)
{
	return AppStatus;
}
uint32 AppGetBootTimeStamp(BOOT_SEQUENCE_S seq)
{
	return BootTimeStamp[seq];
}
void AppSetBootTimeStamp(BOOT_SEQUENCE_S seq, uint32 ts)
{
	BootTimeStamp[seq] = ts;
}

void SDK_GetVersionInfo(Sdk_VersionInfoType * pVersion)
{
	static const Sdk_VersionInfoType SDK_Version =
	{
		SDK_MAJOR_VERSION,
		SDK_MINOR_VERSION,
		SDK_PATCH_VERSION,
		0
	};

	if ( pVersion != 0)
	{
		OSAL_MemCopy(pVersion, &SDK_Version, sizeof(Sdk_VersionInfoType));
	}
}
