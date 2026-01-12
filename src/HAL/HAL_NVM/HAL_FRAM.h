/****************************************************************************
 *   FileName    : HAL_FRAM.h
 *   Description : 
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

#ifndef __HAL_FRAM_H__
#define __HAL_FRAM_H__

#ifdef __GNU_C__
#define NOP_DELAY()	__asm__ ("nop")
#else
#define NOP_DELAY()	asm("nop")
#endif

#define FRAM_SPI_CH					GPSB_CH_2
/* FRAM Command */
#define FRAM_OP_CODE_WREN		0x06
#define FRAM_OP_CODE_WRDI			0x04
#define FRAM_OP_CODE_RDSR			0x05
#define FRAM_OP_CODE_WRSR		0x01
#define FRAM_OP_CODE_READ			0x03
#define FRAM_OP_CODE_WRITE		0x02
#define FRAM_OP_CODE_RDID			0x9F
#define FRAM_OP_CODE_FSTRD		0x0B

/* FRAM status register bit */
#define FRAM_STATUS_BP0			0x04
#define FRAM_STATUS_BP1			0x08
#define FRAM_STATUS_WPEN			0x80

/* Max address of FRAM 32kbytes */
#define FRAM_MAX_ADDRESS			0x7FFF

/* Operation Code size */
#define MAX_OPCODE_SIZE			0x20

/* DMA buffer size */
#define FRAM_SPI_DMA_BUF_SIZE		8

#define FRAM_BLOCK_SIZE			0x200
#define FRAM_BLOCK_COUNT			0x40
#define FRAM_TOTAL_SIZE				0x8000

typedef struct FRAM_INFO_TYPE
{
	uint32 blockSize;
	uint32 totalBlockCount;
	uint32 totalSize;
} FRAM_INFO;

/* FRAM error code */
enum
{
	FRAM_ERR_INITIALIZE_FAIL = -6,
	FRAM_ERR_WRITE_FAIL = -5,
	FRAM_ERR_READ_FAIL = -4,
	FRAM_ERR_CMD_FAIL = -3,
	FRAM_ERR_INVALID_ADDR = -2,
	FRAM_ERR_INVALID_LEN = -1,
	FRAM_ERR_NONE= 0,
};

extern int32 FRAM_Init(void);
extern int32 FRAM_WriteBytes(uint16 addr, const uint8 *data, int32 len);
extern int32 FRAM_ReadBytes(uint16 addr, uint8 *data, int32 len);
extern int32 FRAM_WriteProtect(void);
extern int32 FRAM_WriteUnProtect(void);
extern FRAM_INFO* FRAM_GetFRAMInfo(void);
extern void HAL_NVM_UnitTest(void);

#endif /* __HAL_NVM_H__ */

