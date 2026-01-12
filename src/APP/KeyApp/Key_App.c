/****************************************************************************
 *   FileName    : Key_App.c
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
#include <app_cfg.h>

#if (KEY_APP ==1)
#include <types.h>
#include <osal.h>
#include "Key_App.h"
//#include "tcc_adc_event.h"
#include "HAL_GPIOKey.h"
#include "HAL_Rotary.h"

#include "debug.h"

#include <HAL_API.h>
#include <HAL_devices.h>
#include "HAL_ADCKey.h"
#include "HAL_IPC.h"
#include "tcc_ipc_protocol.h"

#define KEY_APP_DEBUG_ENABLE
#ifdef KEY_APP_DEBUG_ENABLE
#define KEY_APP_DEBUG(fmt, args...)   printf(fmt, ## args)
#else
#define KEY_APP_DEBUG(fmt, args...)   do {} while(0)
#endif

#ifndef __GNU_C__
#define __func__ __FUNCTION__
#endif

#ifdef KEY_SEND_TO_MULTIFUL_CORE
typedef enum
{
	KEY_CLIENT_MAIN_APP = 0,
	KEY_CLIENT_SUB_APP,
	KEY_CLIENT_MAX
} KEY_CLIENT_TYPE;
typedef struct
{
	uint32 client_key_requested[KEY_CLIENT_MAX];
	uint32 client_key[KEY_CLIENT_MAX][2];
} KEY_APP_TYPE;

static KEY_APP_TYPE gKeyApp;
#endif

static void KeyAppAdcTask(void *p_arg);
static void KeyAppRotaryTask(void *p_arg);
static void KeyAppIPCHandleForMainAP(uint16 cmd, uint8 *data, uint16 length);
#ifdef KEY_SEND_TO_MULTIFUL_CORE
static void KeyAppIPCHandleForSubAP(uint16 cmd, uint8 *data, uint16 length);
static int32 KeyAppBitFindAndCheckMasking(KEY_CLIENT_TYPE type, uint16 cmd2, uint8 key);
static int32 KeyAppIPCSendPacketMultiTarget(uint8 key, uint16 cmd2, const uint8* data, uint16 length);
#endif

static void KeyAppIPCHandleForMainAP(uint16 cmd, uint8 *data, uint16 length) // CS : Dangerous Function Cast
{
#ifdef KEY_SEND_TO_MULTIFUL_CORE
	if ((cmd == 0x3) &&(length == 8))
	{
		gKeyApp.client_key[KEY_CLIENT_MAIN_APP][0] = (uint32)data[0];
		gKeyApp.client_key[KEY_CLIENT_MAIN_APP][0] |= (uint32)((uint32)data[1]<<8);
		gKeyApp.client_key[KEY_CLIENT_MAIN_APP][0] |= (uint32)((uint32)data[2]<<16);
		gKeyApp.client_key[KEY_CLIENT_MAIN_APP][0] |= (uint32)((uint32)data[3]<<24);

		gKeyApp.client_key[KEY_CLIENT_MAIN_APP][1] = (uint32)data[4];
		gKeyApp.client_key[KEY_CLIENT_MAIN_APP][1] |= (uint32)((uint32)data[5]<<8);
		gKeyApp.client_key[KEY_CLIENT_MAIN_APP][1] |= (uint32)((uint32)data[6]<<16);
		gKeyApp.client_key[KEY_CLIENT_MAIN_APP][1] |= (uint32)((uint32)data[7]<<24);
		if((gKeyApp.client_key[KEY_CLIENT_MAIN_APP][0] != 0) || (gKeyApp.client_key[KEY_CLIENT_MAIN_APP][1] != 0))
		{
			gKeyApp.client_key_requested[KEY_CLIENT_MAIN_APP] = 1;
		}
	}
#endif
}
#ifdef KEY_SEND_TO_MULTIFUL_CORE
static void KeyAppIPCHandleForSubAP(uint16 cmd, uint8 *data, uint16 length) // CS : Dangerous Function Cast
{
	if ((cmd == 0x3) &&(length == 8))
	{
		gKeyApp.client_key[KEY_CLIENT_SUB_APP][0] = data[0];
		gKeyApp.client_key[KEY_CLIENT_SUB_APP][0] |= (uint32)((uint32)data[1]<<8);
		gKeyApp.client_key[KEY_CLIENT_SUB_APP][0] |= (uint32)((uint32)data[2]<<16);
		gKeyApp.client_key[KEY_CLIENT_SUB_APP][0] |= (uint32)((uint32)data[3]<<24);

		gKeyApp.client_key[KEY_CLIENT_SUB_APP][1] = data[4];
		gKeyApp.client_key[KEY_CLIENT_SUB_APP][1] |= (uint32)((uint32)data[5]<<8);
		gKeyApp.client_key[KEY_CLIENT_SUB_APP][1] |= (uint32)((uint32)data[6]<<16);
		gKeyApp.client_key[KEY_CLIENT_SUB_APP][1] |= (uint32)((uint32)data[7]<<24);
		if((gKeyApp.client_key[KEY_CLIENT_SUB_APP][0] != 0) || (gKeyApp.client_key[KEY_CLIENT_SUB_APP][1] != 0))
		{
			gKeyApp.client_key_requested[KEY_CLIENT_SUB_APP] = 1;
		}
	}
}

static int32 KeyAppBitFindAndCheckMasking(KEY_CLIENT_TYPE type, uint16 cmd2, uint8 key)
{
	int32 bit_pos = -1;

	//ref https://wiki.telechips.com:8443/pages/viewpage.action?pageId=35211364, b. Key Data
	switch (key)
	{
		case 0x01:
			bit_pos = 0;
			break;
		case 0x02:
			bit_pos = 1;
			break;
		case 0x03:
			bit_pos = 2;
			break;
		case 0x04:
			bit_pos = 3;
			break;
		case 0x05:
			bit_pos = 4;
			break;
		case 0x06:
			bit_pos = 5;
			break;
		case 0x11:
			bit_pos = 6;
			break;
		case 0x12:
			bit_pos = 7;
			break;
		case 0x13:
			bit_pos = 8;
			break;
		case 0x14:
			bit_pos = 9;
			break;
		case 0x15:
			bit_pos = 10;
			break;
		case 0x16:
			bit_pos = 11;
			break;
		case 0x17:
			bit_pos = 12;
			break;
		case 0x18:
			bit_pos = 13;
			break;
		case 0x19:
			bit_pos = 14;
			break;
		case 0x1a:
			bit_pos = 15;
			break;
		case 0x1b:
			bit_pos = 16;
			break;
		case 0x1c:
			bit_pos = 17;
			break;
		case 0x1d:
			bit_pos = 18;
			break;
		case 0x1e:
			bit_pos = 19;
			break;
		case 0x1f:
			bit_pos = 20;
			break;
		case 0x20:
			bit_pos = 21;
			break;
		case 0x21:
			bit_pos = 22;
			break;
		case 0x22:
			bit_pos = 23;
			break;
		case 0x23:
			bit_pos = 24;
			break;
		case 0x24:
			bit_pos = 25;
			break;
		case 0x25:
			bit_pos = 26;
			break;
		case 0x26:
			bit_pos = 27;
			break;
		case 0x27:
			bit_pos = 28;
			break;
		case 0x28:
			bit_pos = 29;
			break;
		case 0x29:
			bit_pos = 30;
			break;
		default:
			break;
	}

	if ( bit_pos >= 0)
	{
		if ( cmd2 == TCC_IPC_CMD_KEY_EXT)
		{
			if ( ((gKeyApp.client_key[type][0]) & (0x1<<(bit_pos))) == 0)
			{
				bit_pos = -1;
			}
		}
		else if ( cmd2 == TCC_IPC_CMD_KEY_ROTARY)
		{
			if ( ((gKeyApp.client_key[type][1]) & (0x1<<(bit_pos))) == 0)
			{
				bit_pos = -1;
			}
		}
		else
		{

		}
	}
	return bit_pos;
}
static int32 KeyAppIPCSendPacketMultiTarget(uint8 key, uint16 cmd2, const uint8* data, uint16 length)
{
	int32 ipc_ret =-1; //QAC
	int32 bit_pos = -1;

#ifdef IPC_CA53_NS
	if ( gKeyApp.client_key_requested[KEY_CLIENT_MAIN_APP]== 1)
	{
		bit_pos = KeyAppBitFindAndCheckMasking(KEY_CLIENT_MAIN_APP, cmd2, key);
		if (bit_pos >= 0)
		{
			KEY_APP_DEBUG("%s, [KEY_IPC_SEND to MAIN CPU] ext_key(keyData[0]) : 0x%x\n", __func__, data[0]);
			ipc_ret = tcc_ipc_send_packet(IPC_SVC_CH_MAIN, (uint16)TCC_IPC_CMD_KEY, (uint16)cmd2, (const uint8*)data, length);
		}
	}
#endif

#ifdef IPC_CA7_NS
	if ( gKeyApp.client_key_requested[KEY_CLIENT_SUB_APP]== 1)
	{
		bit_pos = KeyAppBitFindAndCheckMasking(KEY_CLIENT_SUB_APP, cmd2, key);
		if (bit_pos >= 0)
		{
			KEY_APP_DEBUG("%s, [KEY_IPC_SEND to SUB CPU] ext_key(keyData[0]) : 0x%x\n", __func__, data[0]);
			ipc_ret = tcc_ipc_send_packet(IPC_SVC_CH_SUB, (uint16)TCC_IPC_CMD_KEY, (uint16)cmd2, (const uint8*)data, length);
		}
	}
#endif

	return ipc_ret;
}
#endif
static void KeyAppAdcTask(void *p_arg)
{
	//int32 prev_key = 0;
	int32 ext_key = 0, key_status = KEY_STAT_RELEASED;
	int32 ipc_ret;
	int32 ulRetVal = 0;
	uint8 keyData[2];
	static HAL_HANDLE KeyAppAdcHalHandle;

	KeyAppAdcHalHandle = HAL_Open(HAL_ADC_KEY, 0);

	#ifdef IPC_CA53_NS
	tcc_ipc_register_cb_func(IPC_SVC_CH_MAIN, TCC_IPC_CMD_KEY, (tcc_ipc_call_back)KeyAppIPCHandleForMainAP, NULL, NULL);//Msg(4:0313) Casting to different function pointer type. MISRA-C:2004 Rule 11.1; REFERENCE - ISO-6.3.4 Cast Operators
	#endif
	#ifdef KEY_SEND_TO_MULTIFUL_CORE
	#ifdef IPC_CA7_NS
	tcc_ipc_register_cb_func(IPC_SVC_CH_SUB, TCC_IPC_CMD_KEY, (tcc_ipc_call_back)KeyAppIPCHandleForSubAP, NULL, NULL);//Msg(4:0313) Casting to different function pointer type. MISRA-C:2004 Rule 11.1; REFERENCE - ISO-6.3.4 Cast Operators
	#endif
	#endif

	while (1u) {
		if(KeyAppAdcHalHandle != 0)
		{
			ulRetVal = HAL_Ioctl(KeyAppAdcHalHandle, HAL_IO_ADCKEY_READ, 0, 0, &ext_key, &key_status);
			if(ulRetVal == HAL_OK)
			{
				keyData[0] = (uint8)(ext_key & 0xFF);
				keyData[1] = (uint8)(key_status & 0xFF);

				if(keyData[1] == 0x00) {
					keyData[1] = 0x02;
				}

				#ifdef KEY_SEND_TO_MULTIFUL_CORE
				ipc_ret = KeyAppIPCSendPacketMultiTarget(keyData[0],  (uint16)TCC_IPC_CMD_KEY_EXT, (uint8*)keyData, 2);
				#else
				ipc_ret = tcc_ipc_send_packet(IPC_SVC_CH_MAIN, (uint16)TCC_IPC_CMD_KEY, (uint16)TCC_IPC_CMD_KEY_EXT, (uint8*)keyData, 2);
				#endif

				KEY_APP_DEBUG("%s, [ADC_KEY_IPC_SEND] ext_key(keyData[0]) : 0x%x, key_status(keyData[1]) : 0x%x, size : 2, ret : %d\n", __func__, keyData[0], keyData[1], ipc_ret);
				//prev_key = ext_key;
			}
			else
			{
				;
			}
		}
		else
		{
			KEY_APP_DEBUG("%s, ADC Key HAL Open Error!\n", __func__);
		}

		OSAL_TaskDelay(10);
	}
}

static void KeyAppRotaryTask(void *p_arg)
{
	uint8 rotary_value;
	int32 ipc_ret;
	int32 ulRetVal = 0;
	uint8 ch = 0;
	static HAL_HANDLE KeyAppGpioHalHandle;

	KeyAppGpioHalHandle = HAL_Open(HAL_GPIO_KEY, 0);

	while (1u) {
		if(KeyAppGpioHalHandle != 0)
		{
			ch = ROTARY_CH1;
			ulRetVal = HAL_Ioctl(KeyAppGpioHalHandle, HAL_IO_GPIOKEY_READ, (uint8*)&ch, 0, (uint8*)&rotary_value, 0);
			if(ulRetVal == HAL_OK)
			{
				if (rotary_value != ROTARY_KEY_MAX) {
					#ifdef KEY_SEND_TO_MULTIFUL_CORE
					ipc_ret = KeyAppIPCSendPacketMultiTarget(rotary_value,  (uint16)TCC_IPC_CMD_KEY_ROTARY, (uint8*)&rotary_value, 1);
					#else
					#ifdef IPC_CA53_NS
					ipc_ret = tcc_ipc_send_packet(IPC_SVC_CH_MAIN, (uint16)TCC_IPC_CMD_KEY, (uint16)TCC_IPC_CMD_KEY_ROTARY, (uint8*)&rotary_value, 1);
					#endif
					#endif
					KEY_APP_DEBUG("%s, [ROT_KEY_IPC_SEND] rotary_value_CH1 : %d, size : 1\n", __func__, rotary_value);
					rotary_value = ROTARY_KEY_MAX;
				}
			}
			else
			{
				KEY_APP_DEBUG("%s, ROTARY Key Channel1 HAL Read Error!\n", __func__);
			}

			ch = ROTARY_CH2;
			ulRetVal = HAL_Ioctl(KeyAppGpioHalHandle, HAL_IO_GPIOKEY_READ, (uint8*)&ch, 0, (uint8*)&rotary_value, 0);
			if(ulRetVal == HAL_OK)
			{
				if (rotary_value != ROTARY_KEY_MAX) {
					#ifdef KEY_SEND_TO_MULTIFUL_CORE
					ipc_ret = KeyAppIPCSendPacketMultiTarget(rotary_value,  (uint16)TCC_IPC_CMD_KEY_ROTARY, (uint8*)&rotary_value, 1);
					#else
					#ifdef IPC_CA53_NS
					ipc_ret = tcc_ipc_send_packet(IPC_SVC_CH_MAIN, (uint16)TCC_IPC_CMD_KEY, (uint16)TCC_IPC_CMD_KEY_ROTARY, (uint8*)&rotary_value, 1);
					#endif
					#endif
					KEY_APP_DEBUG("%s, [ROT_KEY_IPC_SEND] rotary_value_CH2 : %d, size : 1, ret : %d\n", __func__, rotary_value, ipc_ret);
					rotary_value = ROTARY_KEY_MAX;
				}
			}
			else
			{
				KEY_APP_DEBUG("%s, ROTARY Key Channel2 HAL Read Error!\n", __func__);
			}
		}
		else
		{
			KEY_APP_DEBUG("%s, ADC Key HAL Open Error!\n", __func__);
		}

		OSAL_TaskDelay(5);

	}

}

void KeyAppCreate(void)
{
	static uint32 KeyAppAdcTaskID;
	static uint32 KeyAppAdcTaskStk[KEY_APP_TASK_STK_SIZE];

	static uint32 KeyAppRotaryTaskID;
	static uint32 KeyAppRotaryTaskStk[KEY_APP_TASK_STK_SIZE];
#ifdef KEY_SEND_TO_MULTIFUL_CORE
	OSAL_MemSet((void*)&gKeyApp, 0x00, sizeof(KEY_APP_TYPE));
#endif
	(void) OSAL_TaskCreate(&KeyAppAdcTaskID, (const uint8 *)"KeyAppAdcTask", (OSAL_TASK_PTR)KeyAppAdcTask,
						(const void *)&KeyAppAdcTaskStk[0], KEY_APP_TASK_STK_SIZE, KEY_APP_TASK_PRIO, 0);
	//CS : Empty if Statement - Remove redundant if statement.

	(void) OSAL_TaskCreate(&KeyAppRotaryTaskID, (const uint8 *)"KeyAppRotaryTask", (OSAL_TASK_PTR)KeyAppRotaryTask,
						(const void *)&KeyAppRotaryTaskStk[0], KEY_APP_TASK_STK_SIZE, KEY_APP_TASK_PRIO, 0);
	//CS : Empty if Statement - Remove redundant if statement.
}
#endif
