/****************************************************************************
 *   FileName    : HAL_SpeedInputCapture.c
 *   Description : HAL speed signal capture using TC_IC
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
#include "HAL_SpeedInputCapture.h"
#include "ictc.h"
#include <gpio.h>
#include <bsp.h>

#ifdef USE_HAL_SPEED_INPUT_CAPTURE
static Hal_SPEED_CAPTUREType HalSPEEDCAPTURE_Main;
#define SPEED_ICTC_CH	0

#define SPEED_ICTC_F_IN	189 //194-183 GPIO_H[11:00]
#define SPEED_INPUT_CAPTURE_GPIO_PORT_NUM		OSAL_BIT_06
#define SPEED_INPUT_CAPTURE_GPIO_DAT *(volatile uint32 *)0x14200400UL //H06
#define SPEED_INPUT_CAPTURE_GPIO_DOE *(volatile uint32 *)0x14200404UL
#define SPEED_INPUT_CAPTURE_GPIO_IEN *(volatile uint32 *)0x14200424UL
#define SPEED_INPUT_CAPTURE_GPIO_FN0 *(volatile uint32 *)0x14200430UL

#if (TCC_EVM_BD_VERSION == TCC803x_BD_VER_0_1)
#define SPEED_PWM_IPUT_GPIO TCC_GPMA(20)
#elif (TCC_EVM_BD_VERSION == TCC803xPE_BD_VER_0_1)
#define SPEED_PWM_IPUT_GPIO TCC_GPMA(01)
#else //v0.3
#define SPEED_PWM_IPUT_GPIO TCC_GPMA(20)
#endif

static void SPEEDCAPTURE_SetPort(void);
static void SPEEDCAPTURE_ICTC_cb(int32 ch, int32 period, int32 duty);

static void SPEEDCAPTURE_SetPort(void)
{
	(void)gpio_config(SPEED_PWM_IPUT_GPIO, (GPIO_FUNC(10) | GPIO_INPUT|GPIO_INPUTBUF_EN));

	//SPEED_INPUT_CAPTURE_GPIO_FN0 &= ~0x0F000000; //GPIO H 06
	//SPEED_INPUT_CAPTURE_GPIO_DOE &= ~(SPEED_INPUT_CAPTURE_GPIO_PORT_NUM);
	//SPEED_INPUT_CAPTURE_GPIO_IEN |= (SPEED_INPUT_CAPTURE_GPIO_PORT_NUM);
}

static void SPEEDCAPTURE_ICTC_cb(int32 ch, int32 period, int32 duty)
{
	#ifdef VSD_RECEIVER
	if ( ch == SPEED_ICTC_CH)
	{
		VSDR_ICTC_Speed_EventHandler(duty, period);
	}
	#endif
}

int32 SPEEDCAPTURE_Open(uint32 OPTIONS)
{
	int32 lRet;
	lRet = HAL_OK;
	//HalSPEEDCAPTURE_Main.gSPEEDCAPTUREStatus = HAL_DEVICE_ST_OPENED; // CS : Useless Assignment

	if (OPTIONS  != NULL )
	{
		lRet = HAL_ERR_NOT_SUPPORTED;
	}
	else
	{
		uint32 gfb_port_num;
		HalSPEEDCAPTURE_Main.gSPEEDCAPTUREOpenOptions  = OPTIONS;
		HalSPEEDCAPTURE_Main.gSPEEDCAPTUREStatus = HAL_DEVICE_ST_OPENED;
		// open driver
		SPEEDCAPTURE_SetPort();
		ictc_set_callback(SPEED_ICTC_CH, SPEEDCAPTURE_ICTC_cb);

		#if defined(TCC803x)
		gfb_port_num = gpio_to_num(SPEED_PWM_IPUT_GPIO);
		#endif
		ictc_set_port(SPEED_ICTC_CH, gfb_port_num);		// set f_in_sel
		(void) ictc_set_clk(SPEED_ICTC_CH, 2);					// set clk

		ictc_set_to_vl(SPEED_ICTC_CH, 0x00ffffff);
		ictc_set_redge_vl(SPEED_ICTC_CH, 0x00000100);
		ictc_set_fedge_vl(SPEED_ICTC_CH, 0x00000100);
		ictc_set_prd_rnd_vl(SPEED_ICTC_CH, 0xffffff00);
		ictc_set_dt_rnd_vl(SPEED_ICTC_CH, 0xffffff00);

		ictc_set_interrupt( SPEED_ICTC_CH,
							FLT_CNT_FULL_IRQ |
							//TO_CNT_FULL_IRQ |
							FEDGE_CNT_FULL_IRQ |
							CMP_DT_ERR_IRQ |
							CMP_PRD_ERR_IRQ |
							PD_CMP_CNT_FULL_IRQ
							);
		ictc_set_prd_rnd_vl(SPEED_ICTC_CH, 0x0);
		ictc_set_dt_rnd_vl(SPEED_ICTC_CH, 0x0);
		ictc_set_filter_fmode(SPEED_ICTC_CH, 3);
		ictc_set_filter_rmode(SPEED_ICTC_CH, 3);
		ictc_start(SPEED_ICTC_CH);
	}

	return lRet;
}


int32 SPEEDCAPTURE_Read(uint8 *buff, uint32 size)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalSPEEDCAPTURE_Main.gSPEEDCAPTUREStatus != HAL_DEVICE_ST_OPENED )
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
int32 SPEEDCAPTURE_Close(void)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalSPEEDCAPTURE_Main.gSPEEDCAPTUREStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		//if (lRet == HAL_OK) // CS : Redundant Condition
		//{
			HalSPEEDCAPTURE_Main.gSPEEDCAPTUREStatus = HAL_DEVICE_ST_NO_OPEN;
			//close driver
		//}
	}

	return lRet;
}

int32 SPEEDCAPTURE_Ioctl(uint32 OPT,   void* PAR1,  void* PAR2, void* PAR3, void* PAR4)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalSPEEDCAPTURE_Main.gSPEEDCAPTUREStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		switch (OPT)
		{
			case HAL_IO_SPEED_CAPTURE_GET_PREIOD:
				if(PAR1 !=0)
				{
					uint32 * retPtr;
					retPtr = (uint32 *)PAR1;
					*retPtr =  ictc_get_period_pvl_count(SPEED_ICTC_CH);
				}
				break;
			case HAL_IO_SPEED_CAPTURE_GET_DUTY:
				if(PAR1 !=0)
				{
					uint32 * retPtr;
					retPtr = (uint32 *)PAR1;
					*retPtr =  ictc_get_duty_pvl_count(SPEED_ICTC_CH);
				}
				break;
			case HAL_IO_SPEED_CAPTURE_GET_FREQ:
				if(PAR1 !=0)
				{
					uint32 * retPtr;
					uint32 freq_count, period_ns, divider =8, period_tick;
					retPtr = (uint32 *)PAR1;
					period_tick= ictc_get_period_pvl_count(SPEED_ICTC_CH);
					period_ns =  (1000000000/(12000000/divider))* period_tick; // (ns/(12Mhz/div))*period tick. 12Mhz setting in ictc_set_clk function.
					freq_count = 1000000000/period_ns;

					*retPtr =  freq_count;
				}
				break;

			default:
				break;
		}
	}

	return lRet;
}
#endif
