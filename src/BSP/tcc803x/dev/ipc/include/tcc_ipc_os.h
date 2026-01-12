/****************************************************************************************
 *   FileName    : tcc_ipc_os.h
 *   Description : 
 ****************************************************************************************
 *
 *   TCC Version 1.0
 *   Copyright (c) Telechips Inc.
 *   All rights reserved 
 
This source code contains confidential information of Telechips.
Any unauthorized use without a written permission of Telechips including not limited 
to re-distribution in source or binary form is strictly prohibited.
This source code is provided ¡°AS IS¡± and nothing contained in this source code 
shall constitute any express or implied warranty of any kind, including without limitation, 
any warranty of merchantability, fitness for a particular purpose or non-infringement of any patent, 
copyright or other third party intellectual property right. 
No warranty is made, express or implied, regarding the information¡¯s accuracy, 
completeness, or performance. 
In no event shall Telechips be liable for any claim, damages or other liability arising from, 
out of or in connection with this source code or the use in the source code. 
This source code is provided subject to the terms of a Mutual Non-Disclosure Agreement 
between Telechips and Company.
*
****************************************************************************************/

#ifndef __TCC_IPC_OS_H__
#define __TCC_IPC_OS_H__

#include <bsp_int.h>

#define TICK_PER_MS		1

#define READ_BUF_CHECK_FLAGS 		0x0000000Ful
#define READ_BUF_OVERFLOW_BIT		0x00000001ul
#define READ_BUF_CLOSE_BIT			0x00000002ul
#define READ_BUF_NO_INIT_BIT		0x00000004ul
#define READ_BUF_TIME_OUT_BIT		0x00000008ul

IPC_INT32 ipc_get_usec(void);
IPC_INT64S ipc_get_msec(void);
void ipc_mdelay(IPC_UINT32 dly);
void ipc_udelay(IPC_UINT32 dly);
void ipc_common_lock(IPC_CH ch);
void ipc_common_unlock(IPC_CH ch);
void ipc_mbox_lock(IPC_CH ch);
void ipc_mbox_unlock(IPC_CH ch);
void ipc_write_lock(IPC_CH ch);
void ipc_write_unlock(IPC_CH ch);
void ipc_read_lock(IPC_CH ch);
void ipc_read_unlock(IPC_CH ch);
void ipc_rbuffer_lock(IPC_CH ch);
void ipc_rbuffer_unlock(IPC_CH ch);
void ipc_wbuffer_lock(IPC_CH ch);
void ipc_wbuffer_unlock(IPC_CH ch);
IPC_INT32 ipc_cmd_wait_event_timeout(IPC_CH ch, IpcCmdType cmdType, IPC_UINT32 timeOut);
void ipc_cmd_wake_preset(IPC_CH ch, IpcCmdType cmdType, IPC_UINT32 seqID);
void ipc_cmd_wake_up(IPC_CH ch, IpcCmdType cmdType, IPC_UINT32 seqID);
IPC_INT32 ipc_read_wait_event_timeout(IPC_CH ch, IPC_UINT32 timeOut);
void ipc_read_clear_event(IPC_CH ch);
void ipc_read_wake_up(IPC_CH ch);
IPC_INT32 ipc_buffer_overflow_wait_event_timeout(IPC_CH ch, IPC_UINT32 timeOut);
void ipc_buffer_overflow_wake_up(IPC_CH ch, uint32 flag);
IPC_INT32 ipc_request_irq(IPC_UINT32 irq, BSP_INT_FNCT_PTR func);
IPC_INT32 ipc_free_irq(IPC_UINT32 irq);
void ipc_os_resouce_init(IPC_CH ch);
void ipc_os_resouce_release(IPC_CH ch);
#endif /* __TCC_IPC_OS_H__ */

