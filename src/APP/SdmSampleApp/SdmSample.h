/****************************************************************************
 *   FileName    : SdmSample.h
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

#ifndef __SDM___H__
#define __SDM___H__
#include <reg_phys.h>

/* For testing function */
/********************************************************************************************************
*                                                 DEFINES
********************************************************************************************************/
#define SDM_CLK_ADDR        0x0
#define SDM_CONF_ADDR       0x100000
#define SDM_VS_ADDR         0x820000
#define SDM_TT_DATA_ADDR    0x800000
#define SDM_TT_HEAD_ADDR    0x820200
#define SDM_AS_ADDR         0x900000
#define SDM_MAX_ADDRESS     0x910000

/********************************************************************************************************
*                                                 ENUMS
********************************************************************************************************/
typedef enum{
	SDM_ERR_NONE = 0,
	SDM_ERR_MUXSRC,
	SDM_ERR_INVALID_PARAM,
	SDM_ERR_SPI_NOT_INIT,
	SDM_ERR_XFER_REG,
	SDM_ERR_CONF_REG_CHECKFAIL,
	SDM_ERR_HISTOGRAM_NOT_READY,
	SDM_ERR_DIFF_FROM_REF,
	SDM_ERR_FROM_FMUSET,
	SDM_ERR_FROM_MBOXSET,
	SDM_ERR_SEQ_EXEC,
	SDM_ERR_HIGH_PRI_OCCUPIED_RES,
	SDM_ERR_UNKNOWN,
	SDM_DO_NOTHING,
}SDM_ERR_TYPES;


/*
*********************************************************************************************************
*                                                 EXTERNS
*********************************************************************************************************
*/

/*Common Func*/
extern uint8 SDMInit(void);
#endif //__SDM___H__
