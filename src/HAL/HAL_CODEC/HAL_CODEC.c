/****************************************************************************
 *   FileName    : HAL_CODEC.c
 *   Description : HAL CODEC device using I2C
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

#include <types.h>
#include <HAL_API.h>
#include <HAL_devices.h>
#include "HAL_CODEC.h"
#include "i2c.h"
#include "gpio.h"
#include "bsp.h"

#ifdef USE_HAL_CODEC
#define HAL_CODEC_I2C_CHANNEL		(2)
#define HAL_CODEC_I2C_GPIO_SCL		(TCC_GPE(14))
#define HAL_CODEC_I2C_GPIO_SDA		(TCC_GPE(15))
#define HAL_CODEC_I2C_SCL_kHZ		(400)
#define HAL_CODEC_I2C_OPT			(0x0)
#define HAL_CODEC_I2C_SYNC			(0x0)

static Hal_CODECType HalCODEC_Main;
int32 CODEC_Open(uint32 OPTIONS)
{
	int32 lRet;
	lRet = HAL_OK;
	HalCODEC_Main.gCODECStatus = HAL_DEVICE_ST_NO_OPEN; //CS : Useless Assignment - Modify initial value

	if (OPTIONS  != NULL )
	{
		lRet = HAL_ERR_NOT_SUPPORTED;
	}
	else
	{
		HalCODEC_Main.gCODECOpenOptions  = OPTIONS;
		HalCODEC_Main.gCODECStatus = HAL_DEVICE_ST_OPENED;
		lRet = tcc_i2c_open(HAL_CODEC_I2C_CHANNEL,
			HAL_CODEC_I2C_GPIO_SDA,
			HAL_CODEC_I2C_GPIO_SCL,
			HAL_CODEC_I2C_SCL_kHZ,
			BSP_NULL,
			BSP_NULL);
		if(lRet != 0) {
			lRet = HAL_ERR_NOT_INITIALIZED;
		} else {
			lRet = HAL_OK;
		}
		// open driver
	}

	return lRet;
}

int32 CODEC_Read(uint8 *buff, uint32 size)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalCODEC_Main.gCODECStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		if ( buff !=0)
		{
			
		}
		else
		{
			lRet = HAL_ERR_BAD_PARAMETER;
		}
	}

	return lRet;
}

int32 CODEC_Write(const uint8 *buff, uint32 size)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalCODEC_Main.gCODECStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		if ( buff !=0)
		{
			
		}
		else
		{
			lRet = HAL_ERR_BAD_PARAMETER;
		}
	}

	return lRet;
}

int32 CODEC_Close(void)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalCODEC_Main.gCODECStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		lRet = tcc_i2c_close(HAL_CODEC_I2C_CHANNEL);
		if(lRet != 0) {
			lRet = HAL_ERR_RESOURCE_CRASH;
		} else {
			lRet = HAL_OK;
		}

		if (lRet == HAL_OK)
		{
			HalCODEC_Main.gCODECStatus = HAL_DEVICE_ST_NO_OPEN;
			//close driver
		}
	}

	return lRet;
}

int32 CODEC_Ioctl(uint32 OPT, void* PAR1, void* PAR2, void* PAR3, void* PAR4)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalCODEC_Main.gCODECStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		switch (OPT)
		{
			case HAL_IO_CODEC_READ:
				lRet = tcc_i2c_xfer(*(const uint32 *)PAR1, *(const uint8 *)PAR2, 0, 0,
					*(const uint8 *)PAR3, (uint8 *)PAR4, HAL_CODEC_I2C_OPT, HAL_CODEC_I2C_SYNC);
				break;
			case HAL_IO_CODEC_WRITE:
				lRet = tcc_i2c_xfer(*(const uint32 *)PAR1, *(const uint8 *)PAR2, *(const uint8 *)PAR3,
					(uint8 *)PAR4, 0, 0, HAL_CODEC_I2C_OPT, HAL_CODEC_I2C_SYNC);
				break;
			default:
				break;
		}
	}

	return lRet;
}
#endif
