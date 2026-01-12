/****************************************************************************
 *   FileName    : spi-test.c
 *   Description : Telechips TCC803x SPI Master driver test example code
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
//#define SPI_TEST_CODE
#ifdef SPI_TEST_CODE

#include <types.h>
#include <clock.h>
#include <app_cfg.h>
#include <osal.h> 
 
#include "reg_phys.h"
#include "tcc_ckc.h"
#include "debug.h"
#include "gpio.h" 
#include "spi.h"

#if 0
#define SPITESTDBG(fmt, args...)	printf(fmt, ## args)
#else
#define SPITESTDBG(fmt, args...)	do {} while(0)
#endif

/* Dump data of array */
static void DumpHex(const void* data, size_t size) {
    int8 ascii[17];
    size_t i, j;
    ascii[16]  = '\0';
    for (i  = 0; i  < size;  ++i) {
        SPITESTDBG("%02X ", ((uint8*)data)[i]);
        if (((uint8*)data)[i]  >= ' '  && ((uint8*)data)[i]  <= '~') {
            ascii[i % 16]  = ((uint8*)data)[i];
        } else {
            ascii[i % 16]  = '.';
        }
        if ((i +1) % 8  == 0  || i +1  == size) {
            SPITESTDBG(" ");
            if ((i +1) % 16  == 0) {
                SPITESTDBG("|  %s \n", ascii);
            } else if (i +1  == size) {
                ascii[(i +1) % 16]  = '\0';
                if ((i +1) % 16  <= 8) {
                    SPITESTDBG(" ");
                }
                for (j  = (i +1) % 16; j  < 16;  ++j) {
                    SPITESTDBG("   ");
                }
                SPITESTDBG("|  %s \n", ascii);
            }
        }
    }
}

static void delay1us (uint32 n)
{
	uint32 i;
	n = n * 500;
	for (i = 0; i < n; i++)
	{
		 asm("nop");
	}
}

static void tcc_spi_master_loop_test_cb(uint8 ch, int32 event, void *arg)
{
	int32 ret;
	uint32 *priv = (uint32 *)(arg);
	uint32	SPIEvtFlgGrpID, gpio_cs;
	uint32 flags;
	uint8 xfer_mode;

	SPIEvtFlgGrpID = priv[0];
	gpio_cs = priv[1];
	xfer_mode = priv[2];

	if(event == 0) {
		if((xfer_mode & GPSB_XFER_MODE_WITHOUT_CTF) == 0) {
			tcc_spi_master_deactivate_cs(ch, gpio_cs, BSP_FALSE);
		}

		flags = (0x1 << ch);
		SPITESTDBG("Receive event of spi master (ch %d evnet %d)\n", ch, event);
		ret = OSAL_SetEvent(SPIEvtFlgGrpID, flags, OSAL_EVENT_SET_OPT_FLAG_SET, 0);
		if(ret != OSAL_ERR_NONE) {
			SPITESTDBG("+ %s ch %d OSFlagPost err %d\n", __func__, ch, ret);
		} else {
			SPITESTDBG("+ %s ch %d OSFlagPost ret %d\n", __func__, ch, ret);
		}
	} else {
		SPITESTDBG("+ %s ch %d error 0x%x\n", __func__, ch, event);
	}
}

#define SPI_TEST_NUM          256
#define SPI_EVT_FLAG_GRP_NAME "SPI_Loop_test_Event_Group"
#define DMA_BUF_SIZE          1024
#define SPI_TEST_BUF_SIZE     1024
static uint8 tx[SPI_TEST_BUF_SIZE], rx[SPI_TEST_BUF_SIZE];
static uint32 tx_dma, rx_dma;
int32 tcc_spi_master_loop_test(uint8 ch, uint8 bpw, uint8 _xfer_mode, uint32 _speed)
{
	int32 ret, i, cnt, err;
	int32 data_size;
	int32 gpio_sdi, gpio_sdo, gpio_sclk, gpio_cs;
	uint32 SPIEvtFlgGrpID;
	uint32 tmp_cnt;
	uint32 dma_buf_size;
	uint8 cs_high;
	uint32 priv[3], speed;
	uint8 xfer_mode;

	xfer_mode = _xfer_mode;
	speed = _speed;

	cs_high = BSP_FALSE;

	dma_buf_size = DMA_BUF_SIZE;

	gpio_sclk = TCC_GPG(7);
	gpio_cs   = TCC_GPG(8);
	gpio_sdo  = TCC_GPG(9);
	gpio_sdi  = TCC_GPG(10);

	ret = OSAL_ERR_NONE;
	data_size = SPI_TEST_BUF_SIZE;

	SPITESTDBG("\n########### %s start bpw %d xfer mode 0x%02X ###########\n",
		__func__, bpw, xfer_mode);
	SPITESTDBG("tx: 0x%08X\n", tx);
	SPITESTDBG("rx: 0x%08X\n", rx);
	/* Create and initialize event flag group */
	ret = OSAL_EventCreate(&SPIEvtFlgGrpID, (const uint8*)SPI_EVT_FLAG_GRP_NAME, 0, 0);
	if(ret != OSAL_ERR_NONE) {
		SPI_DBG("%s OSFlagCreate is failed err %d\n", __func__, ret);
		return ret;
	}

	priv[0] = SPIEvtFlgGrpID;
	priv[1] = gpio_cs;
	priv[2] = xfer_mode;
	if (_xfer_mode & GPSB_XFER_MODE_DMA) {
		tx_dma = mem_get_dma_base();
		rx_dma = tx_dma + dma_buf_size;
		SPITESTDBG("tx_dma: 0x%08X\n", tx_dma);
		SPITESTDBG("rx_dma: 0x%08X\n", rx_dma);
	}
	if(rx_dma == BSP_NULL) {
		SPITESTDBG("%s only tx transfer test\n", __func__);
	}
	ret = tcc_spi_master_open(ch, gpio_sdo, gpio_sdi, gpio_sclk, (void *)tx_dma, (void *)rx_dma, dma_buf_size,
		tcc_spi_master_loop_test_cb, (void *)priv);
	if(ret != OSAL_ERR_NONE) {
		SPITESTDBG("%s ch %d open error ret %d\n", __func__, ch, ret);
		return ret;
	}

	ret = tcc_spi_master_set_speed(ch, speed);
	if(ret != OSAL_ERR_NONE) {
		SPITESTDBG("%s ch %d setting speed error ret %d\n", __func__, ch, ret);
		return ret;
	}

	ret = tcc_spi_master_set_bpw(ch, bpw);
	if(ret != OSAL_ERR_NONE) {
		SPITESTDBG("%s ch %d setting bpw error ret %d\n", __func__, ch, ret);
		return ret;
	}

	tcc_spi_master_set_mode(ch, SPI_LOOP);

	if((xfer_mode & GPSB_XFER_MODE_WITHOUT_CTF) != 0) {
		tcc_spi_master_alloc_cs(ch, gpio_cs);
	} else {
		tcc_spi_master_dealloc_cs(ch);
		tcc_spi_master_init_cs(ch, gpio_cs, cs_high);
	}

	OSAL_MemSet(tx, 0, data_size);

	for(i=0;i<data_size;i++) {
		tx[i] = (i + 1) & 0xFF;
	}

	tmp_cnt = 0;

	while(1) {
		OSAL_MemSet(rx, 0xFF, data_size);

		if((xfer_mode & GPSB_XFER_MODE_WITHOUT_CTF) == 0) {
			tcc_spi_master_activate_cs(ch, gpio_cs, cs_high);
		}
		ret = tcc_spi_master_xfer(ch, tx, rx, data_size, xfer_mode);
		if(ret != OSAL_ERR_NONE) {
			SPITESTDBG("%s ch %d xfer error ret %d\n", __func__, ch, ret);
			return ret;
		}

		if((xfer_mode & GPSB_XFER_MODE_WITH_INTERRUPT) != 0) {
			uint32 flags;
			/* Set flag */
			flags = (0x1 << ch);

			ret = OSAL_GetEvent(SPIEvtFlgGrpID, flags, 500, (OSAL_EVENT_OPT_SET_ALL|OSAL_EVENT_OPT_CONSUME|OSAL_API_OPT_BLOCKING), &err, 0);
			if(err != OSAL_ERR_NONE) {
				SPITESTDBG("%s ch %d dma intr mode err %d\n", __func__, ch, err);
			} else {
				if((ret & flags) != 0) {
					SPITESTDBG("%s ch %d dma intr occur\n", __func__, ch);
					ret=OSAL_SetEvent(SPIEvtFlgGrpID, flags, OSAL_EVENT_SET_OPT_FLAG_CLR, 0);
					if(ret!=OSAL_ERR_NONE){
						SPITESTDBG("%s EventSetBits Not Clear\n", __func__);
					}
				}
			}
		} else {
			if((xfer_mode & GPSB_XFER_MODE_WITHOUT_CTF) == 0) {
				tcc_spi_master_deactivate_cs(ch, gpio_cs, cs_high);
			}
		}
		cnt = 0;
		for(i=0;i<data_size;i++) {
			if(tx[i] != rx[i]) {
				cnt++;
			}
		}
		if(cnt != 0) {
			SPITESTDBG("%s ch %d loopback test fail cnt %d %d\n", __func__, ch, tmp_cnt, cnt);
			SPITESTDBG("########### TX DATA ###########\n");
			DumpHex(tx, data_size);
			SPITESTDBG("########### RX DATA ###########\n");
			DumpHex(rx, data_size);
			ret =  OSAL_ERR_NO_DATA;
			break;
		} else {
			SPITESTDBG("%s ch %d loopback test success %d\n", __func__, ch, tmp_cnt);
		}

		tmp_cnt++;

		if(tmp_cnt > SPI_TEST_NUM) {
			ret = OSAL_ERR_NONE;
			break;
		}
	}

	tcc_spi_master_close(ch);

	OSAL_EventDelete(SPIEvtFlgGrpID,  &err);

	SPITESTDBG("\n########################################################\n");

	SPITESTDBG("%s ret %d\n", __func__, ret);

	return ret;
}

#endif
