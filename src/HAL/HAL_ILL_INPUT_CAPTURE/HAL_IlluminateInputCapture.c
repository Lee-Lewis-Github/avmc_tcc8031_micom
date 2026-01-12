/****************************************************************************
 *   FileName    : HAL_IlluminateInputCapture.c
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
*    2016/10/31     0.1            created                      hskim
*******************************************************************************/
#include <types.h>
#include <osal.h>
#include "HAL_API.h"
#include "HAL_devices.h"
#include "HAL_IlluminateInputCapture.h"
#include "ictc.h"
#include "app_cfg.h"
#include <gpio.h>
#include "bsp.h"

#ifdef USE_HAL_ILL_INPUT_CAPTURE
static Hal_ILLCAPTURE_Type HalILLCAPTURE_Main;

#define ILL_ICTC_CH	1
#if 1 // B 27
#define ILL_ICTC_F_IN	(17 + 27)//46-17 GPIO_B[29:00]

#define ILL_INPUT_CAPTURE_GPIO_PORT_NUM		OSAL_BIT_27
#define ILL_INPUT_CAPTURE_GPIO_DOE *(volatile uint32 *)0x14200044UL
#define ILL_INPUT_CAPTURE_GPIO_IEN *(volatile uint32 *)0x14200064UL
#define ILL_INPUT_CAPTURE_GPIO_FN3 *(volatile uint32 *)0x1420007CUL
#else // F23
#define ILL_ICTC_F_IN	(131 + 23) //162-131GPIO_F[31:00]
#define ILL_INPUT_CAPTURE_GPIO_PORT_NUM		DEF_BIT_23
#define ILL_INPUT_CAPTURE_GPIO_DAT *(volatile uint32 *)0x14200140UL //GPA 27
#define ILL_INPUT_CAPTURE_GPIO_DOE *(volatile uint32 *)0x14200044UL
#define ILL_INPUT_CAPTURE_GPIO_IEN *(volatile uint32 *)0x14200264UL
#define ILL_INPUT_CAPTURE_GPIO_FN3 *(volatile uint32 *)0x1420007CUL
#endif

// define illuminatin pwm intput port
#if (TCC_EVM_BD_VERSION == TCC803x_BD_VER_0_1)
#define ILL_PWM_IPUT_GPIO TCC_GPMA(17)
#elif (TCC_EVM_BD_VERSION == TCC803xPE_BD_VER_0_1)
#define ILL_PWM_IPUT_GPIO TCC_GPMA(21)
#else //v0.3
#define ILL_PWM_IPUT_GPIO TCC_GPMA(17)
#endif

static void ILLCAPTURE_SetPort(void);
static void ILLCAPTURE_ICTC_cb(int32 ch, int32 period, int32 duty);

static void ILLCAPTURE_SetPort(void)
{
	(void)gpio_config(ILL_PWM_IPUT_GPIO, GPIO_FUNC(10) | GPIO_INPUT|GPIO_INPUTBUF_EN);
	//ILL_INPUT_CAPTURE_GPIO_FN3 &= ~0x0000F000; //GPB 27
	//ILL_INPUT_CAPTURE_GPIO_DOE &= ~(ILL_INPUT_CAPTURE_GPIO_PORT_NUM);
	//ILL_INPUT_CAPTURE_GPIO_IEN |= (ILL_INPUT_CAPTURE_GPIO_PORT_NUM);
}

static void ILLCAPTURE_ICTC_cb(int32 ch, int32 period, int32 duty)
{
	#ifdef VSD_RECEIVER
	if ( ch == ILL_ICTC_CH)
	{
		VSDR_ICTC_ILL_EventHandler(duty, period);
	}
	#endif

}
int32  ILLCAPTURE_Open(uint32 OPTIONS)
{
	int32 lRet;
	lRet = HAL_OK;
	//HalILLCAPTURE_Main.gILLCAPTUREStatus = HAL_DEVICE_ST_OPENED; : CS : Useless Assignment

	if (OPTIONS  != NULL )
	{
		lRet = HAL_ERR_NOT_SUPPORTED;
	}
	else
	{
		uint32 gfb_port_num;
		HalILLCAPTURE_Main.gILLCAPTUREOpenOptions  = OPTIONS;
		HalILLCAPTURE_Main.gILLCAPTUREStatus = HAL_DEVICE_ST_OPENED;
		// open driver
		ILLCAPTURE_SetPort();
		ictc_set_callback(ILL_ICTC_CH, ILLCAPTURE_ICTC_cb);

		gfb_port_num = gpio_to_num(ILL_PWM_IPUT_GPIO);

		ictc_set_port(ILL_ICTC_CH, gfb_port_num);		// set f_in_sel
		(void) ictc_set_clk(ILL_ICTC_CH, 2);					// set clk

		ictc_set_to_vl(ILL_ICTC_CH, 0x00ffffff);
		ictc_set_redge_vl(ILL_ICTC_CH, 0x00000100);
		ictc_set_fedge_vl(ILL_ICTC_CH, 0x00000100);
		ictc_set_prd_rnd_vl(ILL_ICTC_CH, 0xffffff00);
		ictc_set_dt_rnd_vl(ILL_ICTC_CH, 0xffffff00);

		ictc_set_interrupt( ILL_ICTC_CH,
							FLT_CNT_FULL_IRQ |
							//TO_CNT_FULL_IRQ |
							FEDGE_CNT_FULL_IRQ |
							CMP_DT_ERR_IRQ |
							CMP_PRD_ERR_IRQ |
							PD_CMP_CNT_FULL_IRQ
							);
		ictc_set_prd_rnd_vl(ILL_ICTC_CH, 0x0);
		ictc_set_dt_rnd_vl(ILL_ICTC_CH, 0x0);
		ictc_set_filter_fmode(ILL_ICTC_CH, 3);
		ictc_set_filter_rmode(ILL_ICTC_CH, 3);
		ictc_start(ILL_ICTC_CH);
	}

	return lRet;
}

int32  ILLCAPTURE_Read(uint8 *buff, uint32 size)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalILLCAPTURE_Main.gILLCAPTUREStatus != HAL_DEVICE_ST_OPENED )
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

int32  ILLCAPTURE_Write(const uint8 *buff, uint32 size)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalILLCAPTURE_Main.gILLCAPTUREStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{

	}

	return lRet;
}

int32  ILLCAPTURE_Close(void)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalILLCAPTURE_Main.gILLCAPTUREStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		//if (lRet == HAL_OK) //CS : Redundant Condition
		//{
			HalILLCAPTURE_Main.gILLCAPTUREStatus = HAL_DEVICE_ST_NO_OPEN;
			//close driver
		//}
	}

	return lRet;
}

int32  ILLCAPTURE_Ioctl(uint32 OPT,  void* PAR1,  void* PAR2, void* PAR3, void* PAR4)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalILLCAPTURE_Main.gILLCAPTUREStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		switch (OPT)
		{
			case HAL_IO_ILL_CAPTURE_GET_PREIOD:
				if(PAR1 !=0)
				{
					uint32 * retPtr;
					retPtr = (uint32 *)PAR1;
					*retPtr =  ictc_get_period_pvl_count(ILL_ICTC_CH);
				}
				break;
			case HAL_IO_ILL_CAPTURE_GET_DUTY:
				if(PAR1 !=0)
				{
					uint32 * retPtr;
					retPtr = (uint32 *)PAR1;
					*retPtr =  ictc_get_duty_pvl_count(ILL_ICTC_CH);
				}
				break;
			default:
				break;
		}
	}

	return lRet;
}
#endif
