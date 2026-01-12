/****************************************************************************
 *   FileName    : HAL_FRAM.c
 *   Description : HAL_FRAM device using FRAM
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
*    2017/04/05     0.1            created                      bskim
*******************************************************************************/
#include <types.h>
#include <osal.h>
#include <bsp.h>
#include "HAL_API.h"
#include "HAL_devices.h"
#include "HAL_NVM.h"
#include "HAL_FRAM.h"
#include "spi.h"
#include "gpio.h"
#include "reg_phys.h"
#include "debug.h"

#ifdef USE_HAL_NVM
#define USE_HAL_FRAM
#endif

#ifdef USE_HAL_FRAM

// define cs gpio of fram
#if (TCC_EVM_BD_VERSION < TCC803x_BD_VER_0_1)
#define FRAM_CS_GPIO TCC_GPK(6)
#elif (TCC_EVM_BD_VERSION == TCC803xPE_BD_VER_0_1)
#define FRAM_CS_GPIO TCC_GPMA(13)
#else
#define FRAM_CS_GPIO TCC_GPB(26)
#endif

/* Tx/Rx DMA buffer */
//static int8 dma_tx_buffer[FRAM_SPI_DMA_BUF_SIZE]; //warning. defined but not used
//static int8 dma_rx_buffer[FRAM_SPI_DMA_BUF_SIZE];//warning. defined but not used

#define GPIO_IEN_BASE (TCC_GPIO_BASE + 0x64)

static int32 FRAM_WREN(void);
static int32 FRAM_WRDI(void);
static int32 FRAM_RDSR(uint8 *st_reg);
static int32 FRAM_WRSR(uint8 st_reg);
static int32 FRAM_RDID(uint8 *data, int32 len);
static int32 FRAM_SetSpi_NonDma(uint8 ch, uint8 bpw, uint8 xfer_mode);
static void delay1us (uint32 n);


int32 FRAM_Init(void)
{
	int32 ret;
	uint32 i;
	uint8 fram_ID[4];

	//(void) FRAM_SetSpi_Dma();
	(void) FRAM_SetSpi_NonDma(FRAM_SPI_CH, 8, GPSB_XFER_MODE_WITHOUT_INTERRUPT);


	/* ready for start */
	for (i=0 ; i<200UL ; i++) {
		//tcc_spi_cs_high();
		(void) tcc_spi_master_activate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
	}

	OSAL_MemSet(fram_ID, 0, 4);

	ret = FRAM_RDID(fram_ID, 4);
	delay1us(10);

	if(ret == FRAM_ERR_NONE) {
		if((fram_ID[0] != 0x04) || (fram_ID[1] != 0x7F)) {  //FUJITSU - fram_ID[1:0] : Manufacturer ID, fram_ID[3:2] : Product ID
			ret = FRAM_ERR_INITIALIZE_FAIL;
		}

		(void)FRAM_WREN(); //Set Write Enable Latch
		delay1us(10);
	} else {
		ret = FRAM_ERR_INITIALIZE_FAIL;
	}

	return ret;
}

int32 FRAM_WriteBytes(uint16 addr, const uint8 *data, int32 len)
{
	uint8 opcode[MAX_OPCODE_SIZE+3];
	uint8 dummy[MAX_OPCODE_SIZE+3];
	int32 ret = FRAM_ERR_NONE;
	int32 lRet = OSAL_ERR_NONE;
	uint32 index = 0;
	int32 i;

	if (addr > FRAM_MAX_ADDRESS) {
		ret = FRAM_ERR_INVALID_ADDR;
	}

	if((len < 1) || (len >= MAX_OPCODE_SIZE) || (((addr + len) - 1) > FRAM_MAX_ADDRESS)) {
		ret = FRAM_ERR_INVALID_LEN;
	}

	if(ret == FRAM_ERR_NONE)
	{
		(void) FRAM_WREN();
		OSAL_MemSet(opcode, 0, MAX_OPCODE_SIZE+3);

		/* OP code */
		opcode[index] = FRAM_OP_CODE_WRITE;
		index++;
		opcode[index] = (uint8)(addr >> 8);
		index++;
		opcode[index] = (uint8)(addr & 0xff);
		index++;

		/* write data */
		OSAL_MemCopy(&opcode[index], data, len);
		(void) tcc_spi_master_activate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
		lRet = tcc_spi_master_xfer(FRAM_SPI_CH, opcode, dummy, len+index, GPSB_XFER_MODE_WITHOUT_INTERRUPT);
		(void) tcc_spi_master_deactivate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
		if(lRet == OSAL_ERR_NONE)
		{
			OSAL_MemSet(dummy, 0, MAX_OPCODE_SIZE+3);

			ret =  FRAM_ReadBytes(addr, dummy, len);
			if (ret != FRAM_ERR_NONE) {
				ret = FRAM_ERR_WRITE_FAIL;
			} else {
				for(i=0; i < len; i++) {
					if(data[i] != dummy[i]) {
						break;
					}
				}
				if(i != len) {
					ret = FRAM_ERR_WRITE_FAIL;
				}
			}
		}
		else
		{
			ret = FRAM_ERR_WRITE_FAIL;
		}
	}

	return ret;
}

int32 FRAM_ReadBytes(uint16 addr, uint8 *data, int32 len)
{
	uint8 opcode[MAX_OPCODE_SIZE+3];
	int32 ret = FRAM_ERR_NONE;
	//int32 lRet = OSAL_ERR_NONE; //Codesonar useless
	uint32 index = 0;

	if (addr > FRAM_MAX_ADDRESS) {
		ret = FRAM_ERR_INVALID_ADDR;
	}

	if((len < 1) || (len >= MAX_OPCODE_SIZE) || (((addr + len) - 1) > FRAM_MAX_ADDRESS)) {
		ret = FRAM_ERR_INVALID_LEN;
	}

	if(ret == FRAM_ERR_NONE)
	{
		OSAL_MemSet(opcode, 0, MAX_OPCODE_SIZE+3);

		/* OP code */
		opcode[index] = FRAM_OP_CODE_READ;
		index++;
		opcode[index] = (uint8)(addr >> 8);
		index++;
		opcode[index] = (uint8)(addr & 0xff);
		index++;

		/* read data */
		OSAL_MemSet(&opcode[index], 0, len);
		(void) tcc_spi_master_activate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
		ret = tcc_spi_master_xfer(FRAM_SPI_CH, opcode, data, len+index, GPSB_XFER_MODE_WITHOUT_INTERRUPT);
		(void) tcc_spi_master_deactivate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
		if(ret != OSAL_ERR_NONE) //CS : useless assignment
		{
			ret = FRAM_ERR_READ_FAIL;
		}

		OSAL_MemCopy(data, &data[index], len); //temporary routine
		data[len] = NULL;
	}

	return ret;
}

static int32 FRAM_WREN(void)
{
	uint8 opcode[MAX_OPCODE_SIZE];
	uint8 dummy[MAX_OPCODE_SIZE];
	int32 ret = FRAM_ERR_NONE;
	uint32 index = 0;

	OSAL_MemSet(opcode, 0, MAX_OPCODE_SIZE);
	OSAL_MemSet(dummy, 0, MAX_OPCODE_SIZE);

	opcode[index] = FRAM_OP_CODE_WREN;
	index++;
	(void) tcc_spi_master_activate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
	ret = tcc_spi_master_xfer(FRAM_SPI_CH, opcode, dummy, index, GPSB_XFER_MODE_WITHOUT_INTERRUPT);
	(void) tcc_spi_master_deactivate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
	if(ret != OSAL_ERR_NONE) {
		ret = FRAM_ERR_CMD_FAIL;
	}

	return ret;
}

static int32 FRAM_WRDI(void)
{
	uint8 opcode[MAX_OPCODE_SIZE];
	uint8 dummy[MAX_OPCODE_SIZE];
	int32 ret = FRAM_ERR_NONE;
	uint32 index = 0;

	OSAL_MemSet(opcode, 0, MAX_OPCODE_SIZE);
	OSAL_MemSet(dummy, 0, MAX_OPCODE_SIZE);

	opcode[index] = FRAM_OP_CODE_WRDI;
	index++;
	(void) tcc_spi_master_activate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
	ret = tcc_spi_master_xfer(FRAM_SPI_CH, opcode, dummy, index, GPSB_XFER_MODE_WITHOUT_INTERRUPT);
	(void) tcc_spi_master_deactivate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
	if(ret != OSAL_ERR_NONE) {
		ret = FRAM_ERR_CMD_FAIL;
	}

	return ret;
}

static int32 FRAM_RDSR(uint8 *st_reg)
{
	uint8 opcode[MAX_OPCODE_SIZE];
	uint8 dummy[MAX_OPCODE_SIZE];
	int32 ret = FRAM_ERR_NONE;
	uint32 index = 0;

	OSAL_MemSet(opcode, 0, MAX_OPCODE_SIZE);
	OSAL_MemSet(dummy, 0, MAX_OPCODE_SIZE);

	opcode[index] = FRAM_OP_CODE_RDSR;
	index++;
	opcode[index] = 0;
	index++;
	(void) tcc_spi_master_activate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
	ret = tcc_spi_master_xfer(FRAM_SPI_CH, opcode, dummy, index, GPSB_XFER_MODE_WITHOUT_INTERRUPT);
	(void) tcc_spi_master_deactivate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
	if(ret != OSAL_ERR_NONE) {
		ret = FRAM_ERR_CMD_FAIL;
	}

	*st_reg = dummy[1];

	return ret;
}

static int32 FRAM_WRSR(uint8 st_reg)
{
	uint8 opcode[MAX_OPCODE_SIZE];
	uint8 dummy[MAX_OPCODE_SIZE];
	int32 ret = FRAM_ERR_NONE;
	uint32 index = 0;

	OSAL_MemSet(opcode, 0, MAX_OPCODE_SIZE);
	OSAL_MemSet(dummy, 0, MAX_OPCODE_SIZE);

	opcode[index] = FRAM_OP_CODE_WRSR;
	index++;
	opcode[index] = st_reg;
	index++;
	(void) tcc_spi_master_activate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
	ret = tcc_spi_master_xfer(FRAM_SPI_CH, opcode, dummy, index, GPSB_XFER_MODE_WITHOUT_INTERRUPT);
	(void) tcc_spi_master_deactivate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
	if(ret != OSAL_ERR_NONE) {
		ret = FRAM_ERR_CMD_FAIL;
	}

	return ret;
}

static int32 FRAM_RDID(uint8 *data, int32 len)
{
	uint8 opcode[MAX_OPCODE_SIZE];
	int32 ret = FRAM_ERR_NONE;
	uint32 index = 0;

	if ((len < 1) || (len > 9)) {
		ret = FRAM_ERR_INVALID_LEN;
	}

	if(ret == FRAM_ERR_NONE)
	{
		OSAL_MemSet(opcode, 0, MAX_OPCODE_SIZE);

		/* OP code */
		opcode[index] = FRAM_OP_CODE_RDID;
		index++;

		/* Response */
		OSAL_MemSet(&opcode[index], 0, len);
		(void) tcc_spi_master_activate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
		ret = tcc_spi_master_xfer(FRAM_SPI_CH, opcode, data, len+index, GPSB_XFER_MODE_WITHOUT_INTERRUPT);
		(void) tcc_spi_master_deactivate_cs(FRAM_SPI_CH, FRAM_CS_GPIO, BSP_FALSE);
		if(ret != OSAL_ERR_NONE) {
			ret = FRAM_ERR_CMD_FAIL;
		}

		OSAL_MemCopy(data, &data[index], len); //temporary routine
	}

	return ret;
}

int32 FRAM_WriteProtect(void)
{
	int32 ret;

	ret = FRAM_WREN();
	if(ret == FRAM_ERR_NONE) {
		ret = FRAM_WRSR(0x0C);
	}

	return ret;
}

int32 FRAM_WriteUnProtect(void)
{
	int32 ret;

	ret = FRAM_WREN();
	if(ret == FRAM_ERR_NONE) {
		ret = FRAM_WRSR(0x00);
	}

	return ret;
}

#define SPI_EVT_FLAG_GRP_NAME	"SPI_Loop_test_Event_Group"
#define DMA_BUF_SIZE			256
#define SPI_TEST_NUM	128

static int32 FRAM_SetSpi_NonDma(uint8 ch, uint8 bpw, uint8 xfer_mode)
{
	int32 ret;
	//int32 data_size;//unused
	int32 gpio_sdi, gpio_sdo, gpio_sclk, gpio_cs;
	uint32	SPIEvtFlgGrpID;
	//uint32 tmp_cnt;//unused
	uint32 dma_buf_size;
	uint8 cs_high;
	uint32 priv[2];
	static uint8 tx_dma[DMA_BUF_SIZE], rx_dma[DMA_BUF_SIZE];

	cs_high = BSP_FALSE;

	dma_buf_size = DMA_BUF_SIZE;
	#if (TCC_EVM_BD_VERSION < TCC803x_BD_VER_0_1)
	gpio_sdi = TCC_GPK(8);
	gpio_sdo = TCC_GPK(7);
	gpio_sclk = TCC_GPK(5);
	gpio_cs = TCC_GPK(6);
    #elif (TCC_EVM_BD_VERSION == TCC803xPE_BD_VER_0_1)
    gpio_sdi = TCC_GPMA(15);
	gpio_sdo = TCC_GPMA(14);
	gpio_sclk = TCC_GPMA(12);
	gpio_cs = TCC_GPMA(13);
	#else
	gpio_sdi = TCC_GPB(28);
	gpio_sdo = TCC_GPB(27);
	gpio_sclk = TCC_GPB(25);
	gpio_cs = TCC_GPB(26);
	#endif
	ret = OSAL_ERR_NONE;
	//data_size = SPI_TEST_NUM;

	/* Create and initialize event flag group */
	ret = OSAL_EventCreate(&SPIEvtFlgGrpID, (const uint8 *)"SPI_Loop_test_Event_Group", 0, 0);
	if(ret != OSAL_ERR_NONE) {
		SPI_DBG("%s OSFlagCreate is failed err %d\n", __func__, ret);
		return ret;
	}

	priv[0] = SPIEvtFlgGrpID;
	priv[1] = gpio_cs;
	ret = tcc_spi_master_open(ch, gpio_sdo, gpio_sdi, gpio_sclk, tx_dma, rx_dma, dma_buf_size,
		0, (void *)priv);
	if(ret != OSAL_ERR_NONE) {
		SPI_DBG("%s ch %d open error ret %d\n", __func__, ch, ret);
		return ret;
	}

	ret = tcc_spi_master_set_speed(ch, 2*1000*1000);
	if(ret != OSAL_ERR_NONE) {
		SPI_DBG("%s ch %d setting speed error ret %d\n", __func__, ch, ret);
		return ret;
	}

	ret = tcc_spi_master_set_bpw(ch, bpw);
	if(ret != OSAL_ERR_NONE) {
		SPI_DBG("%s ch %d setting bpw error ret %d\n", __func__, ch, ret);
		return ret;
	}

	(void) tcc_spi_master_set_mode(ch, SPI_MODE_0);

	(void) tcc_spi_master_init_cs(ch, gpio_cs, cs_high);

	return ret;
}

static void delay1us (uint32 n)
{
	uint32 i;
	n = n * 500;
	for (i = 0; i < n; i++)
	{
		 NOP_DELAY();
	}
}

FRAM_INFO* FRAM_GetFRAMInfo(void)
{
	static FRAM_INFO FRAM_DeviceInfo =
	{
		FRAM_BLOCK_SIZE,		//block size
		FRAM_BLOCK_COUNT,	//block count
		FRAM_TOTAL_SIZE		//total size
	};

	return &FRAM_DeviceInfo;
}

void HAL_NVM_UnitTest(void)
{
	uint8 status;
	uint8 NVM_ID[4];
	//int32 ret = FRAM_ERR_NONE;

	uint8 txData[10] = {'H', 'e', 'l', 'l', 'o', 'W', 'o', 'r', 'l', 'd'};
	uint8 rxData[10];

	(void)FRAM_Init();//QAC

	OSAL_MemSet(rxData, 0, 10);

	(void)FRAM_WRDI(); //Reset Write Enable Latch
	delay1us(100);

	(void)FRAM_WRSR(0x00); //Write Status Register
	delay1us(100);

	(void)FRAM_WREN(); //Set Write Enable Latch
	delay1us(100);

	(void) FRAM_RDSR(&status); //Read status register
	delay1us(100);

	if ((status&0x02) != 0x00) {
		//ret = FRAM_ERR_CMD_FAIL; //warning. set but not used
	}

	OSAL_MemSet(NVM_ID, 0, 4);

	(void) FRAM_RDID(NVM_ID, 4);
	delay1us(100);

	if((NVM_ID[0] != 0x04) || (NVM_ID[1] != 0x7F) || (NVM_ID[2] != 0x05) || (NVM_ID[3] != 0x09)) {  //FUJITSU
		//ret = FRAM_ERR_CMD_FAIL;//warning. set but not used
	}

	(void) FRAM_WriteBytes(0, txData, 10);
	delay1us(100);

	(void) FRAM_ReadBytes(0, rxData, 10);
	delay1us(100);
}

#endif //USE_HAL_FRAM
