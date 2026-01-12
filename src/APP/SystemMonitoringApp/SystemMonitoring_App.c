/****************************************************************************
 *   FileName    : SystemMonitoring_App.c
 *   Description : Monitoring and main AP status and micom itself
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
#include <app_cfg.h>

#if (SYSTEM_MONITORING_APP ==1)
#include <types.h>
#include <osal.h>
#include "debug.h"
#include <HAL_API.h>
#include <HAL_devices.h>
#include <HAL_IPC.h>
#include "tcc_ipc_protocol.h"
#ifdef USE_HAL_ILL_INPUT_CAPTURE
#include "HAL_ILL_INPUT_CAPTURE/HAL_IlluminateInputCapture.h"
#endif
#ifdef USE_HAL_SPEED_INPUT_CAPTURE
#include "HAL_SPEED_INPUT_CAPTURE/HAL_SpeedInputCapture.h"
#endif
#ifdef USE_HAL_VEHICLE_SIGNAL
#include "HAL_VEHICLE_SIGNAL/HAL_VehicleSignal.h"
#endif

#include <SystemMonitoring_App.h>

//#define SM_APP_DBG_ENABLE
#ifdef SM_APP_DBG_ENABLE
#define SM_APP_DBG(fmt, args...) printf(fmt, ## args)
#else
#define SM_APP_DBG(fmt, args...) do {} while(0)
#endif
#ifndef __GNU_C__
#define __func__ __FUNCTION__
#endif

#define MONITORING_INTERVAL	1000// 1 second
#define MONITORING_MAX_RETRY	3// 1 second

#define SYSTEM_MON_APP_TASK_STK_SIZE			256


typedef enum
{
	SYSTEM_MONITORING_IPC_READY= 0,
	SYSTEM_MONITORING_PEER_RECOGNIZE_REQ= 1,
	SYSTEM_MONITORING_PEER_RECOG_WAIT= 2, /* rename for qac 5.2  */ 
	SYSTEM_MONITORING_PEER_CHECKING_ALIVE =3,
	SYSTEM_MONITORING_PEER_WAIT_ALIVE =4,
	SYSTEM_MONITORING_PEER_RE_INIT =5,
	SYSTEM_MONITORING_NOT_SUPPORT =6,
}SYSTEM_MONITORING_MAIN_AP_STATUS;

typedef struct
{
	int32 controlMainStatus;
	int32 noAckTimes;
	int32 sendAckTimeMs;
	int32 ackTimeElapsedMs;
	int32 lastSentTime;
	int32 retryCnt;
	int32	 checkingInterval;
	uint32 ipcChannel;
	uint32 peerRecognized;
	uint32 peerAliveAcked;
}SYSTEM_MONITORING_PEER_CTRL;

static void SystemMonitoringTask(void *p_arg);
static void SystemMonitoringExternSignalInit(void);
static void SystemMonitoringExternSignal(void);
static void SystemMonitoringPeerCtrlInit(void);
#ifdef IPC_CA53_NS
static void SystemMonitoring_IPC_CB_Func(uint16 cmd, uint8 *data, uint16 length); // CS : Dangerous Function Cast
#endif
#ifdef IPC_CA7_NS
static void SystemMonitoring_IPC_CB_Func_SubCH(uint16 cmd, uint8 *data, uint16 length);
#endif

static HAL_HANDLE SysMonIllICTCHalHandle = 0;
static HAL_HANDLE SysMonSpeedICTCHalHandle = 0;
static HAL_HANDLE SysMonVehicleSignalHalHandle = 0;

static SYSTEM_MONITORING_PEER_CTRL SysMonPeerCtrl[IPC_SVC_CH_MAX];

//static uint8 last_rcam_det = 0, last_ill_det = 0; //QAC
//static uint8 last_door_det = 0, last_trunk_det = 0; //QAC
//static int32 is_door_det = 0, is_trunk_det = 0; => move to hal layer
//static int32 lastIllreadval = 0, lastSpeedreadval = 0; //QAC
static void SystemMonitoringPeerCtrlInit(void)
{
	int32 i;
	OSAL_MemSet((void *) &SysMonPeerCtrl[0], 0x00, sizeof(SYSTEM_MONITORING_PEER_CTRL));
	for( i =0; i < IPC_SVC_CH_MAX; i++)
	{
		SysMonPeerCtrl[i].ipcChannel = i;
	}
}

#ifdef IPC_CA53_NS
static void SystemMonitoring_IPC_CB_Func(uint16 cmd, uint8 *data, uint16 length) // CS : Dangerous Function Cast
{
	if ( cmd == IPC_SYS_MON_RECOG_RES)
	{
		SM_APP_DBG("IPC_SYS_MON_RECOG_RES data0[%d], data1[%d], data2[%d]!!!\n",data[0], data[1], data[2]); //QAC
		if ((data[0] != 0) && (data[1] != 0))
		{
			SysMonPeerCtrl[IPC_SVC_CH_MAIN].checkingInterval = (int32)((int32)data[0] << 8);
			SysMonPeerCtrl[IPC_SVC_CH_MAIN].checkingInterval |= (data[1]);
		}
		else
		{
			SysMonPeerCtrl[IPC_SVC_CH_MAIN].checkingInterval = 1000;
		}

		if (data[2] != 0)
		{
			SysMonPeerCtrl[IPC_SVC_CH_MAIN].retryCnt = data[2];
		}
		else
		{
			SysMonPeerCtrl[IPC_SVC_CH_MAIN].retryCnt = 3;
		}

		SysMonPeerCtrl[IPC_SVC_CH_MAIN].peerRecognized = 1;
	}
	else if( cmd == CPU_RESPONSE_OK)
	{
		//SM_APP_DBG("%s: IPC_SYS_MON_RECOG_RES CPU_RESPONSE_OK!!!\n", __func__); //QAC
		SysMonPeerCtrl[IPC_SVC_CH_MAIN].peerAliveAcked = 1;
	}
	else
	{
		SM_APP_DBG("%s: cmd invalid !!!\n",__func__); //QAC
	}
}
#endif

#ifdef IPC_CA7_NS
static void SystemMonitoring_IPC_CB_Func_SubCH(uint16 cmd, uint8 *data, uint16 length) // CS : Dangerous Function Cast
{
	if ( cmd == IPC_SYS_MON_RECOG_RES)
	{
		SM_APP_DBG("IPC_SYS_MON_RECOG_RES data0[%d], data1[%d], data2[%d]!!!\n",data[0], data[1], data[2]); //QAC
		if ((data[0] != 0) && (data[1] != 0))
		{
			SysMonPeerCtrl[IPC_SVC_CH_SUB].checkingInterval = (int32)((int32)data[0] << 8);
			SysMonPeerCtrl[IPC_SVC_CH_SUB].checkingInterval |= (data[1]);
		}
		else
		{
			SysMonPeerCtrl[IPC_SVC_CH_SUB].checkingInterval = 1000;
		}

		if (data[2] != 0)
		{
			SysMonPeerCtrl[IPC_SVC_CH_SUB].retryCnt = data[2];
		}
		else
		{
			SysMonPeerCtrl[IPC_SVC_CH_SUB].retryCnt = 3;
		}

		SysMonPeerCtrl[IPC_SVC_CH_SUB].peerRecognized = 1;
	}
	else if( cmd == CPU_RESPONSE_OK)
	{
		//SM_APP_DBG("%s : IPC_SYS_MON_RECOG_RES CPU_RESPONSE_OK!!!\n",__func__); //QAC
		SysMonPeerCtrl[IPC_SVC_CH_SUB].peerAliveAcked = 1;
	}
	else
	{
		SM_APP_DBG("%s : cmd invalid !!!\n",__func__); //QAC
	}
}
#endif

static void SystemMonitoringExternSignalInit(void)
{
	// ILL- IC_TC
	SysMonIllICTCHalHandle = HAL_Open(HAL_ILL_CAPTURE, 0);// ILL

	// SPEED IC_TC [GPIO_H06]
	SysMonSpeedICTCHalHandle = HAL_Open(HAL_SPEED_CAPTURE, 0);// ILL

	SysMonVehicleSignalHalHandle = HAL_Open(HAL_VEHICLE_SIGNAL, 0);// Vehicle sub B/D
}

static void SystemMonitoringExternSignal(void)
{
	static uint8 last_rcam_det = 0, last_ill_det = 0; //QAC
	static uint8 last_door_det = 0, last_trunk_det = 0; //QAC
	static int32 lastIllreadval = 0, lastSpeedreadval = 0;//QAC
	uint32 is_det;
	int32 readval, lHALRet;

	//is_det = gpio_get(ILL_PLUS_GPIO); // using hal
	is_det = 0; // init value
	lHALRet = HAL_Ioctl(SysMonVehicleSignalHalHandle, HAL_IOCTL_VEHICLE_SIGNAL_ILL_PLUS_READ, &is_det, 0, 0, 0);
	if ( lHALRet == HAL_OK)
	{
		if ((is_det == 1) && (last_ill_det== 0))
		{
			last_ill_det = 1;
			SM_APP_DBG("[System Monitoring] ILL+ Detect [%d]!!!\n",last_ill_det); //QAC
		}
		else if ((is_det == 0) && (last_ill_det == 1))
		{
			last_ill_det = 0;
			SM_APP_DBG("[System Monitoring] ILL+ OFF [%d]!!!\n",last_ill_det);//QAC
		}
		else //QAC
		{
			; //empty
		}
	}

	//is_det = gpio_get(RCAM_DET_GPIO); //use hal
	is_det = 0; // init value
	lHALRet = HAL_Ioctl(SysMonVehicleSignalHalHandle, HAL_IOCTL_VEHICLE_SIGNAL_RCAM_READ, &is_det, 0, 0, 0);
	if ( lHALRet == HAL_OK)
	{
		if ((is_det == 1) && (last_rcam_det== 0))
		{
			last_rcam_det = 1;
			SM_APP_DBG("[System Monitoring] RCAM Detect [%d]!!!\n",last_rcam_det);//QAC
		}
		else if ((is_det == 0) && (last_rcam_det == 1))
		{
			last_rcam_det = 0;
			SM_APP_DBG("[System Monitoring] RCAM OFF [%d]!!!\n",last_rcam_det);//QAC
		}
		else //QAC
		{
			; //empty
		}
	}
	// ILL- IC_TC
	if ( SysMonIllICTCHalHandle != 0)
	{
		lHALRet = HAL_Ioctl(SysMonIllICTCHalHandle, HAL_IO_ILL_CAPTURE_GET_PREIOD, &readval, 0,0,0);// ILL
		if ( lHALRet == HAL_OK)
		{
			if ( (readval & 0xFFFC00) != lastIllreadval)
			{
				lastIllreadval = (readval & 0xFFFC00);
				SM_APP_DBG("[System Monitoring] ILL PWM PERIOD[%d] !!!\n", lastIllreadval);
			}
		}
	}
	// SPEED IC_TC
	if ( SysMonSpeedICTCHalHandle != 0)
	{
		lHALRet = HAL_Ioctl(SysMonSpeedICTCHalHandle, HAL_IO_SPEED_CAPTURE_GET_PREIOD, &readval, 0,0,0);// ILL
		if ( lHALRet == HAL_OK)
		{
			if ( (readval & 0xFFFC00) != lastSpeedreadval)
			{
				lastSpeedreadval = (readval & 0xFFFC00);
				SM_APP_DBG("[System Monitoring] SPEED PWM PERIOD[%d] !!!\n", lastSpeedreadval);
			}
		}
	}
	// DOOR Open [GPIO_H04]
	is_det = 0; // init value
	//use hal
	lHALRet = HAL_Ioctl(SysMonVehicleSignalHalHandle, HAL_IOCTL_VEHICLE_SIGNAL_DOOR_OPEN_READ, &is_det, 0, 0, 0);
	if ( lHALRet == HAL_OK)
	{
		if ((is_det == 1) && (last_door_det == 0))
		{
			last_door_det = 1;
			SM_APP_DBG("[System Monitoring] DOOR Open [%d]!!!\n",last_door_det);//QAC
		}
		else if ((is_det == 0) && (last_door_det == 1))
		{
			last_door_det = 0;
			SM_APP_DBG("[System Monitoring] DOOR Close [%d]!!!\n",last_door_det);//QAC
		}
		else //QAC
		{
			; //empty
		}
	}
	// Trunk Open [GPIO_H05]
	is_det = 0; // init value
	//use hal
	lHALRet = HAL_Ioctl(SysMonVehicleSignalHalHandle, HAL_IOCTL_VEHICLE_SIGNAL_TRUNK_OPEN_READ, &is_det, 0, 0, 0);
	if ( lHALRet == HAL_OK)
	{
	 	if ((is_det == 1) && (last_trunk_det == 0))
		{
			last_trunk_det = 1;
			SM_APP_DBG("[System Monitoring] TRUNK Open [%d]!!!\n", last_trunk_det);//QAC
		}
		else if ((is_det == 0) && (last_trunk_det == 1))
		{
			last_trunk_det = 0;
			SM_APP_DBG("[System Monitoring] TRUNK Close [%d]!!!\n", last_trunk_det);//QAC
		}
		else //QAC
		{
			; //empty
		}
	}
}

 static void SystemMonitoringTask(void *p_arg)
{
	int32 peerIndex = 0;
	int32 ipc_ret;
	uint32 ipc_ready = 0;
	int32 printMod = 0;
	int32 MainStatus = SYSTEM_MONITORING_IPC_READY;
	int32 no_ack_times = 0;
	int32 send_ack_time_ms = 0, ack_time_elapsed_ms;
	int32 last_sent_time = 0;
	int32 retry_cnt= 0;
	int32 maxRetry = 3; // default 3 times //Codesonar uninitialized variable
	int32 maxInterval =1000; //default 1S //Codesonar uninitialized variable
	int32 taskDelay = 5, externalPoolingInterval = 100; // unit ms
	IPC_SVC_CH ch = (IPC_SVC_CH)0;

	SystemMonitoringPeerCtrlInit();
#if (SERVICE_IPC_EN == 1)
	// register ipc handler
	#ifdef IPC_CA53_NS
	tcc_ipc_register_cb_func(IPC_SVC_CH_MAIN, TCC_IPC_CMD_SYS_MONITORING, (tcc_ipc_call_back)SystemMonitoring_IPC_CB_Func, NULL, NULL);
	#endif
	#ifdef IPC_CA7_NS
	tcc_ipc_register_cb_func(IPC_SVC_CH_SUB, TCC_IPC_CMD_SYS_MONITORING, (tcc_ipc_call_back)SystemMonitoring_IPC_CB_Func_SubCH, NULL, NULL);
	#endif
#endif
	#if defined(VSD_SENDER ) || defined(VSD_RECEIVER)
	// use case conflict sysmonitor & vehicledemo
	#else
	OSAL_TaskDelay(1000);
	SystemMonitoringExternSignalInit();
	#endif
	while (1u)
	{
		for ( peerIndex = 0; peerIndex < IPC_SVC_CH_MAX; peerIndex++)
		{
			ch = (IPC_SVC_CH)SysMonPeerCtrl[peerIndex].ipcChannel;
			// load control var
			MainStatus = SysMonPeerCtrl[peerIndex].controlMainStatus;
			last_sent_time = SysMonPeerCtrl[peerIndex].lastSentTime;
			send_ack_time_ms = SysMonPeerCtrl[peerIndex].sendAckTimeMs;
			ack_time_elapsed_ms = SysMonPeerCtrl[peerIndex].ackTimeElapsedMs;
			retry_cnt = SysMonPeerCtrl[peerIndex].retryCnt;
			no_ack_times = SysMonPeerCtrl[peerIndex].noAckTimes;

			switch (MainStatus)
			{
				case SYSTEM_MONITORING_IPC_READY:
				case SYSTEM_MONITORING_NOT_SUPPORT: //move here to initialize status in ipc close->open case.
					ipc_ready = 0;
#if (SERVICE_IPC_EN == 1)
					ipc_ret = HAL_Ioctl(ipc_ch_info[ch].halHandle, IOCTL_IPC_ISREADY, (void *)&ipc_ready, 0, 0, 0); //QAC
					if ( (ipc_ready == 1) && (ipc_ret == 0))
					{
						SM_APP_DBG("%s : goto SYSTEM_MONITORING_PEER_RECOGNIZE_REQ !!!\n", __func__); //QAC
						MainStatus = SYSTEM_MONITORING_PEER_RECOGNIZE_REQ;
						last_sent_time = 0;
					}
#endif
					break;
				case SYSTEM_MONITORING_PEER_RECOGNIZE_REQ:
					{
						if ((OSAL_GetOSTimeTick() - last_sent_time )>MONITORING_INTERVAL)
						{
							ipc_ret = tcc_ipc_send_packet((IPC_SVC_CH)ch, (uint16)TCC_IPC_CMD_SYS_MONITORING, (uint16)IPC_SYS_MON_RECOG_REQ, 0, 0);
							SysMonPeerCtrl[peerIndex].peerRecognized = 0;
							send_ack_time_ms = OSAL_GetOSTimeTick();
							last_sent_time = send_ack_time_ms;
							SM_APP_DBG("%s : goto SYSTEM_MONITORING_PEER_RECOG_WAIT !!!\n",__func__); //QAC
							MainStatus = SYSTEM_MONITORING_PEER_RECOG_WAIT;
						}
					}
					break;

				case SYSTEM_MONITORING_PEER_RECOG_WAIT:
					if ( SysMonPeerCtrl[peerIndex].peerRecognized ==0)
					{
						ack_time_elapsed_ms = OSAL_GetOSTimeTick() - send_ack_time_ms;
						if(ack_time_elapsed_ms>MONITORING_INTERVAL) // 1 second
						{
							retry_cnt ++;
							if ( retry_cnt == MONITORING_MAX_RETRY)
							{
								SM_APP_DBG("%s :goto SYSTEM_MONITORING_NOT_SUPPORT !!!\n",__func__); //QAC
								MainStatus = SYSTEM_MONITORING_NOT_SUPPORT;
							}
							else
							{
								SM_APP_DBG("%s : goto SYSTEM_MONITORING_PEER_RECOGNIZE_REQ !!!\n", __func__); //QAC
								MainStatus = SYSTEM_MONITORING_PEER_RECOGNIZE_REQ;
							}
						}
					}
					else
					{
						maxRetry= SysMonPeerCtrl[peerIndex].retryCnt ;
						maxInterval= SysMonPeerCtrl[peerIndex].checkingInterval;
						MainStatus = SYSTEM_MONITORING_PEER_CHECKING_ALIVE;
					}
					break;
				case SYSTEM_MONITORING_PEER_WAIT_ALIVE:
					if ( SysMonPeerCtrl[peerIndex].peerAliveAcked ==0)
					{
						ack_time_elapsed_ms = OSAL_GetOSTimeTick() - send_ack_time_ms;
						if((ack_time_elapsed_ms>maxInterval) && (maxInterval>= 500) ) // deafult 1 second
						{
							no_ack_times ++;
							if ( no_ack_times > maxRetry)
							{
								SM_APP_DBG("%s: goto SYSTEM_MONITORING_PEER_RE_INIT !!!\n", __func__); //QAC
								MainStatus = SYSTEM_MONITORING_PEER_RE_INIT;
							}
							else
							{
								// retry ack msg
								SM_APP_DBG("%s : goto SYSTEM_MONITORING_PEER_CHECKING_ALIVE !!!\n", __func__); //QAC
								MainStatus = SYSTEM_MONITORING_PEER_CHECKING_ALIVE;
							}
						}
					}
					else
					{
						printMod++;
						if((printMod%5) == 0)
						{
							SM_APP_DBG("[System Monitoring] Main AP OK [%d]!!!\n",MainStatus);//QAC
						}
						MainStatus = SYSTEM_MONITORING_PEER_CHECKING_ALIVE;
					}
					break;
				case SYSTEM_MONITORING_PEER_CHECKING_ALIVE:
					{
						if ((OSAL_GetOSTimeTick() - last_sent_time )>maxInterval)
						{
							ipc_ret = tcc_ipc_send_packet((IPC_SVC_CH)ch, (uint16)TCC_IPC_CMD_SYS_MONITORING, (uint16)IPC_SYS_MONITORING_OK, 0, 0);
							//start checking
							SysMonPeerCtrl[peerIndex].peerAliveAcked = 0;
							// timer reset
							send_ack_time_ms = OSAL_GetOSTimeTick();
							last_sent_time = send_ack_time_ms;
							MainStatus = SYSTEM_MONITORING_PEER_WAIT_ALIVE;
							//SM_APP_DBG("%s: goto SYSTEM_MONITORING_PEER_WAIT_ALIVE !!!\n", __func__); //QAC
						}
					}
					break;
				#if 0
				case SYSTEM_MONITORING_MAIN_AP_NO_ACK:
					no_ack_times ++;
					if ( no_ack_times > MAIN_AP_NO_ACK_TIME_LIMIT)
					{
						MainStatus = SYSTEM_MONITORING_PEER_RE_INIT;
					}
					else
					{
						// retry ack msg
						MainStatus = SYSTEM_MONITORING_PEER_CHECKING_ALIVE;
					}
					break;
				#endif
				case SYSTEM_MONITORING_PEER_RE_INIT:
					// reset system
					// test
					SM_APP_DBG("[System Monitoring] Main AP Not OK.. Reset [%d]!!!\n",MainStatus);//QAC
					no_ack_times = 0;
					send_ack_time_ms = 0;
					ack_time_elapsed_ms = 0;
					MainStatus = SYSTEM_MONITORING_IPC_READY;
					SM_APP_DBG("%s : goto SYSTEM_MONITORING_IPC_READY !!!\n", __func__); //QAC
					break;
				//case SYSTEM_MONITORING_NOT_SUPPORT:
					//break;
				default:
					break;
			}
			// store control var
			SysMonPeerCtrl[peerIndex].controlMainStatus = MainStatus;
			SysMonPeerCtrl[peerIndex].lastSentTime = last_sent_time;
			SysMonPeerCtrl[peerIndex].sendAckTimeMs = send_ack_time_ms;
			SysMonPeerCtrl[peerIndex].ackTimeElapsedMs = ack_time_elapsed_ms;
			SysMonPeerCtrl[peerIndex].retryCnt =retry_cnt;
			SysMonPeerCtrl[peerIndex].noAckTimes= no_ack_times;
		}
		#if defined(VSD_SENDER ) || defined(VSD_RECEIVER)
		// use case conflict
		#else
		externalPoolingInterval -= taskDelay;
		if ( externalPoolingInterval < 0)
		{
			externalPoolingInterval = 100;
			SystemMonitoringExternSignal();
		}
		#endif
		OSAL_TaskDelay(taskDelay);
	}
}

void SystemMonitoringAppTaskCreate(void)
{
	//int32 err; // CS :
	static uint32 SystemMonitoringAppTaskID;
	static uint32 SystemMonitoringAppTaskStk[SYSTEM_MON_APP_TASK_STK_SIZE];

	(void)OSAL_TaskCreate(&SystemMonitoringAppTaskID, (const uint8 *)"SYSMON", (OSAL_TASK_PTR)SystemMonitoringTask,
						(const void *)&SystemMonitoringAppTaskStk[0], SYSTEM_MON_APP_TASK_STK_SIZE, SYSTEM_MON_APP_TASK_PRIO, 0);
	#if 0 // CS : Empty if Statement
	if ( err != OSAL_ERR_NONE)
	{
		; //todo something for error
	}
	#endif
}
#endif
