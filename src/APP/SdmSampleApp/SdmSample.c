/****************************************************************************
 *   FileName    : SdmBypass.c
 *   Description : SDM Sample App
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
#include  <types.h>
#include "SdmSample.h"
#include "spi.h"
#include "osal.h"
/*
*********************************************************************************************************
*                                                 Defines
*********************************************************************************************************
*/

//#define SDM_DEBUG
#ifdef SDM_DEBUG
#include "debug.h"
#define SDM_DBG(fmt, args...) printf("[ SDM SAMPLE APP] " fmt, ## args)
#else
#define SDM_DBG(fmt, args...) do {} while(0)
#endif

#define SDM_SPI_DMA_BUF_SIZE		256
#define SDM_SPI_CH					GPSB_CH_3
#define SDM_SPI_MAX_WRITE_SIZE		128

/*
*********************************************************************************************************
*                                                 static variable
*********************************************************************************************************
*/
static uint8 gSdmDrvSpiRun = 0;
/*
*********************************************************************************************************
*                                                 static function
*********************************************************************************************************
*/
static uint8	SpiOpen(void);
static void		SpiClose(void);
static uint8	SDMRegLock(void);
static uint8	SDMRegUnLock(void);
static uint8	WriteSdmReg(uint32 uiAddr, const uint8 * pValue, uint32 uiSize);
/*
 *********************************************************************************************************
 *                                                 STATIC FUNCTION
*********************************************************************************************************
*/
static uint8 SpiOpen(void)  /* SWU-SDMD.019 */
{
	uint32 spi_speed_in_hz = 20*1000*1000;
	uint8 ucRet = SDM_ERR_NONE;
	int32 iRet = OSAL_ERR_NONE;

	iRet = tcc_spi_master_open(SDM_SPI_CH, 0, 0, 0, NULL, NULL, (uint32)SDM_SPI_DMA_BUF_SIZE, 0, (void *)NULL);
	if(iRet != OSAL_ERR_NONE)
	{
		SDM_DBG("%s ch %d open error ret %d\n", __func__, SDM_SPI_CH, iRet);
		ucRet = SDM_ERR_SPI_NOT_INIT;
	}
	else
	{
		iRet = tcc_spi_master_set_speed(SDM_SPI_CH, spi_speed_in_hz);
		if(iRet != OSAL_ERR_NONE)
		{
			SDM_DBG("%s ch %d setting speed error ret %d\n", __func__, SDM_SPI_CH, iRet);
			ucRet = SDM_ERR_SPI_NOT_INIT;
		}
		else
		{
			/* not working noswap mode
			iRet = tcc_spi_master_set_bpw_noswap(ch, bpw);
			*/
			iRet = tcc_spi_master_set_bpw(SDM_SPI_CH, 32);
			if(iRet != OSAL_ERR_NONE)
			{
				SDM_DBG("%s ch %d setting bpw error ret %d\n", __func__, SDM_SPI_CH, iRet);
				ucRet = SDM_ERR_SPI_NOT_INIT;
			}
			else
			{
				(void) tcc_spi_master_set_mode(SDM_SPI_CH, SPI_MODE_0);

				gSdmDrvSpiRun = 1;
				ucRet = SDM_ERR_NONE;
			}
		}
	}
	if(ucRet == SDM_ERR_SPI_NOT_INIT)
	{
		SpiClose();
	}
	return ucRet;
}

static void SpiClose(void)
{
	int32 iRet = OSAL_ERR_NONE;
	iRet = tcc_spi_master_close(SDM_SPI_CH);
	if(iRet == OSAL_ERR_NONE)
	{
		gSdmDrvSpiRun = 0;
	}
}

static uint8 WriteSdmReg(uint32 uiAddr, const uint8 * pValue, uint32 uiSize)
{
	uint32 uiAddr_temp = uiAddr;
	uint32 uiSize_temp = uiSize;
	uint8 opcode[SDM_SPI_MAX_WRITE_SIZE+16];
	uint8 dummy[SDM_SPI_MAX_WRITE_SIZE+16];
	uint8 ucRet = SDM_ERR_NONE;
	int32 iRet = OSAL_ERR_NONE;
	uint16 checksum = 0;
	uint32 index = 0;
	uint32 send_data_size = 4;
	uint32 i = 0;
	uint32 pos = 0;

	if(gSdmDrvSpiRun == 0)
	{
		SDM_DBG("%s] spi not opened\n",__func__);
		ucRet = SDM_ERR_SPI_NOT_INIT;
	}
	else if((pValue == NULL) || (uiSize == 0) || (uiAddr > SDM_MAX_ADDRESS) || ((uiAddr + uiSize ) > SDM_MAX_ADDRESS )|| ((uiSize % 4) != 0 ))
	{
		SDM_DBG("%s] Invalid param is invalid err,(addr x%x, Size %d)\n",__func__,uiAddr, uiSize);
		ucRet = SDM_ERR_INVALID_PARAM;
	}
	else
	{
		while(uiSize_temp > 0)
		{
			OSAL_MemSet(opcode, 0, SDM_SPI_MAX_WRITE_SIZE+6);

			/* OP code */
			opcode[index] = 0x02;
			index++;
			opcode[index] = (uint8)(uiAddr_temp >> 16);	/*MSB */
			index++;
			opcode[index] = (uint8)(uiAddr_temp >> 8);
			index++;
			opcode[index] = (uint8)(uiAddr_temp & 0xff);
			index++;
			if(uiSize_temp > SDM_SPI_MAX_WRITE_SIZE)
			{
				send_data_size = (uint8)(SDM_SPI_MAX_WRITE_SIZE);
			}
			else
			{
				send_data_size = (uint8)(uiSize_temp);
			}
			send_data_size = ((send_data_size + 3)/4)*4;

			opcode[index] = (uint8)(send_data_size -1);
			index++;
			/* write data */
			OSAL_MemCopy(&opcode[index], &pValue[pos], send_data_size);

			for(i = index; i < (send_data_size + index) ; i++)
			{
				checksum += opcode[i];
			}
			index += send_data_size;
			opcode[index] = (uint8)(checksum >> 8);	/*MSB */
			index++;
			opcode[index] = (uint8)(checksum & 0xff);
			index++;
			index = ((index +3)/4)*4;

			uiSize_temp -= send_data_size;

			//SDM_DBG("%s]2 uiAddr_temp x%x write index [%d] send_data_size %d\n",__func__,uiAddr_temp, index, send_data_size);

			iRet = tcc_spi_master_xfer(SDM_SPI_CH, opcode, dummy, index, GPSB_XFER_MODE_WITHOUT_INTERRUPT);
			uiAddr_temp += send_data_size;
			pos += send_data_size;
			index = 0;
			checksum = 0;

			if(iRet != OSAL_ERR_NONE)
			{
				SDM_DBG("%s] spi transfer err, (addr x%x, Size %d)\n",__func__,uiAddr, uiSize);
				ucRet = SDM_ERR_XFER_REG;
				break;
			}
		}
	}
	return ucRet;
}

static uint8 SDMRegLock(void)   /* SWU-SDMD.015 */
{
	uint8 ucRet = SDM_ERR_NONE;
	const uint8 sdm_lock[4] = {0xff, 0xff, 0xff, 0xff};

	ucRet = WriteSdmReg(SDM_VS_ADDR, sdm_lock, ARRAY_SIZE(sdm_lock));
	return ucRet;
}

static uint8 SDMRegUnLock(void)   /* SWU-SDMD.016 */
{
	uint8 ucRet = SDM_ERR_NONE;
	const uint8 sdm_unlock[4] = {0x1a, 0xcc, 0xe5, 0x51};

	ucRet = WriteSdmReg(SDM_VS_ADDR, sdm_unlock, ARRAY_SIZE(sdm_unlock));
	return ucRet;
}

uint8 SDMInit(void)
{
	uint8 ucRet = SDM_ERR_NONE;
	uint8 val[4] = {0,0,0,2}; /*DDI sel */
	uint8 val_tm_ctl4[4] = {0x07,0x80,0x00,0x00};
	uint8 val_tm_ctl6[4] = {0x02,0xd0,0x00,0x00};

	if(gSdmDrvSpiRun == 0)
	{
		ucRet = SpiOpen();
	}

	if( ucRet == SDM_ERR_NONE) //Codesonar : unused value ucRet
	{
		ucRet = SDMRegUnLock();
		if(ucRet == SDM_ERR_NONE)
		{
			(void)WriteSdmReg(0x820040, (const uint8*)val_tm_ctl4, 4);
			(void)WriteSdmReg(0x820048, (const uint8*)val_tm_ctl6, 4);
			(void)WriteSdmReg(0x10004c, (const uint8*)val, 4); //Codesonar : unused value - ucRet

			ucRet = SDMRegLock();
			SDM_DBG("SDMSetBypass\n");
			if(ucRet == SDM_ERR_NONE)
			{
				SpiClose();
			}
		}
	}
	return ucRet;
}
