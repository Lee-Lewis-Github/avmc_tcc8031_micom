/****************************************************************************
 *   FileName    : ca53mp_reset.c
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
//#ifndef __FILENAME__ //QAC  The macro identifier '%s' is reserved
//#define __FILENAME__ "ca53mp_reboot.c"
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

#include <tcc_ipc.h>
#include "tcc_robust.h" // robust_a53_reboot

//#define CA53MP_RESET_DEBUG_ENABLE
#ifdef CA53MP_RESET_DEBUG_ENABLE
#define CA53_RESET_DEBUG(fmt, args...)   printf(fmt, ## args)
#else
#define CA53_RESET_DEBUG(fmt, args...)   do {} while(0)
#endif

#ifndef __GNU_C__
#define __func__ __FUNCTION__
#endif

#define TMP_DELAY(count) do { \
	volatile uint32 i = 0; \
	for( ; i<(count); i++ ) {}; \
}while(0)

#define TASK_STACK_SIZE		(128)
#define WATCHDOG_RESET		(0x99FF99FF)

#ifdef TCC803x_CS
#define HLC_HEADER_BASE		(0x07000040)
#else
#define HLC_HEADER_BASE		(0xC1000040)
#endif

#define CORE_RESET_MAGIC	(0x00434C48UL) /* "HLC\0" */
#define CORE_RESET_A53_MAGIC	(0x8030CA53UL)

#define FLAG_A53_CORE_RESET	((uint32)0x5U << 12U)
#define FLAG_A7S_CORE_RESET	((uint32)0x7U <<  8U)
#define FLAG_A53_WDT_RESET	((uint32)0x1U << 15U)
#define FLAG_A7S_WDT_RESET	((uint32)0x1U << 11U)

static uint32 a53mp_wdtcontrolid;

static void tcc_pmu_wdt_irq_handler(void *args);
static void robust_pmu_watchdog_task(void *p_arg);

static inline void set_pmu_user(uint32 flag)
{
	writel((readl(0x1b936178) | flag), 0x1b936174);
}

static inline void clear_pmu_user(uint32 flag)
{
	writel((readl(0x1b936178) & ~(flag)), 0x1b936174);
}

void robust_a53_reboot(uint32 appid)
{
	if (appid == WATCHDOG_RESET) {
		set_pmu_user(FLAG_A53_WDT_RESET);
	} else {
		clear_pmu_user(FLAG_A53_WDT_RESET);
	}

	if (readl(HLC_HEADER_BASE) == CORE_RESET_MAGIC) {
		writel(0x1, 0x14400138);
		TMP_DELAY(1000000);

		writel((readl(0x17100004) & ~(0xF << 12)), 0x17100004);
		TMP_DELAY(1000000);

		while ((readl(0x17100004) & (0xF<<16)) != 0xF0000) {
			CA53_RESET_DEBUG("[%s] wait a53 cpu0 wfi state \n", __func__);
		}

		if ((readl(0x17000004) & (0x1<<17)) != 0) {
			set_pmu_user(FLAG_A53_CORE_RESET);
		}

		writel((readl(0x17100004) | (0x1<<12)), 0x17100004);
		TMP_DELAY(1000000);
	} else {
		clear_pmu_user(FLAG_A53_CORE_RESET | FLAG_A7S_CORE_RESET);
		writel(0x1, 0x1b93617C);
	}
}

static void tcc_pmu_wdt_irq_handler(void *args)
{
	CA53_RESET_DEBUG("[%s] Detected PMU WATCHDOG \n", __func__);

	(void)OSAL_QueuePut(a53mp_wdtcontrolid, (void *)((uint32 *)args+2),
			    sizeof(uint32), 0,
			    OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);
}

static void robust_pmu_watchdog_task(void *p_arg)
{
	uint32 data;
	uint32 msgSize;

	while (1) {
		(void)OSAL_QueueGet(a53mp_wdtcontrolid, (void*)&data,
				    sizeof(uint32), (uint32 *)&msgSize,
				    OSAL_NO_TIMEOUT, OSAL_API_OPT_BLOCKING);

		robust_a53_reboot(WATCHDOG_RESET);
	}
}

int32 tcc_robust_ca53_watchdog_init(void)
{
	int32 ret = BSP_ERR_NONE;
	static uint32 a53mp_wdttaskid;
	static uint32 a53mp_wdt_ctrl_stack[TASK_STACK_SIZE];

	OSAL_MemSet((uint32*)&a53mp_wdt_ctrl_stack, 0x0, TASK_STACK_SIZE);

	ret = OSAL_QueueCreate((uint32 *)&a53mp_wdtcontrolid,
			       (const uint8 *)"Robust CA53MP Reset Control Queue",
			       0x1, sizeof(uint32), 0);

	if (ret == OSAL_ERR_NONE) {
		(void)OSAL_TaskCreate((uint32 *)&a53mp_wdttaskid,
				      (const uint8 *)"Robust CA53 MP Reset control task",
				      (OSAL_TASK_PTR)robust_pmu_watchdog_task,
				      (const uint32*)&a53mp_wdt_ctrl_stack[0],
				      TASK_STACK_SIZE, 3, 0);
	}


	if (BSP_IntVectSet(INT_PMU_WDT, PRIORITY_NO_MEAN,
			   INT_TYPE_EDGE_RISING,
			   tcc_pmu_wdt_irq_handler,
			   0) != BSP_OK) {
		ret = BSP_ERR_INIT;
		CA53_RESET_DEBUG("[%s] irq hanlder set failed! [%d]", __func__, ret);
		return ret;
	}

	BSP_IntSrcEn(INT_PMU_WDT);

	return BSP_ERR_NONE;
}
