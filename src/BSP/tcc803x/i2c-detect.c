/****************************************************************************
 *   FileName    : i2c-test.c
 *   Description : 
 ****************************************************************************
 *
 *   TCC Version 1.01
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
#include <bsp.h>
#include <osal.h>
#include <clock.h>
#include <app_cfg.h>
#include <bsp_int.h>

#include "reg_phys.h"
#include "tcc_ckc.h"
#include "debug.h"
#include "gpio.h"
#include "device_share_config.h"

#include "i2c.h"

//#define I2C_TEST_CODE //for QAC 

#ifdef I2C_TEST_CODE
#define I2C_TEST_EVT_FLAG_GRP_NAME "I2C Detect"

#define I2C_COMPLETE		0x00000001
#define I2C_NO_ACK			0x00000004

#define I2C_DETECT_DEF_SCL	100 /* in kHz */
int32 i2c_gpio[4][2] = { /* scl, sda */
	#if 0
	{TCC_GPB(21), TCC_GPB(22)},
	{TCC_GPB(21), TCC_GPB(22)},
	#endif
	{TCC_GPMA(29), TCC_GPMA(28)},
	{TCC_GPMA(29), TCC_GPMA(28)},
	{TCC_GPMA(29), TCC_GPMA(28)},
	{NULL, NULL}
};

void i2c_detect_cb (uint8 ch, uint32 event, void *arg)
{
	uint32	*evtgrp;
	uint32 flags;
	int32 ret;

	evtgrp = (uint32 *)arg;

	if(event != I2C_EVENT_XFER_COMPLETE) {
		flags = I2C_NO_ACK;
	} else {
		flags = I2C_COMPLETE;
	}

	ret = OSAL_SetEvent((*evtgrp), flags, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("+ %s ch %d OSFlagPost err %d\n", __func__, ch, ret);
	}
}

/* Scan the i2c bus from first addr to last addr */
void i2c_detect(uint8 ch, int32 first, int32 last, uint32 async, int32 rd_opt)
{
    int32 i, j, dummy;
    int32 ret, err;
	uint32	I2CTestEvtFlgGrpID;
	uint32 flags;
	
	
	/* Create and initialize event flag group */
	ret = OSAL_EventCreate(&I2CTestEvtFlgGrpID, I2C_TEST_EVT_FLAG_GRP_NAME, 0, 0);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("%s OSFlagCreate is failed err %d\n", __func__, ret);
		return;
	}

	ret = tcc_i2c_open(ch, i2c_gpio[ch][0], i2c_gpio[ch][1], I2C_DETECT_DEF_SCL, i2c_detect_cb, &I2CTestEvtFlgGrpID);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("%s ch %d open err %d\n",
			__func__, ch, ret);
		return;
	}

	I2C_DBG("############### I2C DETECT CH %d (%s)\n", ch, ((async != 0) ? "ASYNC" : "SYNC" ));

    dummy = 0;
    I2C_DBG("     0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f\n");
    for(i = 0; i < 128; i+=16) {
            I2C_DBG("%02x:  ", i);
            for(j = 0; j < 16; j++) {
                    if(((i+j) < first) || ((i+j) > last)) {
                            I2C_DBG("   ");
                            continue;
                    }

					if(rd_opt != 0) {
						//ret = tcc_i2c_xfer(ch, ((i+j) << 1), 0, BSP_NULL, 1, &dummy, 0x0, async);
                    	ret = tcc_i2c_xfer_w_cmd(ch, ((i+j) << 1), 1, &dummy, 0, BSP_NULL, 1, &dummy, 0x0, async);
					} else {
                    	//ret = tcc_i2c_xfer(ch, ((i+j) << 1), 1, &dummy, 0, BSP_NULL, 0x0, async);
                    	ret = tcc_i2c_xfer_w_cmd(ch, ((i+j) << 1), 1, &dummy, 0, BSP_NULL, 0, BSP_NULL, 0x0, async);
					}

					if(async != 0) {
						flags = OSAL_GetEvent (I2CTestEvtFlgGrpID, I2C_COMPLETE+I2C_NO_ACK, 500,
							             OSAL_EVENT_OPT_SET_ANY+OSAL_EVENT_OPT_CONSUME+OSAL_API_OPT_BLOCKING,&err, 0);
						if(err != OSAL_ERR_NONE) {
							I2C_DBG("%s ch %d get event err %d\n", __func__, ch, err);
						} else {
							if(flags == I2C_NO_ACK) {
	                            I2C_DBG("-- ");
							} else {
	                            I2C_DBG("%02x ", i+j);
							}
						}
					} else {
	                    if(ret != OSAL_ERR_NONE) {
	                            I2C_DBG("-- ");
	                    } else {
	                            I2C_DBG("%02x ", i+j);
	                    }
					}
            }
            I2C_DBG("\n");
    }

	ret = tcc_i2c_close(ch);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("%s ch %d close err %d\n",
			__func__, ch, ret);
		return;
	}

}
#if 1
#define PMIC_ADDR	(0x64)
#define PMIC_I2C_CH	(2)
static uint32	PMICEvtFlgGrpID;

int32 pmic_write(uint8 ch, uint8 cmd, uint8 val, uint8 async)
{
	int32 ret, err;
	uint8 data[2];
	uint32 flags;

	data[0] = cmd;
	data[1] = val;

	ret = tcc_i2c_xfer_w_cmd(ch, PMIC_ADDR, 1, &data[0], 1, &data[1], 0, BSP_NULL, 0x0, async);

	if(async != 0) {
		flags = OSAL_GetEvent (PMICEvtFlgGrpID, I2C_COMPLETE+I2C_NO_ACK, 500,
			             OSAL_EVENT_OPT_SET_ANY+OSAL_EVENT_OPT_CONSUME+OSAL_API_OPT_BLOCKING,&err, 0);
		if(err != OSAL_ERR_NONE) {
			I2C_DBG("%s ch %d get event err %d\n", __func__, ch, err);
		} else {
			if(flags == I2C_NO_ACK) {
                I2C_DBG("Receive NACK");
			} else {
			}
		}
	} else {
        if(ret != OSAL_ERR_NONE) {
                I2C_DBG("Receive NACK");
        } else {
        }
	}

	return ret;
}

int32 pmic_read(uint8 ch, uint8 cmd, uint8 *recv_data, uint8 async)
{
	int32 ret, err;
	uint8 data;
	uint32 flags;

	data = cmd;

	//ret = tcc_i2c_xfer_w_cmd(ch, PMIC_ADDR, 1, &data, 0, BSP_NULL, 1, recv_data, 0x0, async);
	ret = tcc_i2c_xfer_w_cmd(ch, PMIC_ADDR, 0, BSP_NULL, 1, &data, 1, recv_data, 0x0, async);

	if(async != 0) {
		flags = OSAL_GetEvent (PMICEvtFlgGrpID, I2C_COMPLETE+I2C_NO_ACK, 500,
			             OSAL_EVENT_OPT_SET_ANY+OSAL_EVENT_OPT_CONSUME+OSAL_API_OPT_BLOCKING,&err, 0);
		if(err != OSAL_ERR_NONE) {
			I2C_DBG("%s ch %d get event err %d\n", __func__, ch, err);
		} else {
			if(flags == I2C_NO_ACK) {
                I2C_DBG("Receive NACK");
			} else {
			}
		}
	} else {
        if(ret != OSAL_ERR_NONE) {
                I2C_DBG("Receive NACK");
        } else {
        }
	}

	return ret;
}

void pmic_test(void)
{
    int32 i, j, dummy;
    int32 ret, err;
	uint32 flags;
	uint8 ch, cmd, recv_data, val;

	ch = PMIC_I2C_CH;

	/* Create and initialize event flag group */
	ret = OSAL_EventCreate(&PMICEvtFlgGrpID, I2C_TEST_EVT_FLAG_GRP_NAME, 0, 0);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("%s OSFlagCreate is failed err %d\n", __func__, ret);
		return;
	}

	ret = tcc_i2c_open(ch, i2c_gpio[ch][0], i2c_gpio[ch][1], I2C_DETECT_DEF_SCL, i2c_detect_cb, &PMICEvtFlgGrpID);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("%s ch %d open err %d\n",
			__func__, ch, ret);
		return;
	}

	cmd = 0x36;
	val = 0x53;
	ret = pmic_write(ch, cmd, val, 0);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("write error\n");
	} else {
		I2C_DBG("wr sync : addr 0x%02x cmd 0x%02x val 0x%02x\n",
			(PMIC_ADDR >> 1), cmd, val);
	}

	cmd = 0x36;
	ret = pmic_read(ch, cmd, &recv_data, 0);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("read error\n");
	} else {
		I2C_DBG("rd sync : addr 0x%02x cmd 0x%02x recv 0x%02x\n",
			(PMIC_ADDR >> 1), cmd, recv_data);
	}

	cmd = 0x36;
	val = 0x24;
	ret = pmic_write(ch, cmd, val, 0);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("write error\n");
	} else {
		I2C_DBG("wr async : addr 0x%02x cmd 0x%02x val 0x%02x\n",
			(PMIC_ADDR >> 1), cmd, val);
	}

	cmd = 0x36;
	ret = pmic_read(ch, cmd, &recv_data, 1);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("read error\n");
	} else {
		I2C_DBG("rd async : addr 0x%02x cmd 0x%02x recv 0x%02x\n",
			(PMIC_ADDR >> 1), cmd, recv_data);
	}

	ret = tcc_i2c_close(ch);
	if(ret != OSAL_ERR_NONE) {
		I2C_DBG("%s ch %d close err %d\n",
			__func__, ch, ret);
		return;
	}

}
#endif
#endif
