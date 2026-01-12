/****************************************************************************
 *   FileName    : ca7sp_reset.c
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
//#ifndef __FILENAME__
//#define __FILENAME__ "watchdog_reboot.c"
//#endif/*__FILENAME__*/

#include <types.h>
#include <bsp.h>
#include <bsp_int.h>
#include <osal.h>
#include "debug.h"
#include "clock.h"
#include "reg_phys.h"
#include "tcc_timer.h"
#ifndef TCC803x_CS
#include "tcc_ckc.h"
#endif

#include <tcc_ipc_typedef.h>
#include <tcc_ipc.h>
#include <tcc_ipc_buffer.h>
#include <tcc_ipc_os.h>
#include <tcc_ipc_mbox.h>
#include <tcc_ipc_ctl.h>
#include <tcc_ipc_cmd.h>
#include "tcc_robust.h"

//#define CA7SP_RESET_DEBUG_ENABLE
#ifdef CA7SP_RESET_DEBUG_ENABLE
#define CA7_RESET_DEBUG(fmt, args...)   printf(fmt, ## args)
#else
#define CA7_RESET_DEBUG(fmt, args...)   do {} while(0)
#endif

#ifndef __GNU_C__
#define __func__ __FUNCTION__
#endif


#define TMP_DELAY(count) do { \
	volatile uint32 i = 0; \
	for( ; i<(count); i++ ) {}; \
} while(0)

#define TASK_STACK_SIZE		(128)
#define WATCHDOG_RESET		(0x99FF99FF)

#define MBOX_CMD_BUFFER		(8)
#define MBOX_DATA_BUFFER 	(32)

#ifdef TCC803x_CS
#define HLC_HEADER_BASE		(0x07000040)
#else
#define HLC_HEADER_BASE		(0xC1000040)
#endif

#define CORE_RESET_MAGIC	(0x00434C48UL)
#define CORE_RESET_A53_MAGIC	(0x8030CA53UL)

#define FLAG_A53_CORE_RESET	((uint32)0x5U << 12U)
#define FLAG_A7S_CORE_RESET	((uint32)0x7U <<  8U)
#define FLAG_A53_WDT_RESET	((uint32)0x1U << 15U)
#define FLAG_A7S_WDT_RESET	((uint32)0x1U << 11U)

static uint32 a7s_wdtcontrolid;

static void restore_a7s_image(uint32 flags);
static void tcc_cbus_wdt_irq_handler(void *args);
static void robust_cbus_watchdog_task(void *p_arg);

static inline void set_pmu_user(uint32 flag)
{
	writel((readl(0x1b936178) | flag), 0x1b936174);
}

static inline void clear_pmu_user(uint32 flag)
{
	writel((readl(0x1b936178) & ~(flag)), 0x1b936174);
}

static void restore_a7s_image(uint32 flags)
{
	uint32 boot_size = readl(HLC_HEADER_BASE + 0x4);
	uint32 dtb_size =  readl(HLC_HEADER_BASE + 0x8);
	uint32 root_size = readl(HLC_HEADER_BASE + 0xC);

	static uint32 mbox_cmd[MBOX_CMD_BUFFER];
	static uint32 mbox_data[MBOX_DATA_BUFFER];

	CA7_RESET_DEBUG("[%s]a7s image size: boot(%d KiB) dtb(%d KiB) root(%d KiB)\n", __func__, 
			boot_size/1024, dtb_size/1024, root_size/1024);

	if (flags != CORE_RESET_A53_MAGIC) {
		uint32 *src_addr;
		uint32 *dst_addr;

		src_addr = (uint32 *)0xA0000000;
		dst_addr = (uint32 *)0x80008000;
		OSAL_MemCopy((void*)dst_addr, (void*)src_addr, boot_size);
		src_addr = (uint32 *)0xA0700000;
		dst_addr = (uint32 *)0x83000000;
		OSAL_MemCopy((void*)dst_addr, (void*)src_addr, dtb_size);
		src_addr = (uint32 *)0xA0800000;
		dst_addr = (uint32 *)0x87000000;
		OSAL_MemCopy((void*)dst_addr, (void*)src_addr, root_size);
	} else {
		OSAL_MemSet(mbox_cmd, 0x0, sizeof(int32)*MBOX_CMD_BUFFER);
		OSAL_MemSet(mbox_data, 0x0, sizeof(int32)*MBOX_DATA_BUFFER);

		mbox_cmd[0] = IPC_APP_ID_A53MR;
		mbox_cmd[1] = 0x8030acef;

		/* boot image copy */
		mbox_data[0] = 0x80008000;
		mbox_data[1] = 0xA0000000;
		mbox_data[2] = boot_size;
		mbox_data[3] = 0x0; // reserved

		/* dtb image copy */
		mbox_data[4] = 0x83000000;
		mbox_data[5] = 0xA0700000;
		mbox_data[6] = dtb_size;
		mbox_data[7] = 0x0; // reserved

		/* rootfs image copy */
		mbox_data[8] = 0x87000000;
		mbox_data[9] = 0xA0800000;
		mbox_data[10] = root_size;
		mbox_data[11] = 0x0; // reserved

		(void)ipc_write(IPC_CH_CA53_NS, mbox_cmd, (IPC_UCHAR*)mbox_data,
				sizeof(int32)*12);
	}

}

void a7s_wakeup(void)
{
	CA7_RESET_DEBUG("[%s]Detected a7s wakeup \n",__func__);
	{ /* clear and disable VIOC RDMA08 interrupt */
		writel((1<<1) & ((1<<7)-1), 0x12000C28);
		writel(readl(0x12000C2C) | ((1<<1) & ((1<<7)-1)), 0x12000C2C);
	}

	clear_pmu_user(FLAG_A7S_CORE_RESET);
	writel((readl(0x17200004) | (0x1<<13)), 0x17200004);

}

void robust_a7s_reboot(uint32 appid)
{
	uint32 flags = 0;

	flags = readl(HLC_HEADER_BASE + 0x10);

	if (appid == WATCHDOG_RESET) {
		set_pmu_user(FLAG_A7S_WDT_RESET);
	} else {
		clear_pmu_user(FLAG_A7S_WDT_RESET);
	}

	if (readl(HLC_HEADER_BASE) == CORE_RESET_MAGIC) {
		set_pmu_user(FLAG_A7S_CORE_RESET);

		if (appid == IPC_APP_ID_A7SR) {
			while ((readl(0x17200040) & 0x1<<12) != 0x1000) {
				CA7_RESET_DEBUG("[%s] wait a7s cpu0 wfe state \n",__func__);
			}
		}

		writel((readl(0x17200004) & ~(0x1<<13)), 0x17200004);

		restore_a7s_image(flags);

		if (flags != CORE_RESET_A53_MAGIC) {
			a7s_wakeup();
		}
	} else {
		clear_pmu_user(FLAG_A53_CORE_RESET | FLAG_A7S_CORE_RESET);
		writel(0x1, 0x1b93617C);
	}
}

static void tcc_cbus_wdt_irq_handler(void *args)
{
	CA7_RESET_DEBUG("[%s] Detected CBUS WATCHDOG \n",__func__);

	(void)OSAL_QueuePut(a7s_wdtcontrolid, (void *)((uint32 *)args+2), 
			    sizeof(uint32), 0,
			    OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
}

static void robust_cbus_watchdog_task(void *p_arg)
{
	uint32 data;
	uint32 msgSize;

	while (1) {
		(void)OSAL_QueueGet(a7s_wdtcontrolid, (void*)&data,
				    sizeof(uint32), (uint32 *)&msgSize,
				    OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);

		robust_a7s_reboot(WATCHDOG_RESET);
	}
}

int32 tcc_robust_ca7s_watchdog_init(void)
{
	int32 ret = BSP_ERR_NONE;
	static uint32 a7s_wdttaskid;
	static uint32 a7s_wdt_ctrl_stack[TASK_STACK_SIZE];

	OSAL_MemSet((uint32*)&a7s_wdt_ctrl_stack, 0x0, TASK_STACK_SIZE);

	ret = OSAL_QueueCreate((uint32 *)&a7s_wdtcontrolid,
			       (const uint8 *)"Robust Reset Control Queue",
			       0x1, sizeof(uint32), 0);

	if (ret == OSAL_ERR_NONE) {
		(void)OSAL_TaskCreate((uint32 *)&a7s_wdttaskid,
				      (const uint8 *)"Robust Reset control task",
				      (OSAL_TASK_PTR)robust_cbus_watchdog_task,
				      (const uint32 *)&a7s_wdt_ctrl_stack[0],
				      TASK_STACK_SIZE, 3, 0);
	}

	if (BSP_IntVectSet(INT_CBUS_WDT, PRIORITY_NO_MEAN,
			   INT_TYPE_EDGE_RISING,
			   tcc_cbus_wdt_irq_handler,
			   0) != BSP_OK) {
		ret = BSP_ERR_INIT;
		CA7_RESET_DEBUG("[%s] irq hanlder set failed! [%d]",__func__, ret);
		return ret;
	}

	BSP_IntSrcEn(INT_CBUS_WDT);

	return BSP_ERR_NONE;
}
