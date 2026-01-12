/****************************************************************************
 *   FileName    : VehicleSignalDemoApp.c
 *   Description : Demo Application for Vehicle Signal Handling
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
#include <bsp.h>
#include <bsp_os.h>
#include <gpio.h>
#include <reg_phys.h>
#include <HAL_API.h>
#include <HAL_devices.h>
#include <HAL_IPC.h>
#include "tcc_ipc_protocol.h"

#include <main.h>
#include "HAL_TIMER/HAL_Timer.h"
#ifdef USE_HAL_CONSOLE
#include "HAL_CONSOLE/HAL_Console.h"
#endif
#ifdef USE_HAL_ADC_KEY
#include "HAL_ADC_KEY/HAL_ADCKey.h"
#endif
#ifdef USE_HAL_ILL_PWM_OUT
#include "HAL_ILL_PWM_OUT/HAL_IlluminatePwmOut.h"
#endif
#ifdef USE_HAL_SPEED_PWM_OUT
#include "HAL_SPEED_PWM_OUT/HAL_SpeedPwmOut.h"
#endif
#ifdef USE_HAL_ILL_INPUT_CAPTURE
#include "HAL_ILL_INPUT_CAPTURE/HAL_IlluminateInputCapture.h"
#endif
#ifdef USE_HAL_SPEED_INPUT_CAPTURE
#include "HAL_SPEED_INPUT_CAPTURE/HAL_SpeedInputCapture.h"
#endif

#include <app_cfg.h>

#if (SERVICE_CONSOLE_EN == 1u)
#include <Console.h>
#endif

#if (VEHICLE_SIGNAL_DEMO_APP ==1)
#include "VehicleSignalDemoApp.h"
#endif

typedef struct 
{
	uint32 InitCode;
	uint8 ACCFlag;
	uint8 ChcekReadyForCounterPart;
	uint16 SpeedVal;
	uint8 ILLVal;
	uint8 ReverseDet;
	uint8 ClimateAutoSel;
	uint16 ClimateTemperatureVal;
	uint8 ClimateOnAndOffFlag;
	uint8 ClimateACFlag;
	uint8 ClimateWindPathMode;
	uint8 ClimateAirInterOuterMode;
	uint8 ClimateFrontHeatLine;
	uint8 ClimateRearHeatLine;
} VSD_MAIN_Type;

#define ILL_STEP	100
#define SPEED_STEP 300

#if (VEHICLE_SIGNAL_DEMO_APP ==1)

#define ILL_PLUS_PORT_BASE	(0x14200000 + 0x040)
#define ILL_PLUS_PORT_NUM	BSP_BIT_26
#define RCAM_DET_PORT_BASE	(0x14200000 + 0x440)
#define RCAM_DET_PORT_NUM	BSP_BIT_03
#define DOOR_TRUNK_OPEN_PORT_BASE (0x14200000 + 0x400)
#define DOOR_OPEN_PORT_NUM  BSP_BIT_04
#define TRUNK_OPEN_PORT_NUM  BSP_BIT_05
#define ACC_PORT_BASE 		(0x14800000 + 0x800)
#define GPIOK_PORT_BASE 	(0x14200000 + 0x400)
#define ACC_PORT_NUM0 		BSP_BIT_00
#define ACC_PORT_NUM1 		BSP_BIT_01

/* static function*/
static int32 vsd_atoi(const int8 *str);
static void vsd_itoa(int32 integer, int8 *str);

static int32 vsd_atoi(const int8 *str)
{     
	int32 retInteger=0; 
	while((*str) != 0)
	{
		retInteger = ((retInteger*10) + (*str)) - '0';
		str++;
	} 
	return retInteger; 
} 

static void vsd_itoa(int32 integer, int8 *str)
{ 
	int32 i; // CS : Useless Assignment 
	int32 radix = 10; 
	int32 deg=1; 
	int32 cnt = 0; 

	while(1)
	{  
		if( (integer/deg) > 0) 
		{
			cnt++; 
		}
		else
		{
			break; 
		}
		deg = (deg*radix); 	
	} 
	deg = (deg/radix); 	

	for(i=0; i<cnt; i++)
	{   
		*(str+i) = (int8)/* QAC - Implicit conversion */((integer/deg) + '0');
		integer -= ((integer/deg) * deg);
		deg = (deg/radix);
	} 
	*(str+i) = '\0';  
}  



#ifdef VSD_RECEIVER
//#define ICTC_USE_INTERRUPT // otherwise pooling in 20ms
#define TCTC_CHECK_INTERVAL_ms 1

static VSD_MAIN_Type ReceiverMainVal;
static HAL_HANDLE IllICTCHalHandle;
static HAL_HANDLE SpeedICTCHalHandle;
static COMMANDLIST gConsoleVSDReceiverCommandList;
#define VSD_RECEIVER_CMD_NAME "VSDR"
static int8 ascii_temperature[5];
static uint32 VSDReceiverSignalGenFlagID;
static  uint32   VSDReceiverMonitorTaskID; 
static  uint32  VSDReceiverMonitorTaskStk[APP_TASK_NORMAL_STK_SIZE];

#define VSDR_FLAG_SPEED 				0x00000001
#define VSDR_FLAG_ILLUMINATION		0x00000002

#define VSDR_SPEED_MAX			300
//#define VSDR_SPEED_ZERO_PERIOD	12040 // rst mode
//#define VSDR_SPEED_300_PERIOD	8440 // rst mode	
#define VSDR_SPEED_ZERO_PERIOD	21050 //imm mode
#define VSDR_SPEED_300_PERIOD	2806 // imm mode

#define VSDR_SPEED_ONE_STEP	((VSDR_SPEED_ZERO_PERIOD -VSDR_SPEED_300_PERIOD)/VSDR_SPEED_MAX)

#define VSDR_ILL_MAX				100
#define VSDR_ILL_ZERO_PERIOD		0x50DD
#define VSDR_ILL_100_PERIOD		0x3147	

#define VSDR_ILL_ONE_STEP	((VSDR_ILL_ZERO_PERIOD -VSDR_ILL_100_PERIOD)/VSDR_ILL_MAX)
#define ILL_TABLE
//#define INPUT_CAL
#ifdef INPUT_CAL
int32 cal_capture_start = 0;
int32 cal_captured= 0;
int32 cal_capture_index = 0;
int32 table[301];
#endif

static const uint16 speed_period_table[301] = //final tune base on pwm 24Mhz
{
0x522B, 0x521C, 0x520D, 0x51FD, 0x51EF, 0x51DF, 0x51D0, 0x51C1, 
0x51B2, 0x51A2, 0x5193, 0x5184, 0x5175, 0x5165, 0x5156, 0x5147, 
0x5138, 0x5128, 0x5119, 0x510A, 0x50FB, 0x50EB, 0x50DC, 0x50CD, 
0x50BE, 0x50AE, 0x509F, 0x5091, 0x5080, 0x5072, 0x5062, 0x5053, 
0x5044, 0x5035, 0x5025, 0x5016, 0x5006, 0x4FF7, 0x4FE8, 0x4FD9, 
0x4FCA, 0x4FBA, 0x4FAB, 0x4F9C, 0x4F8D, 0x4F7E, 0x4F6F, 0x4F60, 
0x4F50, 0x4F41, 0x4F31, 0x4F22, 0x4F13, 0x4F04, 0x4EF4, 0x4EE5, 
0x4ED6, 0x4EC7, 0x4EB7, 0x4EA8, 0x4E99, 0x4E8A, 0x4E7A, 0x4E6C, 
0x4E5C, 0x4E4C, 0x4E3D, 0x4E2E, 0x4E1F, 0x4E10, 0x4E01, 0x4DF1, 
0x4DE2, 0x4DD3, 0x4DC4, 0x4DB4, 0x4DA5, 0x4D95, 0x4D86, 0x4D77, 
0x4D68, 0x4D59, 0x4D49, 0x4D3A, 0x4D2B, 0x4D1B, 0x4D0C, 0x4CFD, 
0x4CEE, 0x4CDF, 0x4CCF, 0x4CC0, 0x4CB1, 0x4CA1, 0x4C92, 0x4C83, 
0x4C74, 0x4C65, 0x4C56, 0x4C46, 0x4C37, 0x4C28, 0x4C19, 0x4C09, 
0x4BFA, 0x4BEA, 0x4BDB, 0x4BCC, 0x4BBD, 0x4BAE, 0x4B9E, 0x4B90, 
0x4B80, 0x4B71, 0x4B62, 0x4B53, 0x4B43, 0x4B34, 0x4B25, 0x4B16, 
0x4B06, 0x4AF7, 0x4AE7, 0x4AD9, 0x4AC9, 0x4ABA, 0x4AAA, 0x4A9B, 
0x4A8C, 0x4A7D, 0x4A6D, 0x4A5F, 0x4A4F, 0x4A40, 0x4A30, 0x4A22, 
0x4A12, 0x4A03, 0x49F4, 0x49E4, 0x49D5, 0x49C6, 0x49B7, 0x49A7, 
0x4998, 0x4989, 0x497A, 0x496B, 0x495B, 0x494C, 0x493D, 0x492D, 
0x491F, 0x490F, 0x4900, 0x48F1, 0x48E2, 0x48D2, 0x48C3, 0x48B4, 
0x48A4, 0x4895, 0x4886, 0x4877, 0x4867, 0x4858, 0x4849, 0x4839, 
0x482A, 0x481B, 0x480C, 0x47FD, 0x47EE, 0x47DE, 0x47CF, 0x47BF, 
0x47B0, 0x47A1, 0x4792, 0x4782, 0x4774, 0x4764, 0x4755, 0x4746, 
0x4736, 0x4727, 0x4718, 0x4708, 0x46F9, 0x46EA, 0x46DB, 0x46CC, 
0x46BC, 0x46AD, 0x469E, 0x468F, 0x467F, 0x4671, 0x4661, 0x4652, 
0x4642, 0x4633, 0x4624, 0x4615, 0x4605, 0x45F7, 0x45E7, 0x45D8, 
0x45C9, 0x45B9, 0x45AA, 0x459B, 0x458B, 0x457D, 0x456D, 0x455E, 
0x454E, 0x453F, 0x4530, 0x4522, 0x4512, 0x4502, 0x44F3, 0x44E4, 
0x44D5, 0x44C5, 0x44B6, 0x44A7, 0x4498, 0x4489, 0x4479, 0x446A, 
0x445B, 0x444C, 0x443D, 0x442D, 0x441E, 0x440F, 0x43FF, 0x43F0, 
0x43E1, 0x43D1, 0x43C2, 0x43B3, 0x43A4, 0x4395, 0x4385, 0x4376, 
0x4367, 0x4358, 0x4348, 0x4339, 0x432A, 0x431A, 0x430C, 0x42FC, 
0x42ED, 0x42DE, 0x42CE, 0x42BF, 0x42B0, 0x42A1, 0x4291, 0x4282, 
0x4273, 0x4263, 0x4254, 0x4245, 0x4236, 0x4226, 0x4218, 0x4208, 
0x41F9, 0x41EA, 0x41DA, 0x41CC, 0x41BC, 0x41AD, 0x419D, 0x418E, 
0x417F, 0x4170, 0x4161, 0x4151, 0x4142, 0x4133, 0x4123, 0x4114, 
0x4105, 0x40F6, 0x40E7, 0x40D8, 0x40C8, 0x40B9, 0x40A9, 0x409B, 
0x408B, 0x407C, 0x406D, 0x405D, 0x404E
};

#ifdef ILL_TABLE
static const uint16 ill_period_table[5] = //final tune base on pwm 24Mhz
{
	0x4b9f, 0x4511, 0x3e85, 0x37f8, 0x316b
};
#endif
#define	ABS(x,y)  (((x)>(y))?(x)-(y):(y)-(x))

static void VSDReceiverMonitorTaskCreate(void);

static uint16 SpeedSearchTable(uint32 prev, uint32 period)
{
	int32 i, max_entry= 301;
	int32 found;
	uint16 ret;
	if ( speed_period_table[prev] >= period)
	{
		if ( prev < max_entry)
		{
			for( i= prev; i < max_entry; i++)
			{
				if( speed_period_table[i] <= period)
				{
					break;
				}
			}
			if ( ABS(speed_period_table[i-1], period) < ABS(speed_period_table[i], period)) 
			{
				found = i-1;
			}
			else
			{
				found = i;
			}

			if ( found > (max_entry -1))
			{
				found = (max_entry -1);
			}
		}
		else
		{
			found = (max_entry -1);
		}
	}
	else
	{
		if ( prev >= 1)
		{
			for( i= prev; i >= 0; i--)
			{
				if( speed_period_table[i] >= period)
				{
					break;
				}
			}
			if ( ABS(speed_period_table[i+1], period) < ABS(speed_period_table[i], period)) 
			{
				found = i+1;
			}
			else
			{
				found = i;
			}

			if ( found < 0)
			{
				found = 0;
			}
		}
		else
		{
			found = 0;
		}
	}
	ret = (uint16)(found&0xFFFF);
	return ret;
}
#if 0//def ILL_TABLE
static uint32 ILLSearchTable(uint32 prev, uint32 period)
{
	uint32 i, max_entry= 5;
	uint32 found;
	if ( ill_period_table[prev] >= period)
	{
		if ( prev < max_entry)
		{
			for( i= prev; i < max_entry; i++)
			{
				if( ill_period_table[i] <= period)
					break;
			}
			if ( ABS(ill_period_table[i-1], period) < ABS(ill_period_table[i], period)) 
				found = i-1;
			else
				found = i;
		}
		else
		{
			found = max_entry;
		}
	}
	else
	{
		if ( prev >= 1)
		{
			for( i= prev; i >= 0; i--)
			{
				if( ill_period_table[i] >= period)
					break;
			}
			if ( ABS(ill_period_table[i+1], period) < ABS(ill_period_table[i], period)) 
				found = i+1;
			else
				found = i;
		}
		else
		{
			found = 0;
		}
	}
	return found;
}
#endif
static void ConsoleVSDReceiverCommandList(uint8 argc, void *argv[])
{
	COMMANDLIST *pCommand;//=pCommandListHead->pNext;
	uint8 tempCmd[4];
	if (OSAL_StrCmp(argv[0],VSD_RECEIVER_CMD_NAME)==0)
	{
		if ( (argc == 2) && (argv[1] != 0))
		{
			if(OSAL_StrCmp(argv[1],"1")==0)
			{
				// Auto Select
				tempCmd[0] = DEMO_CLIMATE_AUTO_DATA0;
				tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,1);
			}
			else if (OSAL_StrCmp(argv[1],"START")==0)
			{
				ReceiverMainVal.ChcekReadyForCounterPart = 1;
			}
		}
		else if ( (argc == 3) && (argv[1] != 0) && (argv[2] != 0))
		{
			if(OSAL_StrCmp(argv[1],"0")==0)
			{
				// Parking mode detect
				if(OSAL_StrCmp(argv[2],"0")==0)
				{	
					tempCmd[0] = 0;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_RESERVE_DET_CMD2, tempCmd ,1);
				}
				else if(OSAL_StrCmp(argv[2],"1")==0)
				{
					tempCmd[0] = 1;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_RESERVE_DET_CMD2, tempCmd ,1);
				}
				else 	if(OSAL_StrCmp(argv[2],"2")==0)
				{	
					tempCmd[0] = 2;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_RESERVE_DET_CMD2, tempCmd ,1);
				}
				else if(OSAL_StrCmp(argv[2],"3")==0)
				{
					tempCmd[0] = 3;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_RESERVE_DET_CMD2, tempCmd ,1);
				}
			}
			else if(OSAL_StrCmp(argv[1],"2")==0)
			{
				uint16 temp;
				OSAL_MemCopy(&ascii_temperature, argv[2], 4);
				ascii_temperature[4]= '\0';
				if ( OSAL_StrNCmp(ascii_temperature, "LOW", 3) == 0)
				{
					temp = 0;
				}
				else if ( OSAL_StrNCmp(ascii_temperature, "HIG", 3) == 0)
				{
					temp = 0xffff;
				}
				else
				{
					temp = vsd_atoi(ascii_temperature);
				}
				
				tempCmd[0] = DEMO_CLIMATE_TEMPERATURE_DATA0;
				tempCmd[2] = (temp&0xFF);
				tempCmd[1] = ((temp>>8)&0xFF);
				tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,3);
			}
			else if (OSAL_StrCmp(argv[1],"3")==0)
			{
				tempCmd[0] = DEMO_CLIMATE_ONOFF_DATA0;
				// On/Off
				if(OSAL_StrCmp(argv[2],"0")==0)
				{	
					tempCmd[1] = 0;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
				else if(OSAL_StrCmp(argv[2],"1")==0)
				{
					tempCmd[1] = 1;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
			}
			else if (OSAL_StrCmp(argv[1],"4")==0)
			{
				tempCmd[0] = DEMO_CLIMATE_AC_DATA0;
				// A/C
				if(OSAL_StrCmp(argv[2],"0")==0)
				{
					tempCmd[1] = 0;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
				else if(OSAL_StrCmp(argv[2],"1")==0)
				{
					tempCmd[1] = 1;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
			}
			else if (OSAL_StrCmp(argv[1],"5")==0)
			{
				tempCmd[0] = DEMO_CLIMATE_WIND_MODE_DATA0;
				// Wind Path
				if(OSAL_StrCmp(argv[2],"0")==0)
				{
					// Up + Down
					tempCmd[1] = 0;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
				else if(OSAL_StrCmp(argv[2],"1")==0)
				{
					// down
					tempCmd[1] = 1;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
				else if(OSAL_StrCmp(argv[2],"2")==0)
				{
					// Down
					tempCmd[1] = 2;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
				else if(OSAL_StrCmp(argv[2],"3")==0)
				{
					// up
					tempCmd[1] = 3;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
			}
			else if (OSAL_StrCmp(argv[1],"6")==0)
			{
				tempCmd[0] = DEMO_CLIMATE_AIR_INOUT_DATA0;
				// Air Path
				if(OSAL_StrCmp(argv[2],"0")==0)
				{
					// Inter
					tempCmd[1] = 0;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
				else if(OSAL_StrCmp(argv[2],"1")==0)
				{
					// Outer
					tempCmd[1] = 1;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
				else if(OSAL_StrCmp(argv[2],"2")==0)
				{
					// Auto
					tempCmd[1] = 2;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
			}
			else if (OSAL_StrCmp(argv[1],"7")==0)
			{
				// Front HeatLine
				tempCmd[0] = DEMO_CLIMATE_FRONT_HEATLINE_DATA0;
				if(OSAL_StrCmp(argv[2],"0")==0)
				{
					// Off
					tempCmd[1] = 0;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
				else if(OSAL_StrCmp(argv[2],"1")==0)
				{
					// On
					tempCmd[1] = 1;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
			}
			else if (OSAL_StrCmp(argv[1],"8")==0)
			{
				// Rear HeatLine
				tempCmd[0] = DEMO_CLIMATE_REAR_HEATLINE_DATA0;
				if(OSAL_StrCmp(argv[2],"0")==0)
				{
					// Off
					tempCmd[1] = 0;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
				else if(OSAL_StrCmp(argv[2],"1")==0)
				{
					// On
					tempCmd[1] = 1;
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_CLIMATE_CMD2, tempCmd ,2);
				}
			}
			#ifdef INPUT_CAL
			else if (OSAL_StrCmp(argv[1],"9")==0)
			{
				if(OSAL_StrCmp(argv[2],"9")==0)
				{
					cal_capture_start = 1;
				}
				else if(OSAL_StrCmp(argv[2],"8")==0)
				{
					cal_capture_index++;
				}
			}
			#endif
		}

	}
}

static void VSDDemoReceiverIPCHandler(uint16 cmd2, uint8 *data, uint16 length)
{
	if ( (data != 0) && (length != 0))
	{
		switch(cmd2)
		{
			case DEMO_MAIN_APP_LAUNCHED_CMD2:// 		0x10
				AppSetBootTimeStamp(DEMO_APP_LAUNCH_S, (uint32)(BSP_OS_GetTmrTickCnt()&0xFFFFFFFF));
				break;

			default:
				break;
		}
	}
}

static void SetInputSignalPort(void)
{
	int32 lHALRet;
	// ILL+ [GPIO_FUNA_B26/GPIO_FUNB_F22]
	//*(volatile uint32 *)(ILL_PLUS_PORT_BASE + 0x38) &= (~0x0F000000);//function for GPIO
	//*(volatile uint32 *)(ILL_PLUS_PORT_BASE + 0x04) &= (~ILL_PLUS_PORT_NUM);//DOE => input
	(void)gpio_config(TCC_GPB(26), (GPIO_FUNC(0) | GPIO_INPUT));
	
	// ILL- IC_TC 
	IllICTCHalHandle = HAL_Open(HAL_ILL_CAPTURE, 0);// ILL
	//if ( IllICTCHalHandle !=0) //CS : Empty if Statement 
	//{

	//}

	// SPEED IC_TC [GPIO_H06]
	SpeedICTCHalHandle = HAL_Open(HAL_SPEED_CAPTURE, 0);// ILL
	//if ( SpeedICTCHalHandle !=0)//CS : Empty if Statement 
	//{

	//}
	// RCAM DET [GPIO_K03]
	//*(volatile uint32 *)(RCAM_DET_PORT_BASE + 0x30) &= (~0x0000F000);//function for GPIO
	//*(volatile uint32 *)(RCAM_DET_PORT_BASE + 0x04) &= (~RCAM_DET_PORT_NUM);//DOE => input
	(void)gpio_config(TCC_GPK(3), (GPIO_FUNC(0) | GPIO_INPUT));
	
	// DOOR Open [GPIO_H04]
	//*(volatile uint32 *)(DOOR_TRUNK_OPEN_PORT_BASE + 0x30) &= (~0x000F0000);//function for GPIO
	//*(volatile uint32 *)(DOOR_TRUNK_OPEN_PORT_BASE + 0x04) &= (~DOOR_OPEN_PORT_NUM);//DOE => input
	(void)gpio_config(TCC_GPH(4), (GPIO_FUNC(0) | GPIO_INPUT));

	// Trunk Open [GPIO_H05]
	//*(volatile uint32 *)(DOOR_TRUNK_OPEN_PORT_BASE + 0x30) &= (~0x00F00000);//function for GPIO
	//*(volatile uint32 *)(DOOR_TRUNK_OPEN_PORT_BASE + 0x04) &= (~TRUNK_OPEN_PORT_NUM);//DOE => input
	(void)gpio_config(TCC_GPH(5), (GPIO_FUNC(0) | GPIO_INPUT));
}

uint8 IS_ILL_PLUS_DET(void)
{
#if 0
	uint32 port_val = 0;
	port_val = readl(ILL_PLUS_PORT_BASE);
	return (port_val & ILL_PLUS_PORT_NUM) ? 1 : 0;
#else
	int32 is_det;
	is_det = gpio_get(TCC_GPB(26));
	return (is_det) ? 1 : 0;
#endif
}

uint8 IS_RCAM_DET(void)
{
#if 0
	uint32 port_val = 0;
	port_val = readl(RCAM_DET_PORT_BASE);
	return (port_val & RCAM_DET_PORT_NUM) ? 1 : 0;
#else
	int32 is_det;
	is_det = gpio_get(TCC_GPK(3));
	return (is_det) ? 1 : 0;
#endif
	
}

uint8 IS_DOOR_OPEN_DET(void)
{
#if 0
	uint32 port_val = 0;
	port_val = readl(DOOR_TRUNK_OPEN_PORT_BASE);
	return (port_val & DOOR_OPEN_PORT_NUM) ? 1 : 0;
#else
	int32 is_det;
	is_det = gpio_get(TCC_GPH(4));
	return (is_det) ? 1 : 0;
#endif

}

uint8 IS_TRUNK_OPEN_DET(void)
{
#if 0
	uint32 port_val = 0;
	port_val = readl(DOOR_TRUNK_OPEN_PORT_BASE);
	return (port_val & TRUNK_OPEN_PORT_NUM) ? 1 : 0;
#else
	int32 is_det;
	is_det = gpio_get(TCC_GPH(5));
	return (is_det) ? 1 : 0;
#endif
}

void VSDR_ICTC_ILL_EventHandler(int32 duty, int32 period)
{
	ReceiverMainVal.ILLVal = duty;
	#ifdef ICTC_USE_INTERRUPT
	OSAL_SetEvent(VSDReceiverSignalGenFlagID, VSDR_FLAG_ILLUMINATION, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
	#endif
}

void VSDR_ICTC_Speed_EventHandler(int32 duty, int32 period)
{
	ReceiverMainVal.SpeedVal = duty;
	#ifdef ICTC_USE_INTERRUPT
	OSAL_SetEvent(VSDReceiverSignalGenFlagID, VSDR_FLAG_SPEED, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
	#endif
}

static void VehicleSignalDemoReceiverTask(void *p_arg)
{
	uint32 flags;

	int32 err=0;
	int32 ret32s;
	uint16 delay =1;
	uint16 ictc_check_interval = 0;
	uint8 is_det = 0;
	int8 last_ill = -1, last_rcam = -1, last_door_open = -1, last_trunk_open = -1;
	uint32 SpeedPeriodVal, ILLPeriodVal;

	tcc_ipc_register_cb_func(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1, (tcc_ipc_call_back *)VSDDemoReceiverIPCHandler, 0, 0);
	
	while (ConsoleServiceState() == CONSOLE_NO_INIT) // wait console service running
	{
		OSAL_TaskDelay(1);
	}
	OSAL_MemSet(&gConsoleVSDReceiverCommandList,0x00,sizeof(COMMANDLIST));
	ret32s = AddConsoleCommand(&gConsoleVSDReceiverCommandList, VSD_RECEIVER_CMD_NAME, ConsoleVSDReceiverCommandList,"VSD Receiver");

	#if 0
	while (ReceiverMainVal.ChcekReadyForCounterPart == 0) // wait for receiving START Message from sender
	{
		ConsoleWriteBytes("VSDS START\n",11); // notify to sender .... i'm ready too
		OSAL_TaskDelay(1);
	}
	#endif

	SetInputSignalPort();

	//create monitor task
	VSDReceiverMonitorTaskCreate();
	
	#ifdef ICTC_USE_INTERRUPT
	err = OSAL_EventCreate((uint32 *)&VSDReceiverSignalGenFlagID, (const uint8 *)"VSDR Flag", 0, 0);
	#endif
	if ( err == OSAL_ERR_NONE)
	{
		while (1) {
			#ifdef ICTC_USE_INTERRUPT
			flags = OSAL_GetEvent(VSDReceiverSignalGenFlagID, 0x0000FFFF, 1, 
							(OSAL_EVENT_OPT_SET_ANY|OSAL_EVENT_OPT_CONSUME|OSAL_API_OPT_BLOCKING), &err, 0);
			if ( err == OSAL_ERR_NONE)
			{
				if((flags)&VSDR_FLAG_SPEED)
				{
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_ACCELATOR_CMD2, (uint8 *)&ReceiverMainVal.SpeedVal ,2);
				}

				if((flags)&VSDR_FLAG_ILLUMINATION)
				{
					tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_ILLUMINATION_CMD2, (uint8 *)&ReceiverMainVal.ILLVal ,2);
				}
			}
			#else
			if ( ictc_check_interval >= TCTC_CHECK_INTERVAL_ms)
			{
				int32 lHALRet, readVal, illreadval;
				// read period
				lHALRet = HAL_Ioctl(IllICTCHalHandle, HAL_IO_ILL_CAPTURE_GET_PREIOD, &illreadval, 0,0,0);// ILL
				if (lHALRet == HAL_OK)
				{
					#if 0
					uint16 TestIllVal;
					uint8 data[2];
					TestIllVal = ILLSearchTable(ReceiverMainVal.ILLVal, illreadval);
					if ( TestIllVal != ReceiverMainVal.ILLVal)
					{
						ReceiverMainVal.ILLVal = TestIllVal;
						data[0] = ReceiverMainVal.ILLVal&0xff;
						tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_ILLUMINATION_CMD2, data ,1);
					}
					#else
					if (lHALRet == HAL_OK)
					{
						if (ILLPeriodVal != (illreadval&0xFE00))
						{
							ILLPeriodVal =(illreadval&0xFE00);
							if ( ILLPeriodVal >= (ill_period_table[0]&0xFE00))
								ReceiverMainVal.ILLVal  = 51;
							else if ( ILLPeriodVal == (ill_period_table[1]&0xFE00))
								ReceiverMainVal.ILLVal  = 102;
							else if ( ILLPeriodVal == (ill_period_table[2]&0xFE00))
								ReceiverMainVal.ILLVal  = 153;
							else if ( ILLPeriodVal == (ill_period_table[3]&0xFE00))
								ReceiverMainVal.ILLVal  = 204;
							else if ( ILLPeriodVal <= (ill_period_table[4]&0xFE00))
								ReceiverMainVal.ILLVal  = 255;
							
							tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_ILLUMINATION_CMD2, (uint8 *)&ReceiverMainVal.ILLVal ,1);
						}	
					}
					#endif
				}
				lHALRet = HAL_Ioctl(SpeedICTCHalHandle, HAL_IO_SPEED_CAPTURE_GET_PREIOD, &readVal, 0,0,0);// SPEED
				if (lHALRet == HAL_OK)
				{
					#if 1
					uint16 TestSpeedVal;
					uint8 data[2];
					TestSpeedVal = SpeedSearchTable(ReceiverMainVal.SpeedVal, readVal);
					if ( TestSpeedVal != ReceiverMainVal.SpeedVal)
					{
						ReceiverMainVal.SpeedVal = TestSpeedVal;
						data[0] = (ReceiverMainVal.SpeedVal>>8)&0xff;
						data[1] = ReceiverMainVal.SpeedVal&0xff;
						tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_ACCELATOR_CMD2, data ,2);
					}
					#else
					if (SpeedPeriodVal != (readVal&0xFFF0))
					{
						uint8 data[2];
						SpeedPeriodVal =(readVal&0xFFF0);
						if ( SpeedPeriodVal > VSDR_SPEED_ZERO_PERIOD)
							SpeedPeriodVal = VSDR_SPEED_ZERO_PERIOD&0xFFF0;
						else if ( SpeedPeriodVal < VSDR_SPEED_300_PERIOD)
							SpeedPeriodVal = VSDR_SPEED_300_PERIOD&0xFFF0;
						#if 0
						ReceiverMainVal.SpeedVal  = (VSDR_SPEED_ZERO_PERIOD - SpeedPeriodVal)/VSDR_SPEED_ONE_STEP;
						#else
						ReceiverMainVal.SpeedVal = SearchTable(ReceiverMainVal.SpeedVal, readVal);
						#endif
						data[0] = (ReceiverMainVal.SpeedVal>>8)&0xff;
						data[1] = ReceiverMainVal.SpeedVal&0xff;
						tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_ACCELATOR_CMD2, data ,2);
					}
					#endif
					#ifdef INPUT_CAL
					if ( cal_capture_start==1)
					{
						if ( cal_captured == 10)
						{
							cal_captured = 0;
							table[cal_capture_index] = readVal;
						}
						else
						{
							cal_captured++;
						}
					}
					#endif
				}
				ictc_check_interval = TCTC_CHECK_INTERVAL_ms;
			}
			else
			{
				ictc_check_interval++;
			}
			#endif

			#if 0 //move to ext_isr()
			is_det = IS_ILL_PLUS_DET();
			if ( last_ill != is_det)
			{
				last_ill = is_det;
				if (is_det == BSP_TRUE)
				{
					#if (SERVICE_CONSOLE_EN == BSP_ENABLED)
					//ConsoleWriteBytes("ILL+ ON DET\r\n",13);
					#endif
				}
				else
				{
					#if (SERVICE_CONSOLE_EN == BSP_ENABLED)
					//ConsoleWriteBytes("ILL+ OFF DET\r\n",14);
					#endif
				}
			}

			is_det = IS_RCAM_DET();
			if ( last_rcam != is_det)
			{
				last_rcam = is_det;
				if (is_det == BSP_TRUE)
				{
					#if (SERVICE_CONSOLE_EN == BSP_ENABLED)
					//ConsoleWriteBytes("REAR CAM ON\r\n",13);
					#endif
					//tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_RESERVE_DET_CMD2, &is_det ,1);

				}
				else
				{
					#if (SERVICE_CONSOLE_EN == BSP_ENABLED)
					//ConsoleWriteBytes("REAR CAM OFF\r\n",14);
					#endif
					//tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_RESERVE_DET_CMD2, &is_det ,1);
				}
			}
			
			is_det = IS_DOOR_OPEN_DET();
			if ( last_door_open != is_det)
			{
				last_door_open = is_det;
				if (is_det == BSP_TRUE)
				{
					#if (SERVICE_CONSOLE_EN == BSP_ENABLED)
					//ConsoleWriteBytes("DOOR OPEN DET\r\n",15);
					#endif
				}
				else
				{
					#if (SERVICE_CONSOLE_EN == BSP_ENABLED)
					//ConsoleWriteBytes("DOOR CLOSE DET\r\n",16);
					#endif
				}
			}
			
			is_det = IS_TRUNK_OPEN_DET();
			if ( last_trunk_open != is_det)
			{
				last_trunk_open = is_det;
				if (is_det == BSP_TRUE)
				{
					#if (SERVICE_CONSOLE_EN == BSP_ENABLED)
					//ConsoleWriteBytes("TRUNK OPEN DET\r\n",16);
					#endif
				}
				else
				{
					#if (SERVICE_CONSOLE_EN == BSP_ENABLED)
					//ConsoleWriteBytes("TRUNK CLOSE DET\r\n",17);
					#endif
				}
			}
			#endif
			
			OSAL_TaskDelay(delay);
		}
	}
}

typedef enum
{
	TS_NOTI_MC_OK = 0,
	TS_NOTI_RCAM_OK,
	TS_NOTI_TSOUND_OK,
	TS_NOTI_DEMOAPP_OK,
	TS_NOTI_DEMOAPP_MAX	
}TS_NOTI_STATE;

static void VSDReceiverMonitorTask(void *p_arg)
{
	int32 state, ts_noti_state = TS_NOTI_MC_OK;
	int32 alive_cnt = 0;
	uint8 TimestampASCII[6]; // "xxxxx\n"
	int8 ConsoleString[13]; // "VSDR 2 xxxxx\n"
	uint32 time;

	while(1)
	{
		if ( alive_cnt == 0)
			ConsoleWriteBytes("VSDS ALIVE\n",11); // notify to sender .... i'm alive
		alive_cnt++;
		if (alive_cnt > 1000)
			alive_cnt = 0;

		switch ( ts_noti_state)
		{
			case TS_NOTI_MC_OK:
				// console send
				OSAL_TaskDelay(500);
				time = AppGetBootTimeStamp(DRAM_INIT_DONE_S);
				if ( time > 0)
				{
					time = AppGetBootTimeStamp(MCU_BOOT_DONE_S);
					OSAL_MemSet(TimestampASCII, 0x00, 5);
					vsd_itoa(time, TimestampASCII);
					OSAL_StrCopy((int8 *)&ConsoleString[0], (const int8 *)"VSDS 1 \0"); //compile warning
					OSAL_MemCopy(&ConsoleString[7], TimestampASCII, 4);
					if ( time < 100)
					{
						ConsoleString[9] = '\n';
						ConsoleWriteBytes(ConsoleString,10);
					}
					else if ( time < 1000) 
					{
						ConsoleString[10] = '\n';
						ConsoleWriteBytes(ConsoleString,11);
					}
					else
					{
						ConsoleString[11] = '\n';
						ConsoleWriteBytes(ConsoleString,12);
					}
					ts_noti_state = TS_NOTI_TSOUND_OK;
				}
				break;
			case TS_NOTI_TSOUND_OK:
				// console send
				time = AppGetBootTimeStamp(DRAM_INIT_DONE_S);
				if ( time > 0)
				{
					OSAL_MemSet(TimestampASCII, 0x00, 5);
					vsd_itoa(time, TimestampASCII);
					OSAL_StrCopy((int8 *)&ConsoleString[0], (const int8 *)"VSDS 2 \0");//compile warning
					OSAL_MemCopy(&ConsoleString[7], TimestampASCII, 4);
					if ( time < 100)
					{
						ConsoleString[9] = '\n';
						ConsoleWriteBytes(ConsoleString,10);
					}
					else if ( time < 1000) 
					{
						ConsoleString[10] = '\n';
						ConsoleWriteBytes(ConsoleString,11);
					}
					else
					{
						ConsoleString[11] = '\n';
						ConsoleWriteBytes(ConsoleString,12);
					}
					ts_noti_state = TS_NOTI_RCAM_OK;
				}
				break;
			case TS_NOTI_RCAM_OK:
				// console send
				time = AppGetBootTimeStamp(EARLYCAM_INIT_DONE_S);
				if ( time > 0)
				{
					OSAL_MemSet(TimestampASCII, 0x00, 5);
					vsd_itoa(time, TimestampASCII);
					OSAL_StrCopy((int8 *)&ConsoleString[0], (const int8 *)"VSDS 3 \0");//compile warning
					OSAL_MemCopy(&ConsoleString[7], TimestampASCII, 4);
					if ( time < 100)
					{
						ConsoleString[9] = '\n';
						ConsoleWriteBytes(ConsoleString,10);
					}
					else if ( time < 1000) 
					{
						ConsoleString[10] = '\n';
						ConsoleWriteBytes(ConsoleString,11);
					}
					else
					{
						ConsoleString[11] = '\n';
						ConsoleWriteBytes(ConsoleString,12);
					}
					ts_noti_state = TS_NOTI_DEMOAPP_OK;
				}
				break;
			case TS_NOTI_DEMOAPP_OK:
				// console send
				time = AppGetBootTimeStamp(DEMO_APP_LAUNCH_S);
				if ( time > 0)
				{
					OSAL_MemSet(TimestampASCII, 0x00, 5);
					vsd_itoa(time, TimestampASCII);
					OSAL_StrCopy((int8 *)&ConsoleString[0], (const int8 *)"VSDS 4 \0");
					OSAL_MemCopy(&ConsoleString[7], TimestampASCII, 5);
					if ( time < 100)
					{
						ConsoleString[9] = '\n';
						ConsoleWriteBytes(ConsoleString,10);
					}
					else if ( time < 1000) 
					{
						ConsoleString[10] = '\n';
						ConsoleWriteBytes(ConsoleString,11);
					}
					else if ( time < 10000)
					{
						ConsoleString[11] = '\n';
						ConsoleWriteBytes(ConsoleString,12);
					}
					else
					{
						ConsoleString[12] = '\n';
						ConsoleWriteBytes(ConsoleString,13);
					}
					ts_noti_state = TS_NOTI_DEMOAPP_MAX;
				}
				break;
			default:
				break;
		}

		OSAL_TaskDelay(1);
	}
}

static void VSDReceiverMonitorTaskCreate(void)
{

	//int32 err; // CS : unused
	(void)OSAL_TaskCreate(&VSDReceiverMonitorTaskID, (const uint8 *)"VSDR MOR", 
						(OSAL_TASK_PTR )VSDReceiverMonitorTask,
						(const void *)&VSDReceiverMonitorTaskStk[0], APP_TASK_NORMAL_STK_SIZE, VSDR_MONITOR_TASK_PRIORITY, 0);
	//if ( err != OSAL_ERR_NONE)//CS : Empty if Statement 
	//{
	//	; //todo something for error
	//}
}
#elif defined( VSD_SENDER)
static VSD_MAIN_Type SenderMainVal;
static uint32 timestamp_val;
static HAL_HANDLE IllPwmHalHandle;
static HAL_HANDLE SpeedPwmHalHandle;
static HAL_HANDLE SpeedPwmHalHandle;
static COMMANDLIST gConsoleVSDSenderCommandList;
static uint32 VSDSignalGenFlagID;
static uint32 prevCounterPartStatus = 0;

#define VSD_SENDER_CMD_NAME "VSDS"

#define VSDS_FLAG_POWER_ACC 				0x0001 // 0
#define VSDS_FLAG_SPEED			 			0x0002 // 1
#define VSDS_FLAG_ILLUMINATION 				0x0004 // 2
#define VSDS_FLAG_REVERSE_DET				0x0008 // 3
#define VSDS_FLAG_CLIMATE_AUTO 				0x0010 // 4
#define VSDS_FLAG_CLIMATE_TEMPERATURE		0x0020 // 5
#define VSDS_FLAG_CLIMATE_ONOFF				0x0040 // 6
#define VSDS_FLAG_CLIMATE_AC				0x0080 // 7
#define VSDS_FLAG_CLIMATE_WIND_MODE		0x0100 // 8
#define VSDS_FLAG_CLIMATE_AIR_INOUT			0x0200 // 9
#define VSDS_FLAG_CLIMATE_FRONT_HOTLINE	0x0400 //10
#define VSDS_FLAG_CLIMATE_REAR_HOTLINE		0x0800 //11
#define VSDS_FIAG_BIT_NUM	16

#define VSDS_RECEIVER_ACC_OFF_STATE 1
#define VSDS_RECEIVER_ACC_ON_STATE  2
typedef enum
{
	FLAG_NUM_POWER_ACC = 0,
	FLAG_NUM_SPEED,
	FLAG_NUM_ILLUMINATION,
	FLAG_NUM_REVERSE_DET,
	FLAG_NUM_CLIMATE_AUTO,
	FLAG_NUM_CLIMATE_TEMPERATURE,
	FLAG_NUM_CLIMATE_ONOFF,
	FLAG_NUM_CLIMATE_AC,
	FLAG_NUM_CLIMATE_WIND_MODE,
	FLAG_NUM_CLIMATE_AIR_INOUT,
	FLAG_NUM_CLIMATE_FRONT_HOTLINE,
	FLAG_NUM_CLIMATE_REAR_HOTLINE,
} FLAG_NUM;

void SET_ILL_PLUS(uint8 onoff)
{
#if 0
	uint32 port_val = 0;
	port_val = readl(ILL_PLUS_PORT_BASE);
	if (onoff)
	{
		port_val |= ILL_PLUS_PORT_NUM;
	}
	else
	{
		port_val &= ~ILL_PLUS_PORT_NUM;
	}
	writel(port_val,ILL_PLUS_PORT_BASE);
#else
	gpio_set(TCC_GPB(26), onoff);
#endif
}

void SET_ACC_DET(uint8 onoff)
{
#if 0
	uint32 port_val = 0;

	port_val = readl(GPIOK_PORT_BASE + 0x40);
	if (onoff)
	{
		port_val |= ACC_PORT_NUM1;
	}
	else
	{
		port_val &= ~ACC_PORT_NUM1;
	}

	writel(port_val, (GPIOK_PORT_BASE + 0x40));
#else
	gpio_set(TCC_GPK(1), onoff);
#endif
}


void SET_RCAM_DET(uint8 det)
{
#if 0
	uint32 port_val = 0;
	port_val = readl(RCAM_DET_PORT_BASE);
	if (det)
	{
		port_val |= RCAM_DET_PORT_NUM;
	}
	else
	{
		port_val &= ~RCAM_DET_PORT_NUM;
	}
	writel(port_val, RCAM_DET_PORT_BASE);
#else
	gpio_set(TCC_GPK(3), det);
#endif
}

static void SetOutputSignalPort(void)
{
	int32 lHALRet;
	int32 duty_ns, period_ns;
	int32 i;
	// ILL+ [GPIO_FUNA_B26/GPIO_FUNB_F22]
	//*(volatile uint32 *)(ILL_PLUS_PORT_BASE + 0x38) &= (~0x0F000000);//function for GPIO
	//*(volatile uint32 *)(ILL_PLUS_PORT_BASE + 0x04) |= (ILL_PLUS_PORT_NUM);//DOE
	(void)gpio_config(TCC_GPB(26), (GPIO_FUNC(0) | GPIO_OUTPUT));

	SET_ILL_PLUS(1);
	
	// PDM conf
	IllPwmHalHandle = HAL_Open(HAL_PWM_OUT_ILL, 0);// ILL- PWM [GPIO_FUNA_B27/GPIO_FUNB_F23] 
	SenderMainVal.ILLVal = 255;// 100%
	period_ns = (ILL_PWM_START_PERIOD_ns - ((SenderMainVal.ILLVal*100)/255)*ILL_PWM_PERIOD_dif);
	duty_ns = period_ns/2;								
	HAL_Ioctl(IllPwmHalHandle, HAL_IO_ILLPWM_SET_CONFIG, (void *)&duty_ns, (void *)&period_ns, 0,0 );
	
	// PDM conf
	SpeedPwmHalHandle = HAL_Open(HAL_PWM_OUT_SPEED, 0);// SPEED PWM [GPIO_H06]
	
	// RCAM DET [GPIO_K03]
	//*(volatile uint32 *)(RCAM_DET_PORT_BASE + 0x30) &= (~0x0000F000);//function for GPIO
	//*(volatile uint32 *)(RCAM_DET_PORT_BASE + 0x04) |= (RCAM_DET_PORT_NUM);//DOE
	(void)gpio_config(TCC_GPK(3), (GPIO_FUNC(0) | GPIO_OUTPUT));
	// DOOR Open [GPIO_H04]
	//*(volatile uint32 *)(DOOR_TRUNK_OPEN_PORT_BASE + 0x30) &= (~0x000F0000);//function for GPIO
	//*(volatile uint32 *)(DOOR_TRUNK_OPEN_PORT_BASE + 0x04) |= (DOOR_OPEN_PORT_NUM);//DOE
	(void)gpio_config(TCC_GPH(4), (GPIO_FUNC(0) | GPIO_OUTPUT));
	
	// Trunk Open [GPIO_H05]
	//*(volatile uint32 *)(DOOR_TRUNK_OPEN_PORT_BASE + 0x30) &= (~0x00F00000);//function for GPIO
	//*(volatile uint32 *)(DOOR_TRUNK_OPEN_PORT_BASE + 0x04) |= (TRUNK_OPEN_PORT_NUM);//DOE
	(void)gpio_config(TCC_GPH(5), (GPIO_FUNC(0) | GPIO_OUTPUT));
	
	// ACC Port conf.
	*(volatile uint32 *)(ACC_PORT_BASE + 0x08) |= (ACC_PORT_NUM1 | ACC_PORT_NUM0); // func for GPIOK[1:0]
	*(volatile uint32 *)(GPIOK_PORT_BASE + 0x70) &= 0xFFFFFF00; // func for GPIOK[1:0]
	*(volatile uint32 *)(GPIOK_PORT_BASE + 0x44) |= 0x03;  // output-mode for GPIOK[1:0]
	*(volatile uint32 *)(GPIOK_PORT_BASE + 0x40) |= 0x03;  // high-state for GPIOK[1:0]
}

static void ConsoleVSDSenderCommandList(uint8 argc, void *argv[])
{
	COMMANDLIST *pCommand;//=pCommandListHead->pNext;
	int32 duty_ns, period_ns;
	uint8 tempCmd[5];
	if (OSAL_StrCmp(argv[0],VSD_SENDER_CMD_NAME)==0)
	{
		if ( (argc == 2) && (argv[1] != 0))
		{
		 	if(OSAL_StrCmp(argv[1],"ALIVE")==0)
		 	{
		 		if ( prevCounterPartStatus == VSDS_RECEIVER_ACC_OFF_STATE && SenderMainVal.ChcekReadyForCounterPart == VSDS_RECEIVER_ACC_ON_STATE)
		 		{
		 			prevCounterPartStatus = VSDS_RECEIVER_ACC_ON_STATE;
					// generate default illumation pulse with pwm
					SenderMainVal.ILLVal = 153;
					period_ns = (ILL_PWM_START_PERIOD_ns - ((SenderMainVal.ILLVal*100)/255)*ILL_PWM_PERIOD_dif);
					duty_ns = period_ns/2;								
					HAL_Ioctl(IllPwmHalHandle, HAL_IO_ILLPWM_SET_CONFIG, (void *)&duty_ns, (void *)&period_ns, 0,0 );				
				}
			}
		}
		else if ( (argc == 3) && (argv[1] != 0) && (argv[2] != 0))
		{
			if(OSAL_StrCmp(argv[1],"1")==0)
			{
				uint32 temp;
				int8 ascii_timestamp[5];
				OSAL_MemCopy(&ascii_timestamp, argv[2], 4);
				ascii_timestamp[4]= '\0';
				temp = vsd_atoi(ascii_timestamp);
				
				tempCmd[0] = DEMO_TIMESTAMP_MCU_BOOT_END_DATA0;
				tempCmd[4] = (temp&0xFF);
				tempCmd[3] = ((temp>>8)&0xFF);
				tempCmd[2] = ((temp>>16)&0xFF);
				tempCmd[1] = ((temp>>24)&0xFF);
				tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_TIMESTAMP_CMD2, tempCmd ,5);
			}
			else if(OSAL_StrCmp(argv[1],"2")==0)
			{
				uint32 temp;
				int8 ascii_timestamp[5];
				OSAL_MemCopy(&ascii_timestamp, argv[2], 4);
				ascii_timestamp[4]= '\0';
				temp = vsd_atoi(ascii_timestamp);
				
				tempCmd[0] = DEMO_TIMESTAMP_XXX1_END_DATA0;
				tempCmd[4] = (temp&0xFF);
				tempCmd[3] = ((temp>>8)&0xFF);
				tempCmd[2] = ((temp>>16)&0xFF);
				tempCmd[1] = ((temp>>24)&0xFF);
				tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_TIMESTAMP_CMD2, tempCmd ,5);
			}
			else if (OSAL_StrCmp(argv[1],"3")==0)
			{
				uint32 temp;
				int8 ascii_timestamp[5];
				OSAL_MemCopy(&ascii_timestamp, argv[2], 4);
				ascii_timestamp[4]= '\0';
				temp = vsd_atoi(ascii_timestamp);
				
				tempCmd[0] = DEMO_TIMESTAMP_XXX2_END_DATA0;
				tempCmd[4] = (temp&0xFF);
				tempCmd[3] = ((temp>>8)&0xFF);
				tempCmd[2] = ((temp>>16)&0xFF);
				tempCmd[1] = ((temp>>24)&0xFF);
				tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_TIMESTAMP_CMD2, tempCmd ,5);
			}
			else if (OSAL_StrCmp(argv[1],"4")==0)
			{
				uint32 temp;
				int8 digt_num;
				int8 ascii_timestamp[10];
				digt_num = OSAL_StrLen((uint8 *)argv[2]);
				OSAL_MemCopy(&ascii_timestamp, argv[2], digt_num+1);
				ascii_timestamp[digt_num]= '\0';
				temp = vsd_atoi(ascii_timestamp);
				
				tempCmd[0] = DEMO_TIMESTAMP_MAINAP_BOOT_END_DATA0;
				tempCmd[4] = (temp&0xFF);
				tempCmd[3] = ((temp>>8)&0xFF);
				tempCmd[2] = ((temp>>16)&0xFF);
				tempCmd[1] = ((temp>>24)&0xFF);
				tcc_ipc_send_packet(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1,DEMO_TIMESTAMP_CMD2, tempCmd ,5);
			}
		}

	}
}

static void VSDDemoSenderIPCHandler(uint16 cmd2, uint8 *data, uint16 length)
{
	if ( (data != 0) && (length != 0))
	{
		switch(cmd2)
		{
			case DEMO_POWER_CMD2:// 		0x10
				SenderMainVal.ACCFlag = *data;
				(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_POWER_ACC, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
				break;
			case DEMO_ACCELATOR_CMD2:// 	0x11
				SenderMainVal.SpeedVal = ((*(data))<<8);
				SenderMainVal.SpeedVal |= *(data+1);
				(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_SPEED, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
				break;
			case DEMO_ILLUMINATION_CMD2:// 	0x12
				SenderMainVal.ILLVal = *data;
				(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_ILLUMINATION, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
				break;
			case DEMO_RESERVE_DET_CMD2://	0x13
				SenderMainVal.ReverseDet = *data;
				(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_REVERSE_DET, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
				break;
			case DEMO_CLIMATE_CMD2:// 		0x14
				{
					switch (*data)
					{
						case DEMO_CLIMATE_AUTO_DATA0:// 0x1 : auto
							SenderMainVal.ClimateAutoSel = 1;
							(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_CLIMATE_AUTO, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
							break;
						case DEMO_CLIMATE_TEMPERATURE_DATA0:// 0x2 : 
							SenderMainVal.ClimateTemperatureVal = ((*(data+1))<<8);
							SenderMainVal.ClimateTemperatureVal |= *(data+2);
							(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_CLIMATE_TEMPERATURE, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
							break;
						case DEMO_CLIMATE_ONOFF_DATA0: // 0x3 : On/Off
							SenderMainVal.ClimateOnAndOffFlag = *(data+1);
							(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_CLIMATE_ONOFF, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
							break;
						case DEMO_CLIMATE_AC_DATA0: // 0x4 : A/C
							SenderMainVal.ClimateACFlag = *(data+1);
							(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_CLIMATE_AC, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
							break;
						case DEMO_CLIMATE_WIND_MODE_DATA0:// 0x5 : 
							SenderMainVal.ClimateWindPathMode = *(data+1);
							(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_CLIMATE_WIND_MODE, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
							break;
						case DEMO_CLIMATE_AIR_INOUT_DATA0:// 0x6 :
							SenderMainVal.ClimateAirInterOuterMode = *(data+1);
							(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_CLIMATE_AIR_INOUT, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
							break;
						case DEMO_CLIMATE_FRONT_HEATLINE_DATA0:// 0x7 :
							SenderMainVal.ClimateFrontHeatLine = *(data+1);
							(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_CLIMATE_FRONT_HOTLINE, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
							break;
						case DEMO_CLIMATE_REAR_HEATLINE_DATA0: //0x8 :
							SenderMainVal.ClimateRearHeatLine = *(data+1);
							(void)OSAL_SetEvent(VSDSignalGenFlagID, VSDS_FLAG_CLIMATE_REAR_HOTLINE, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
							break;
						default:
							break;
					}
				}
				break;
			default:
				break;
		}
	}
}

void VSDDemoSenderIPCSim(void)
{
	int32 cmd2 = 0;
	int8 data[4];
	#if 0
	switch(cmd2)
	{
		case DEMO_POWER_CMD2:// 		0x10
			data[0] = 1;
			VSDDemoSenderIPCHandler(cmd2, data, 1);
			break;
		case DEMO_ACCELATOR_CMD2:// 	0x11
			data[0] = 1;
			data[1] = 1;
			VSDDemoSenderIPCHandler(cmd2, data, 2);
			//OSAL_MemCopy(&SenderMainVal.SpeedVal, data, 2);
			break;
		case DEMO_ILLUMINATION_CMD2:// 	0x12
			data[0] = 1;
			data[1] = 1;
			VSDDemoSenderIPCHandler(cmd2, data, 2);
			//OSAL_MemCopy(&SenderMainVal.ILLVal, data, 2);
			break;
		case DEMO_RESERVE_DET_CMD2://	0x13
			data[0] = 1;
			VSDDemoSenderIPCHandler(cmd2, data, 1);
			//OSAL_MemCopy(&SenderMainVal.ReverseDet, data, 1);
			break;
		case DEMO_CLIMATE_CMD2:// 		0x14
			{
				int32 climate_data = 0;
				switch (climate_data)
				{
					case DEMO_CLIMATE_AUTO_DATA0:// 0x1 : auto
						data[0] = DEMO_CLIMATE_AUTO_DATA0;
						data[1] = 0;
						VSDDemoSenderIPCHandler(cmd2, data, 1);
						//SenderMainVal.ClimateAutoSel = 1;
						break;
					case DEMO_CLIMATE_TEMPERATURE_DATA0:// 0x2 : 
						data[0] = DEMO_CLIMATE_TEMPERATURE_DATA0;
						data[1] = 1;
						data[2] = 8;
						VSDDemoSenderIPCHandler(cmd2, data, 3);
						//OSAL_MemCopy(&SenderMainVal.ClimateTemperatureVal, (void*)(data+1), 2);
						break;
					case DEMO_CLIMATE_ONOFF_DATA0: // 0x3 : On/Off
						data[0] = DEMO_CLIMATE_ONOFF_DATA0;
						data[1] = 1; // on off
						VSDDemoSenderIPCHandler(cmd2, data, 2);
						//OSAL_MemCopy(&SenderMainVal.ClimateOnAndOffFlag, (void*)(data+1), 1);
						break;
					case DEMO_CLIMATE_AC_DATA0: // 0x4 : A/C
						data[0] = DEMO_CLIMATE_AC_DATA0;
						data[1] = 1; // flag
						VSDDemoSenderIPCHandler(cmd2, data, 2);

						//OSAL_MemCopy(&SenderMainVal.ClimateACFlag, (void*)(data+1), 1);
						break;
					case DEMO_CLIMATE_WIND_MODE_DATA0:// 0x5 : 
						data[0] = DEMO_CLIMATE_WIND_MODE_DATA0;
						data[1] = 1; //mode val 1,2,3
						VSDDemoSenderIPCHandler(cmd2, data, 2);

						//OSAL_MemCopy(&SenderMainVal.ClimateWindPathMode, (void*)(data+1), 1);
						break;
					case DEMO_CLIMATE_AIR_INOUT_DATA0:// 0x6 :
						data[0] = DEMO_CLIMATE_AIR_INOUT_DATA0;
						data[1] = 1; //mode val 1,2,3
						VSDDemoSenderIPCHandler(cmd2, data, 2);

						//OSAL_MemCopy(&SenderMainVal.ClimateAirInterOuterMode, (void*)(data+1), 1);
						break;
					case DEMO_CLIMATE_FRONT_HEATLINE_DATA0:// 0x7 :
						data[0] = DEMO_CLIMATE_FRONT_HEATLINE_DATA0;
						data[1] = 0;
						VSDDemoSenderIPCHandler(cmd2, data, 1);

						//SenderMainVal.ClimateFrontHeatLine = 1;
						break;
					case DEMO_CLIMATE_REAR_HEATLINE_DATA0: //0x8 :
						data[0] = DEMO_CLIMATE_REAR_HEATLINE_DATA0;
						data[1] = 0;
						VSDDemoSenderIPCHandler(cmd2, data, 1);
						//SenderMainVal.ClimateRearHeatLine = 1;
						break;
					default:
						break;
				}
			}
			break;
		default:
			break;
	}	
	#else
	static int32 illstep = 0;
	static int32 speedsetp = 0;
	uint16 vlaue = 0;
	data[0] = 1;
	data[1] = 1;
	if( illstep > 20)
		illstep = 0;
	illstep ++;
	vlaue = illstep;
	VSDDemoSenderIPCHandler(DEMO_ILLUMINATION_CMD2, (uint8 *)&vlaue, 2);

	if( speedsetp > 300)
		speedsetp = 0;
	speedsetp ++;
	vlaue = speedsetp;
	VSDDemoSenderIPCHandler(DEMO_ACCELATOR_CMD2, (uint8 *)&vlaue, 2);

	OSAL_TaskDelay(1000);

	#endif
}

static void VehicleSignalDemoSenderTask(void *p_arg)
{
	int32 err;
	uint32 flags;
	int32 ret32s, i;
	uint16 delay =5;
	uint8 bitset;
	uint32 duty_ns, period_ns;

	// init variable
	SenderMainVal.ACCFlag = 0;
	
	tcc_ipc_register_cb_func(IPC_SVC_CH_MAIN, DEMO_SIGNAL_CMD1, (tcc_ipc_call_back *)VSDDemoSenderIPCHandler, 0, 0);
	while (ConsoleServiceState() == CONSOLE_NO_INIT) // wait console service running
	{
		OSAL_TaskDelay(1);
	}
	OSAL_MemSet(&gConsoleVSDSenderCommandList,0x00,sizeof(COMMANDLIST));
	ret32s = AddConsoleCommand(&gConsoleVSDSenderCommandList, VSD_SENDER_CMD_NAME, ConsoleVSDSenderCommandList,"VSD Sender");

	SetOutputSignalPort();

	// making demo receiver starting from acc off status
	SET_ACC_DET(SenderMainVal.ACCFlag);

	err = OSAL_EventCreate((uint32 *)&VSDSignalGenFlagID, (const uint8 *)"VSD Flag", 0, 0);
	if ( err == OSAL_ERR_NONE)
	{
		#if 0
		while (SenderMainVal.ChcekReadyForCounterPart == 0) // wait for receiving START Message from sender
		{
			ConsoleWriteBytes("VSDR START\n",11); // notify to receiver .... i'm ready
			OSAL_TaskDelay(500);
		}
		ConsoleWriteBytes("VSDR START\n",11); // notify to receiver .... i'm ready
		#endif
		
		while (1) 
		{
			flags = OSAL_GetEvent(VSDSignalGenFlagID, 0x0000FFFF, 0, 
				(OSAL_EVENT_OPT_SET_ANY|OSAL_EVENT_OPT_CONSUME|OSAL_EVENT_OPT_NON_BLOCKING), &err, 0);			
			if ( err == OSAL_ERR_NONE)
			{
				for ( i=0; i <VSDS_FIAG_BIT_NUM; i++)
				{
					bitset = ((flags>>i)&0x00000001);
					if ( bitset ==1)
					{
						switch (i)
						{
							case FLAG_NUM_POWER_ACC:
								// control ACC port
								SET_ACC_DET(SenderMainVal.ACCFlag);
								prevCounterPartStatus = SenderMainVal.ChcekReadyForCounterPart;
								if ( SenderMainVal.ACCFlag == 0)
								{
									SenderMainVal.ChcekReadyForCounterPart = VSDS_RECEIVER_ACC_OFF_STATE;
								}
								else
								{
									SenderMainVal.ChcekReadyForCounterPart = VSDS_RECEIVER_ACC_ON_STATE;
								}
								break;
							case FLAG_NUM_SPEED:
								// generate speed pulse with pw
								period_ns = (SPEED_PWM_START_PERIOD_ns - SenderMainVal.SpeedVal*SPEED_PWM_PERIOD_dif);
								duty_ns = period_ns/2;
								HAL_Ioctl(SpeedPwmHalHandle, HAL_IO_SPEEDPWM_SET_CONFIG, (void *)&duty_ns, (void *)&period_ns, 0,0 );
								break;
							case FLAG_NUM_ILLUMINATION:
								// generate illumation pulse with pwm
								period_ns = (ILL_PWM_START_PERIOD_ns - ((SenderMainVal.ILLVal*100)/255)*ILL_PWM_PERIOD_dif);
								duty_ns = period_ns/2;								
								HAL_Ioctl(IllPwmHalHandle, HAL_IO_ILLPWM_SET_CONFIG, (void *)&duty_ns, (void *)&period_ns, 0,0 );				
								break;
							case FLAG_NUM_REVERSE_DET:
								// console send
								if (SenderMainVal.ReverseDet == 0)
								{
									// control R-CAM port
									SET_RCAM_DET(0);
									ConsoleWriteBytes("VSDR 0 0\n",9);
								}
								else if (SenderMainVal.ReverseDet == 1)
								{
									SET_RCAM_DET(1);
									ConsoleWriteBytes("VSDR 0 1\n",9);
								}
								else if (SenderMainVal.ReverseDet == 2)
								{
									SET_RCAM_DET(0);
									ConsoleWriteBytes("VSDR 0 2\n",9);
								}
								else if (SenderMainVal.ReverseDet == 3)
								{
									SET_RCAM_DET(1);
									ConsoleWriteBytes("VSDR 0 3\n",9);
								}

								break;
							case FLAG_NUM_CLIMATE_AUTO:
								// console send
								ConsoleWriteBytes("VSDR 1\n",7);
								#if 0
								ConsoleWriteBytes("VSDR 9 9\n",9);
								{
									int32 i;
									#if 1
									for ( i= 0; i <= 300; i++)
									{
										// generate speed pulse with pw
										period_ns = (SPEED_PWM_START_PERIOD_ns - i*SPEED_PWM_PERIOD_dif);
										duty_ns = period_ns/2;
										HAL_Ioctl(SpeedPwmHalHandle, HAL_IO_SPEEDPWM_SET_CONFIG, (void *)&duty_ns, (void *)&period_ns, 0,0 );
										OSAL_TaskDelay(500);
										ConsoleWriteBytes("VSDR 9 8\n",9);
									}
									#endif
									#if 0
									for ( i= 0; i <= 99; i++)
									{
										// generate ill pulse with pw
										period_ns = (ILL_PWM_START_PERIOD_ns - ((i*256)/100)*ILL_PWM_PERIOD_dif);
										duty_ns = period_ns/2;
										HAL_Ioctl(IllPwmHalHandle, HAL_IO_ILLPWM_SET_CONFIG, (void *)&duty_ns, (void *)&period_ns, 0,0 );
										OSAL_TaskDelay(500);
										ConsoleWriteBytes("VSDR 9 8\n",9);
									}
									#endif
								}
								#endif
								
								break;
							case FLAG_NUM_CLIMATE_TEMPERATURE:
								{
									// console send
									int8 temperatureASCII[4]; // "xxx\n"
									uint8 ConsoleString[11]; // "VSDR 2 xxx\n"
									if (SenderMainVal.ClimateTemperatureVal == 0)
									{
										OSAL_StrCopy((int8 *)&temperatureASCII[0], (const int8 *)"LOW\n");
									}
									else if (SenderMainVal.ClimateTemperatureVal == 0xFFFF)
									{
										OSAL_StrCopy((int8 *)&temperatureASCII[0], (const int8 *)"HIG\n");
									}
									else
									{
										vsd_itoa(SenderMainVal.ClimateTemperatureVal, temperatureASCII);
									}
									OSAL_StrCopy((int8 *)&ConsoleString[0], (const int8 *)"VSDR 2 \0");
									OSAL_MemCopy(&ConsoleString[7], temperatureASCII, 4);
									ConsoleString[10] = '\n';
									ConsoleWriteBytes(ConsoleString,11);
								}
								break;
							case FLAG_NUM_CLIMATE_ONOFF:
								// console send
								if (SenderMainVal.ClimateOnAndOffFlag == 1)
									ConsoleWriteBytes("VSDR 3 1\n",9);
								else
									ConsoleWriteBytes("VSDR 3 0\n",9);
								break;
							case FLAG_NUM_CLIMATE_AC:
								// console send
								if (SenderMainVal.ClimateACFlag == 1)
									ConsoleWriteBytes("VSDR 4 1\n",9);
								else
									ConsoleWriteBytes("VSDR 4 0\n",9);
								break;
							case FLAG_NUM_CLIMATE_WIND_MODE:
								// console send
								if (SenderMainVal.ClimateWindPathMode == 0)
									ConsoleWriteBytes("VSDR 5 0\n",9);
								else if (SenderMainVal.ClimateWindPathMode == 1)
									ConsoleWriteBytes("VSDR 5 1\n",9);
								else if (SenderMainVal.ClimateWindPathMode == 2)
									ConsoleWriteBytes("VSDR 5 2\n",9);
								else if (SenderMainVal.ClimateWindPathMode == 3)
									ConsoleWriteBytes("VSDR 5 3\n",9);
								break;
							case FLAG_NUM_CLIMATE_AIR_INOUT:
								// console send
								if (SenderMainVal.ClimateAirInterOuterMode == 0)
									ConsoleWriteBytes("VSDR 6 0\n",9);
								else if (SenderMainVal.ClimateAirInterOuterMode == 1)
									ConsoleWriteBytes("VSDR 6 1\n",9);
								else if (SenderMainVal.ClimateAirInterOuterMode == 2)
									ConsoleWriteBytes("VSDR 6 2\n",9);
								break;
							case FLAG_NUM_CLIMATE_FRONT_HOTLINE:
								// console send
								if (SenderMainVal.ClimateFrontHeatLine == 0)
									ConsoleWriteBytes("VSDR 7 0\n",9);
								else if (SenderMainVal.ClimateFrontHeatLine == 1)
									ConsoleWriteBytes("VSDR 7 1\n",9);								
								break;
							case FLAG_NUM_CLIMATE_REAR_HOTLINE:
								// console send
								if (SenderMainVal.ClimateRearHeatLine == 0)
									ConsoleWriteBytes("VSDR 8 0\n",9);
								else if (SenderMainVal.ClimateRearHeatLine == 1)
									ConsoleWriteBytes("VSDR 8 1\n",9);								
								break;
						}
					}
				}
			}
		}
	}
}
#else
static void VehicleSignalDemoTask(void *p_arg);
static void ConsoleVSDCommandList(uint8 argc, void *argv[]);
#define VSD_CMD_NAME "VSD"

static void ConsoleVSDCommandList(uint8 argc, void *argv[])
{
	; // write your code
}
static void VehicleSignalDemoTask(void *p_arg)
{
	static COMMANDLIST gConsoleVSDCommandList;
	//init_ext_isr();
	ConsoleWriteBytes("VSD START\n",10);
	(void)AddConsoleCommand(&gConsoleVSDCommandList, VSD_CMD_NAME, ConsoleVSDCommandList,"VSD");
	(void)HAL_Open(HAL_ILL_CAPTURE, 0);// ILL
	(void)HAL_Open(HAL_SPEED_CAPTURE, 0);// SPEED
	while (1) 
	{
		OSAL_TaskDelay(1);
	}
}
#endif

void VehicleSignalDemoAppCreate(void)
{
	static uint32 VehicleSignalDemoAppTaskID;
	static uint32 VehicleSignalAppTaskStk[APP_TASK_MEDIUM_STK_SIZE];
	
	//int32 err; // CS : Empty if Statement  & Unused 
	(void)OSAL_TaskCreate(&VehicleSignalDemoAppTaskID, (const uint8 *)"Vehicle Signal Task", 
						#ifdef VSD_RECEIVER
						(OSAL_TASK_PTR )VehicleSignalDemoReceiverTask,
						#elif defined(VSD_SENDER)
						(OSAL_TASK_PTR )VehicleSignalDemoSenderTask,
						#else
						(OSAL_TASK_PTR )VehicleSignalDemoTask,
						#endif
						(const void *)&VehicleSignalAppTaskStk[0], APP_TASK_MEDIUM_STK_SIZE, VEHICLE_SIGNAL_DEMO_APP_PRIORITY, 0);
	#if 0
	if ( err != OSAL_ERR_NONE)
	{
		; //todo something for error
	}
	#endif
}

#endif

