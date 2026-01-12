/****************************************************************************
 *   FileName    : tcc_pmgpio.c
 *   Description : PMGPIO driver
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

#include <types.h>
#include <bsp.h> // for introducing NOP_DELAY : QAC
#include <bsp_int.h>

#include "tcc_pmgpio.h"
#include "tcc_timer.h"
#include "reg_phys.h"

#define PMGPIO_INTERRUPT_SRC		(INT_PMGPIO)
#define PMGPIO_TIMER_CH		1

static uint8 powerDownStatus = false; //current power down type

static uint8 setACCTimer = false; //set Timer to wait ACC power down
static uint8 setBUTimer = false; //set Timer to wait BU power down

static uint8 powerDownWaitMode = false; //wait : true, no wait : false
static uint32 powerDownWaitTime = 0;

/*static */
static int32 PMGPIO_WaitPowerDown(int32 dummy, void* pDummy);
static void PMGPIO_Interrupt_Handler(void *arg);
static void SetPowerDownStatus(uint8 status);

static void SetPowerDownStatus(uint8 status)
{
	powerDownStatus = status;
}

uint8 GetPowerDownStatus(void)
{
	return powerDownStatus;
}

void SetPowerDownWaitMode(uint8 mode, uint32 wait_time)
{
	powerDownWaitMode = mode;
	powerDownWaitTime = wait_time;
}

static int32 PMGPIO_WaitPowerDown(int32 dummy, void* pDummy)
{
	static uint32 cnt = 0;
	int32 ret = 0;

	if(setBUTimer == true) {
		if ((HwGPK_IRQST & Hw_BU_DET) == 0) {
			tcc_timer_disable(PMGPIO_TIMER_CH);
			cnt = 0;
			setBUTimer = false;
		} else {
			cnt++;
		}

		if (cnt > powerDownWaitTime) {
			HwGPK_IRQEN &= ~Hw_BU_DET;
			tcc_timer_disable(PMGPIO_TIMER_CH);
			SetPowerDownStatus(PM_PWRDN_BU_OFF);
		}
	}

	if(setACCTimer == true) {
		if ((HwGPK_IRQST & Hw_ACC_DET) == 0) {
			tcc_timer_disable(PMGPIO_TIMER_CH);
			cnt = 0;
			setACCTimer = false;
		} else {
			cnt++;
		}

		if (cnt > powerDownWaitTime) {
			HwGPK_IRQEN &= ~Hw_ACC_DET;
			tcc_timer_disable(PMGPIO_TIMER_CH);
			SetPowerDownStatus(PM_PWRDN_ACC_OFF);
		}
	}

	//(void) ret;
	//(void) dummy;
	//(void) pDummy;

	return ret;
}

static void PMGPIO_Interrupt_Handler(void *arg)
{
	if ((HwGPK_IRQST & Hw_BU_DET) != 0) { 		// BU_DET//MISRA-C:2004 Rule 13.2
		if(powerDownWaitMode == true)
		{
			HwGPK_IRQST |= Hw_BU_DET;
			if (setBUTimer == false)
			{
				(void) tcc_timer_enable(PMGPIO_TIMER_CH, 10000/* 10ms */, (timer_handler_t)PMGPIO_WaitPowerDown, 0);
				setBUTimer = true;
			}
		}
		else
		{
			HwGPK_IRQST |= Hw_BU_DET;
			PowerDown(Hw_BU_DET);
		}
	}

	if ((HwGPK_IRQST & Hw_ACC_DET) != 0) { 		//ACC_DET//MISRA-C:2004 Rule 13.2
		if(powerDownWaitMode == true)
		{
			HwGPK_IRQST |= Hw_ACC_DET;
			if (setACCTimer == false)
			{
				(void) tcc_timer_enable(PMGPIO_TIMER_CH, 10000/* 10ms */, (timer_handler_t)PMGPIO_WaitPowerDown, 0);
				setACCTimer = true;
			}
		}
		else
		{
			HwGPK_IRQST |= Hw_ACC_DET;
			PowerDown(Hw_ACC_DET);
		}
	}

	/* external source */
}

void SetPMGPIO_Interrupt_Handler(void)
{
	uint8 bool_ret;//MISRA-C:2004 Rule 16.10
	bool_ret = BSP_IntVectSet(PMGPIO_INTERRUPT_SRC, PRIORITY_NO_MEAN, INT_TYPE_LEVEL_HIGH, PMGPIO_Interrupt_Handler, 0);
	if ( bool_ret == 1)
	{
		BSP_IntSrcEn(PMGPIO_INTERRUPT_SRC);
	}
}

void EarlyWakeUp(void)
{
	// Initialize to PMGPIO interrupt register
	InitializePMGPIO(1);

	return;
}

void PowerDown(int32 mode)
{
	uint32 outputLowPort = 0, outputHighPort = 0, inputPort = 0, pullDownPort = 0, pullUpPort = 0;

	HwGPK_IRQEN &= ~(Hw_ACC_DET | Hw_BU_DET/* | external source */);  //Interrupt disable


	/* set wake-up event */
	HwPMGPIO_POL &= ~(Hw_ACC_DET/* | external source */);  //use HwPMGPIO_STR to control PCTL[1:0]
	HwPMGPIO_STR = (Hw_ACC_DET/* | external source */);  // Clear evnet status


	/* check ACC port - If ACC goes on and event is cleared and powered down after setting the wakeup event, system cannot wake up. */
	if ((HwPMGPIO_DAT & (Hw_ACC_DET/* | external source */)) != 0) {  //MISRA-C:2004 Rule 13.2
		HwGPK_IRQEN |= (Hw_ACC_DET | Hw_BU_DET/* | external source */);  // interrupt enable
		return;
	}

	/* clear PMGPIO(Alive GPIO) Port to reduce power leakage current on power down mode */
	/* Power leakage current must be checked on user's hardware environment */
	/********************************************
	Hw18	//CAN2_RX
	Hw17	//CAN2_TX
	Hw16	//CAN1_RX
	Hw15	//CAN1_TX
	Hw14	//CAN0_RX
	Hw13	//CAN0_TX
	Hw12	//TRUNK_OPEN_DET
	Hw11	//LIN_SLP
	Hw10	//LIN_RX
	Hw9		//LIN_TX
	Hw8		//CAN0_STB
	Hw7		//DOOR_OPEN_DET
	Hw6		//CAN0_INH
	Hw5		//EMG_WAKE_IN
	Hw4		//IGN_DET
	Hw3		//ACC_DET
	Hw2		//GPIO_K02
	Hw1		//BU_DET0
	Hw0		//GPIO_K00
	*********************************************/ //QAC

	HwPMGPIO_FS0 = HwZERO;  // GPIOK pin controlled by PMGPIO_DAT & PMGPIO_DOE

	inputPort = (Hw18 | Hw16 | Hw14 | Hw12 | Hw10 | Hw7 | Hw6 | Hw5 | Hw4 | Hw3 | Hw1 | Hw0);
	outputLowPort = (Hw17 | Hw15 | Hw13 | Hw11 | Hw9);
	outputHighPort = (Hw8 | Hw2);
	pullDownPort = (Hw18 | Hw16 | Hw12 | Hw10 | Hw7 | Hw6 | Hw4);
	pullUpPort = (Hw14);

	HwPMGPIO_DOE &= ~(inputPort);  // Set to input mode
	HwPMGPIO_DIE |= (inputPort);  // Enable to input mode

	HwPMGPIO_DOE |= (outputLowPort | outputHighPort);  // Set to output mode

	HwPMGPIO_DAT &= ~(outputLowPort);  // Set to low
	HwPMGPIO_DAT |= (outputHighPort);  // Set to high

	HwPMGPIO_PS |= (pullUpPort);  // Set to pull-up

	HwPMGPIO_PS &= ~(pullDownPort); // Set to pull-down

	HwPMGPIO_PE = (pullDownPort | pullUpPort);  // Set pull up/down enable

 	/* set PCTL */
	HwPMGPIO_FS0_H = ~(Hw_PCTL_1 | Hw_PCTL_0);  //0: PCTL[1:0] pin controlled by PMGPIO_DAT_H/DOE_H
	HwPMGPIO_DOE_H = (Hw_PCTL_1 | Hw_PCTL_0);  //PCTL[1:0] output

	if (mode == Hw_ACC_DET)
	{
		HwPMGPIO_CTL |= (PM_PWRDN_ACC_OFF<<24); //save power down reason for ACC OFF
	}

	HwPMGPIO_CTL |= Hw0;  //disable Latch
	HwPMGPIO_CTL |= Hw1;  //disable LVS

	HwPMGPIO_EE0 = (Hw_ACC_DET/* | external source */);  //Enabled pin can change PCTL[1] output from low to high

	HwPMGPIO_DAT_H = (~Hw_PCTL_1 | Hw_PCTL_0); // Power on state > PCTL[1] = HIGH , PCTL[0] = LOW

	while (1) {
		NOP_DELAY(); // Codesonar : Empty while Statement
	}

	return;
}

void InitializePMGPIO(int32 boot)
{
	if (boot != 0) { //MISRA-C:2004 Rule 13.2
		HwPMGPIO_FS0_H = ~(Hw_PCTL_1 | Hw_PCTL_0);  //0: PCTL[1:0] pin controlled by PMGPIO_DAT_H/DOE_H
		HwPMGPIO_DOE_H = (Hw_PCTL_1 | Hw_PCTL_0);  //PCTL[1:0] output
		HwPMGPIO_DAT_H = (Hw_PCTL_1 | ~Hw_PCTL_0); // Power on state > PCTL[1] = HIGH , PCTL[0] = LOW

		HwPMGPIO_CTL &= ~Hw0;  //enable Latch
		HwPMGPIO_CTL &= ~Hw1;  //enable LVS

		HwPMGPIO_FS0 = 0xFFFFFFFF;  //normal GPIOK port

		#if 0 //check the wake up source
		{
			uint32 rigingEvent = 0, fallingEvent;

			rigingEvent = HwPMGPIO_STR;
			fallingEvent = HwPMGPIO_STF;
			if((rigingEvent & Hw_ACC_DET) != 0)
			{
			    //wake up source is ACC
			}
			if((fallingEvent & Hw_ACC_DET) != 0)
			{
			    //wake up source is ACC
			}
		}
		#endif

	}
	else {
		HwPMGPIO_CTL |= Hw5;  //OFFCTL[1:0], Once PCTL[1:0] output change from high to low state, keep low until PRST# active

		HwPMGPIO_CTL &= ~(PM_PWRDN_ACC_OFF<<24); //Clear power down reason information

		//Set PMGPIO port
		HwPMGPIO_FS0 &= ~(Hw_ACC_DET|Hw_BU_DET/*|external source*/);  //GPIOK[1:0] pin controlled by PMGPIO_DAT/DOE
		HwPMGPIO_DOE &= ~(Hw_ACC_DET|Hw_BU_DET/*|external source*/);  //GPIOK[1:0] pin input

		//Clear Event
		HwPMGPIO_STR = 0xFFFFFFFF;
		HwPMGPIO_STF = 0xFFFFFFFF;

		//Set Interrupt
        HwGPK_IRQEN = 0UL; // interrupt disable
        HwGPK_FCK    |=  ((0x3<<16)|(0xF));
        HwGPK_FBP &= ~(Hw_ACC_DET|Hw_BU_DET/*|external source*/);  //enable interrupt source & filter
        HwGPK_IRQPOL |= (Hw_ACC_DET|Hw_BU_DET/*|external source*/);  //interrupt polarity inverted (when changed high->low)
        HwGPK_IRQTM0 |= (Hw_ACC_DET|Hw_BU_DET/*|external source*/); // 0: edge trigger    1: level trigger
        HwGPK_IRQST |= (Hw_ACC_DET|Hw_BU_DET/*|external source*/);  // clear interrupt
        HwGPK_IRQEN |= (Hw_ACC_DET | Hw_BU_DET/*|external source*/); // interrupt enable
    }

	return;
}

PM_PWRDN_TYPE checkBootReason(void)
{
	uint32 reg;
	uint32 rstStat0, rstStat1, rstStat2;
	//uint8 ret;// GHC Warning :  enumerated type mixed with another type
	PM_PWRDN_TYPE ret;

	rstStat0 = readl(RST_STS0);
	rstStat1 = readl(RST_STS1);
	rstStat2 = readl(RST_STS2);

	if((rstStat0 != 0) || (rstStat1 != 0) || (rstStat2 != 0))
	{
		ret = PM_PWRDN_WDT;  //watchdog reset
	}
	else
	{
		reg = readl(PMGPIO_CTL_REG);
		if((reg & 0xFF000000) == 0)
		{
			ret = PM_PWRDN_BU_OFF;  //BU OFF reset
		}
		else
		{
			ret = PM_PWRDN_ACC_OFF;  //ACC OFF reset
		}
	}

	return ret;
}


/**************************************
int32 PMIO_sel_config(uint32 mode, uint32 gpio, uint32 pmgp_dir)

- mode (gpio_11 is fixed to 1)
1 : GPIO_K
0 : PMGPIO

- gpio (gpio_11 is not able to be controlled)
range : 0~18

-pmgp_dir (pmgpio_11 is always output mode)
0 : input
1 : output

**************************************/
int32 PMIO_sel_config(uint32 mode, uint32 gpio, uint32 pmgp_dir)
{
	int32 ret=-1;

	if(gpio<19)
	{
		if(mode==1)
		{
			HwPMGPIO_FS0=(HwPMGPIO_FS0|(1<<gpio));
			return 0;
		}
		else if(mode==0)
		{
			if(pmgp_dir==0)
			{
				HwPMGPIO_DOE=(HwPMGPIO_DOE&~(1<<gpio));
			}
			else if(pmgp_dir==1)
			{
				HwPMGPIO_DOE=(HwPMGPIO_DOE|(1<<gpio));
			}
			else
			{
				; // Empty Statement
			}
			HwPMGPIO_FS0=(HwPMGPIO_FS0&~(1<<gpio));
			return 0;
		}
		else
		{
			; // Empty Statement
		}
	}

	return ret;
}


/**************************************
int32 PMIO_port_config(uint32 config)

- PEmode
0 : disable
1 : enable

- PEgpio
PMGPIO PULL Up/Down Enable. 0~18

- PSmode
0 : pull-down
1 : pull-up

- PSgpio
PMGPIO PULL Up/Down. 0~18

- CD0_mode
0 : setting '0' at CD0gpio
1 : setting '1' at CD0gpio

- CD1_mode
0 : setting '0' at CD1gpio
1 : setting '1' at CD1gpio

- CD0_gpio
PMGPIO Driver Strength0 0~18

- CD1_gpio
PMGPIO Driver Strength1 0~18

------------------------------------------
CD0_gpio | CD1_gpio |  description
    0    |     0    |  x1 Driving Strength
    0    |     1    |  x2 Driving Strength
    1    |     0    |  x4 Driving Strength
    1    |     1    |  x8 Driving Strength
------------------------------------------

uint32 config :
0000 0000 0000 0000 0000 0000 0000 0000
          ||     ||      ||     ||
          ||     ||      ||     |PSgpio
          ||     ||      ||     PSmode
          ||     ||      |PEgpio
          ||     ||      PEmode
          ||     |CD0gpio
          ||     CD0mode
          |CD1gpio
          CD1mode

**************************************/
int32 PMIO_port_config(uint32 config)
{

	//parsing parameter

	uint32 PE_mode=(config&(1<<11)>>11);
	uint32 PE_mask=0x1F<<6;
	uint32 PS_mode=(config&(1<<5)>>5);
	uint32 PS_mask=0x1F;
	uint32 PE_gpio=((config&PE_mask)>>6);
	uint32 PS_gpio=(config&PS_mask);

	uint32 CD0_mask=0x1F<<12;
	uint32 CD0_mode=(config&(1<<17)>>17);
	uint32 CD0_gpio=((config&CD0_mask)>>12);

	uint32 CD1_mask=0x1F<<18;
	uint32 CD1_mode=(config&(1<<23)>>23);
	uint32 CD1_gpio=((config&CD1_mask)>>18);

	//setting registers

	if(PE_mode==1)
	{
		HwGPIOK_PE |= 1<<PE_gpio;
	}
	else //if(PE_mode==0) // QAC : the result of this logical operation is always true
	{
		HwGPIOK_PE &= ~(1<<PE_gpio);
	}

	if(PS_mode==1)
	{
		HwGPIOK_PS |= 1<<PS_gpio;
	}
	else //if(PS_mode==0)// QAC : the result of this logical operation is always true
	{
		HwGPIOK_PS &= ~(1<<PS_gpio);
	}

	if(CD0_mode==1)
	{
		HwPMGPIO_CD0 |= 1<<CD0_gpio;
	}
	else //if(CD0_mode==0)// QAC : the result of this logical operation is always true
	{
		HwPMGPIO_CD0 &= ~(1<<CD0_gpio);
	}

	if(CD1_mode==1)
	{
		HwPMGPIO_CD1 |= 1<<CD1_gpio;
	}
	else //if(CD1_mode==0)// QAC : the result of this logical operation is always true
	{
		HwPMGPIO_CD1 &= ~(1<<CD1_gpio);
	}

	return 0; // qac : non-void return
}


/**************************************
int32 PMIO_GPK_f_read(uint32 gpio)
: Filtered GPIOK[15:0] input data.
The corresponding bit of GPK_FBP register
should be ??0?? (filter enabled)

- gpio
range : 0~15

**************************************/
int32 PMIO_GPK_f_read(uint32 gpio)
{
	int32 ret=-1;
	uint32 backup;
	uint32 f_val_mask=(1<<gpio);
	uint32 f_val;

	if(gpio<16)
	{
		backup=HwGPK_FBP;
		HwGPK_FBP &= ~(1<<gpio);
		f_val=HwGPK_FDAT&f_val_mask;
		HwGPK_FBP=backup;

		return f_val;
	}
	return ret;
}
