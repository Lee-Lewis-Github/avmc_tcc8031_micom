/****************************************************************************
 *   FileName    : HAL_VehicleSignal.c
 *   Description : HAL device for handling signal on vehicle signal demo b/d(trunk on/of, door on/off, ILL+ on/off)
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
*    2018/02/02     0.1            created                      hskim
*******************************************************************************/

#include <types.h>
#include <osal.h>
#include <bsp.h>
#include <bsp_int.h>
#include <gpio.h>
#include "HAL_API.h"
#include "HAL_devices.h"
#include "HAL_VEHICLE_SIGNAL/HAL_VehicleSignal.h"


#ifdef USE_HAL_GPIO_KEY
//define external signal port
#if ( TCC_EVM_BD_VERSION == TCC803x_BD_VER_0_1)
#define ILL_PLUS_GPIO TCC_GPMA(16)
#define DOOR_OPEN_GPIO TCC_GPMA(14)
#define TRUNK_OPEN_GPIO TCC_GPMA(15)
#elif (TCC_EVM_BD_VERSION == TCC803xPE_BD_VER_0_1)
#define ILL_PLUS_GPIO TCC_GPMA(20)
#define DOOR_OPEN_GPIO TCC_GPK(7)
#define TRUNK_OPEN_GPIO  TCC_GPMA(20) /* Not Supported in TCC803xPE EVB */
#else //v0.3
#define ILL_PLUS_GPIO TCC_GPMA(16)
#define DOOR_OPEN_GPIO TCC_GPK(7)
#define TRUNK_OPEN_GPIO TCC_GPK(12)
#endif

static int32 is_door_det = 0, is_trunk_det = 0;

static Hal_VehicleSignalType HalVehicleSignal_Main;

static void VehicleSignalExternIntDoor(void *arg);
static void VehicleSignalExternIntTrunk(void *arg);
static void VehicleSignalPortInit(void);


static void VehicleSignalExternIntDoor(void *arg)
{
	int32 is_det;
	is_det = gpio_get(DOOR_OPEN_GPIO);
	is_door_det = (is_det != 0) ? 1 : 0;
}

static void VehicleSignalExternIntTrunk(void *arg)
{
	int32 is_det;
	is_det = gpio_get(TRUNK_OPEN_GPIO);
	is_trunk_det = (is_det != 0) ? 1 : 0;
}

static void VehicleSignalPortInit(void)
{
	uint8 bool_ret;

	// ILL+
	(void)gpio_config(ILL_PLUS_GPIO, (GPIO_FUNC(0) | GPIO_INPUT|GPIO_INPUTBUF_EN));

	// DOOR Open
	(void) gpio_config(DOOR_OPEN_GPIO, (GPIO_FUNC(0) | GPIO_INPUT|GPIO_INPUTBUF_EN));
	bool_ret = BSP_IntVectSet(SM_DOOR_INT_SRC, PRIORITY_NO_MEAN, INT_TYPE_EDGE_BOTH, VehicleSignalExternIntDoor, 0);
	if (bool_ret == true)
	{
		BSP_IntSrcEn(SM_DOOR_INT_SRC);
		(void)BSP_IntExtSet(SM_DOOR_INT_SRC, DOOR_OPEN_GPIO);//QAC
	}

	// Trunk Open
#if ( TCC_EVM_BD_VERSION != TCC803xPE_BD_VER_0_1) // TRUNK_OPEN_DET gpio is not supported in TCC803xPE EVB B/D
	(void) gpio_config(TRUNK_OPEN_GPIO, (GPIO_FUNC(0) | GPIO_INPUT|GPIO_INPUTBUF_EN));
	bool_ret = BSP_IntVectSet(SM_TRUNK_INT_SRC, PRIORITY_NO_MEAN, INT_TYPE_EDGE_BOTH, VehicleSignalExternIntTrunk, 0);
	if (bool_ret == true)
	{
		BSP_IntSrcEn(SM_TRUNK_INT_SRC);
		(void)BSP_IntExtSet(SM_TRUNK_INT_SRC, TRUNK_OPEN_GPIO);//QAC
	}
#endif
}

int32 VehicleSignal_Open(uint32 OPTIONS)
{
	int32 lRet;
	lRet = HAL_OK;
	HalVehicleSignal_Main.gHALVehicleSignalOpenStatus = HAL_DEVICE_ST_NO_OPEN; //CS : Useless Assignment - Modify initial value

	if (OPTIONS  != NULL )
	{
		lRet = HAL_ERR_NOT_SUPPORTED;
	}
	else
	{
		HalVehicleSignal_Main.gHALVehicleSignalOpenOptions  = OPTIONS;
		HalVehicleSignal_Main.gHALVehicleSignalOpenStatus = HAL_DEVICE_ST_OPENED;
		// init signal port
		VehicleSignalPortInit();
	}

	return lRet;
}

int32 VehicleSignal_Close(void)
{
	int32 lRet;

	if (HalVehicleSignal_Main.gHALVehicleSignalOpenStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		//CS : Redundant Condition - Remove redundant if statement.
		HalVehicleSignal_Main.gHALVehicleSignalOpenStatus = HAL_DEVICE_ST_NO_OPEN;
		//close driver
		lRet = HAL_OK;
	}

	return lRet;
}

int32 VehicleSignal_Ioctl(uint32 OPT, void* PAR1, void* PAR2, void* PAR3, void* PAR4)
{
	int32 lRet;
	lRet = HAL_OK;

	if (HalVehicleSignal_Main.gHALVehicleSignalOpenStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		switch (OPT)
		{
			case HAL_IOCTL_VEHICLE_SIGNAL_ILL_PLUS_READ:
				if ( PAR1 != 0)
				{
					*(int32*)PAR1 = gpio_get(ILL_PLUS_GPIO);
				}
				break;

			case HAL_IOCTL_VEHICLE_SIGNAL_DOOR_OPEN_READ:
				if ( PAR1 != 0)
				{
					*(int32*)PAR1 = is_door_det;
				}
				break;

			case HAL_IOCTL_VEHICLE_SIGNAL_TRUNK_OPEN_READ:
				if ( PAR1 != 0)
				{
					*(int32*)PAR1 = is_trunk_det;
				}
				break;

			case HAL_IOCTL_VEHICLE_SIGNAL_RCAM_READ:
				if ( PAR1 != 0)
				{
					lRet = HAL_ERR_NOT_SUPPORTED;
				}
				break;
			default:
				break;
		}
	}

	return lRet;
}
#endif
