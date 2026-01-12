/****************************************************************************
 *   FileName    : eeprom.c
 *   Description : eeprom I/O Driver
 ****************************************************************************
 *
 *   TCC Version 1.0
 *   Copyright (c) Telechips, Inc.
 *   ALL RIGHTS RESERVED
 ****************************************************************************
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
****************************************************************************/
#include <clock.h>
#include "tcc_ckc.h"

#include "eeprom.h"
#include "eeprom_gpio.h"

#ifdef  USE_EEPROM

#define	I2C_WADDR       0xA0
#define	I2C_RADDR       0xA1

#define HwI2C			((volatile I2C          *)(HwIOBUS   + 0x300000))
#define HwI2CCFG		((volatile I2CCFG       *)(HwIOBUS   + 0x3C0000))
#ifdef __GNU_C___
#define NOP_DELAY()	__asm__("nop")
#else 
#define NOP_DELAY()	asm("nop")
#endif
static void delay1u (uint32 n);
static uint32 IO_I2C_PortConfig(uint32 nCh);

static void delay1u (uint32 n)
{
	uint32 i;
	n = n * 500;
	for (i = 0; i < n; i++)
	{
		 NOP_DELAY();
	}
}

static void IO_I2C_Wait(void)
{
	while (!gpI2CM->uSTATUS.bSTATUS.IF)
	{
		// wait
	}
	gpI2CM->uCOMMAND.nCOMMAND = 1;
	
}

static void IO_I2C_Stop(void)
{
	uint32 i = 20;
	gpI2CM->uCOMMAND.nCOMMAND = 0x40;
	delay1u(i);
}

static void IO_I2C_Write(uint32 uDATA, uint32 uCMD)
{
	gpI2CM->nTXDATA = uDATA;
	gpI2CM->uCOMMAND.nCOMMAND = uCMD;
	IO_I2C_Wait();
}

static uint32 IO_I2C_ReadBYTE(uint32 last)
{
	if(last == 0) {
		gpI2CM->uCOMMAND.nCOMMAND = 0x20;
	} else {
		gpI2CM->uCOMMAND.nCOMMAND = 0x28;
	}

	IO_I2C_Wait();
	return (gpI2CM->nRXDATA);
}

uint32 IO_I2C_Read(uint32 last)
{
	uint32 i;
	union {
		uint32 nData;
		uint8 cData[4];
  	} uData;

	for ( i = 0 ; i < 4 ; i++ ) {
	  	uData.cData[i] = IO_I2C_ReadBYTE(last);
	}

	return (uData.nData);
}

static uint32 IO_I2C_PortConfig(uint32 nCh)
{
	uint32 nReg;
	uint32 ret;
	
   	if (nCh ==0 )//TCC8020 use port_00 only
	{							// port 02
   		nReg = HwGPIO->pGPA.uFNC.nReg[1];	// SDA : GPIO_A[15]
   		nReg &= ~(0xf0000000);
		nReg |= 0xf0000000;
   		HwGPIO->pGPA.uFNC.nReg[1] = nReg;

   		nReg = HwGPIO->pGPA.uFNC.nReg[2];	// SCL : GPIO_A[16]
   		nReg &= ~(0x0000000f);
		nReg |= 0x0000000f;
   		HwGPIO->pGPA.uFNC.nReg[2] = nReg;

		HwI2CCFG->uCHCFG0.bCHCFG0.CH0 = 0x0f10;// GPIO_A[15], GPIO_A[16]
		//HwI2CCFG->uCHCFG0.bCHCFG0.CH2 = 0; //PORT MUX RTL --> BLOCKING CODE
   	} else  {					// SubBoot1
   		nReg = HwGPIO->pGPG.uFNC.nReg[1];	// GPIO_G[11:10]
   		nReg &= ~(0x0000ff00);
		nReg |= 0x0000ff00;
   		HwGPIO->pGPG.uFNC.nReg[1] = nReg;

		HwI2CCFG->uCHCFG0.bCHCFG0.CH0 = 0xadae;// GPIO_G[10], GPIO_G[11]
   	}

	ret = tcc_set_peri((uint32)PERI_I2C0, ENABLE, (3*1000*1000));
	if(ret != 0) {
		return -1;
	}

	gpI2CM = &HwI2C->pCH0;		// Only Use Channel 0

	delay1u(50);

	return (1);
}

uint32 eeprom_init(void)
{
	uint32 ret;

	ret = IO_I2C_PortConfig(1);
	if(ret != 1) {
		return -1;
	}

	/* I2C configuration */
	gpI2CM->nPRESCALE = 1;		// I2C clock = 3.0MHz / 5 * (1+1) = 300kHz. */
	delay1u(10);
	gpI2CM->uCONTROL.nCONTROL = 0x80;

	/* Check if EEPROM exist */
	IO_I2C_Stop();
	IO_I2C_Write(I2C_WADDR, 0x90);
	IO_I2C_Stop();

	if (gpI2CM->uSTATUS.bSTATUS.RXACK == 1)
    {
		//printf("[%s]I2C init fail\n", __func__);
      	return -1;
    }

	return 0;
}

void eeprom_write(uint32 address, const uint8 *ucBuffer, uint32 write_size)
{
	uint32 	i;
	uint32	buffer_offset, write_address;
	uint8 		addr_high, addr_low;
	uint32 	len, romsize;

	romsize = write_size;
	buffer_offset = 0;
	write_address = address;

	while(romsize > 0) {

		if( romsize > 128) {
			len = 128;
		} else {
			len = romsize;
		}

		addr_high 	= (write_address >> 8) & 0xFF;
		addr_low 	= (write_address ) & 0xFF;

		IO_I2C_Write(I2C_WADDR, 0x90);
		IO_I2C_Write(addr_high, 0x10);
		IO_I2C_Write(addr_low, 0x10);

		for(i = 0; i < len; ++i){
			IO_I2C_Write((uint32)ucBuffer[0], 0x10);
			++ucBuffer;
		}

		IO_I2C_Stop();

		delay1u(200);
		romsize -= len;
		buffer_offset += len;
		write_address += len;
	}

	delay1u(20);
}

void eeprom_read(uint32 address, uint8 *ucBuffer, uint32 read_size)
{
	uint8 	addr_high, addr_low;
	uint32	last;
	
	addr_high	= (uint8)((address >> 8) & 0xFF);
	addr_low	= (uint8)((address ) & 0xFF);

	//=======================================================
	// Read
	//=======================================================
	IO_I2C_Write(I2C_WADDR, 0x90);
	IO_I2C_Write(addr_high, 0x10);
	IO_I2C_Write(addr_low, 0x10);

	delay1u(50);

	IO_I2C_Write(I2C_RADDR, 0x90);

	while (read_size > 0)
	{
		if(read_size == 1) {
			last = 1;
		} else {
			last = 0;
		}

		*ucBuffer = IO_I2C_ReadBYTE(last);
		++ucBuffer;
		read_size -= 1;
	}

	IO_I2C_Stop();
}
#endif
