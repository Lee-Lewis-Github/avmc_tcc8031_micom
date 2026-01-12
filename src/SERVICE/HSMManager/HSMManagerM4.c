/****************************************************************************
 *   FileName    : HSMManager.c
 *   Description : HSM Application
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
//#define NDEBUG
#define TLOG_LEVEL TLOG_DEBUG
#include "tcc_thsm_log.h"

#include <app_cfg.h>
#include <types.h>
#include <osal.h>
#include "HAL_API.h"
#include "HAL_IPC.h"
#include "HAL_devices.h"
#include "HSMManagerM4.h"
#if defined(TCC803x)
#include "fwug.h"
#endif
#include "debug.h"

#if (SERVICE_HSMMANAGER_EN == 1u)
/**
 * This macro makes a SP command to communicate with SP. The command range
 * must be defined as follows. Take a look at the following examples.
 * - HWDMX Magic number: 0. The range: 0x0000 ~ 0x0FFF
 * - \#define HWDMX_START_CMD SP_CMD(MAGIC_NUM, 0x001)
 * - NAGRA Magic number: 1, e.g. 0x1000 ~ 0x1FFF
 *  - \#define NOCS_EXE_CIPHER_CMD SP_CMD(MAGIC_NUM, 0x001)
 * - Cisco Magic number: 2, e.g. 0x2000 ~ 0x2FFF
 * - VMX Magic number: 3, e.g. 0x3000 ~ 0x3FFF
 * - HSM Magic number: 4, e.g. 0x4000 ~ 0x4FFF
 */
#define SP_CMD(magic_num, cmd) (((magic_num & 0xF) << 12) | (cmd & 0xFFF))

// clang-format off
/* tccHSM command range: 0x4000 ~ 0x4FFF */
#define MAGIC_NUM                       (4)  // for HSM
#define TCCHSM_CMD_GET_VERSION          SP_CMD(MAGIC_NUM, 0x003)
#define TCCHSM_CMD_SET_MODE             SP_CMD(MAGIC_NUM, 0x011)
#define TCCHSM_CMD_SET_KEY              SP_CMD(MAGIC_NUM, 0x012)
#define TCCHSM_CMD_SET_KEY_FROM_OTP     SP_CMD(MAGIC_NUM, 0x013)
#define TCCHSM_CMD_SET_IV               SP_CMD(MAGIC_NUM, 0x014)
#define TCCHSM_CMD_RUN_CIPHER           SP_CMD(MAGIC_NUM, 0x018)
#define TCCHSM_CMD_RUN_CMAC             SP_CMD(MAGIC_NUM, 0x021)
#define TCCHSM_CMD_RUN_SHA256           SP_CMD(MAGIC_NUM, 0x022)
#define TCCHSM_CMD_ENCRYPT_KEY          SP_CMD(MAGIC_NUM, 0x023)
#define TCCHSM_CMD_SET_ENCRYPTED_KEY    SP_CMD(MAGIC_NUM, 0x024)
#define TCCHSM_CMD_WRITE_ROOT_KEY       SP_CMD(MAGIC_NUM, 0x025)
#define TCCHSM_CMD_CHECK_KLROOT_KEY     SP_CMD(MAGIC_NUM, 0x026)
#define TCCHSM_CMD_WRITE_OTP            SP_CMD(MAGIC_NUM, 0x032)
#define TCCHSM_CMD_GET_RNG              SP_CMD(MAGIC_NUM, 0x041)
#define TCCHSM_CMD_WRITE_OTP_IMAGE      SP_CMD(MAGIC_NUM, 0x051)
// clang-format on

#define TCCHSM_CMD_FIFO_SIZE (8)
#define TCCHSM_CMD_RES_SIZE (4)

#define TCCHSM_TEST_ENABLE

static HAL_HANDLE hHSM;

int32 TCCHSM_Init(void)
{
	if (hHSM == NULL) {
#ifdef IPC_CM4_NS
		hHSM = HAL_Open(HAL_IPC_CM4, IPC_MODE_1);
#endif
		if (hHSM == NULL) {
			ELOG("Error HAL_Open\n");
			return TCCHSM_ERR;
		}
	}

	return TCCHSM_OK;
}

int32 TCCHSM_Close(void)
{
	int32 ret;

	if (hHSM != NULL) {
		ret = HAL_Close(hHSM);
		if (ret != HAL_OK) {
			ELOG("Error HAL_Close(%d)\n", ret);
		}
		hHSM = NULL;
	}

	return TCCHSM_OK;
}

int32 TCCHSM_GetVersion(uint32 *major, uint32 *minor)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[10] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	if (major == NULL || minor == NULL) {
		ELOG("Error invalid param\n");
		return TCCHSM_ERR_INVALID_PARAM;
	}

	// Set command FIFO
	cmd[0] = 1; // multi channel number
	cmd[1] = TCCHSM_CMD_GET_VERSION;
	cmd[2] = 0;
	cmd[3] = 0;
	cmd[4] = 0;

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32) * 3U;

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];
	*major = cmd[1];
	*minor = cmd[2];

	DLOG("HSM Ver %d.%d\n", *major, *minor);

	return ret;
}

int32 TCCHSM_SetMode(uint32 keyIndex, uint32 algorithm, uint32 opMode, uint32 residual, uint32 sMsg)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[10] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	// Command FIFO
	cmd[0] = 1;                   // multibox channel number
	cmd[1] = TCCHSM_CMD_SET_MODE; // cmd
	cmd[2] = 0;                   // dma_addr
	cmd[3] = 0;                   // trans_type
	cmd[4] = sizeof(uint32) * 5U;  // data_size

	// Data FIFO
	data[0] = keyIndex;
	data[1] = algorithm;
	data[2] = opMode;
	data[3] = residual;
	data[4] = sMsg;

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_SetKey(uint32 keyIndex, uint32 keyType, uint8 *key, uint32 keySize)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[40] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	// Command FIFO
	cmd[0] = 1;
	cmd[1] = TCCHSM_CMD_SET_KEY;
	cmd[2] = 0;
	cmd[3] = 0;
	cmd[4] = (sizeof(uint32) * 4U) + keySize;

	// Data FIFO
	data[0] = keyIndex;
	data[1] = keyType;
	data[2] = 0U;
	data[3] = keySize;
	OSAL_MemCopy((uint8 *)&data[4], key, keySize);

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_SetKeyFromOTP(uint32 keyIndex, uint32 keyType, uint32 otpAddr, uint32 keySize)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[40] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	// Command FIFO
	cmd[0] = 1;
	cmd[1] = TCCHSM_CMD_SET_KEY_FROM_OTP;
	cmd[2] = 0;
	cmd[3] = 0;
	cmd[4] = sizeof(uint32) * 5U;

	// Data FIFO
	data[0] = keyIndex;
	data[1] = keyType;
	data[2] = 0;
	data[3] = keySize;
	data[4] = otpAddr;

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_SetIV(uint32 keyIndex, uint8 *iv, uint32 ivSize)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[40] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	// Command FIFO
	cmd[0] = 1;
	cmd[1] = TCCHSM_CMD_SET_IV;
	cmd[2] = 0;
	cmd[3] = 0;
	cmd[4] = (sizeof(uint32) * 3U) + ivSize;
	;

	// Data FIFO
	data[0] = keyIndex;
	data[1] = 1U;
	data[2] = ivSize;
	OSAL_MemCopy((uint8 *)&data[3], iv, ivSize);

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_RunCipher(
	uint32 keyIndex, uint32 enc, uint8 *srcBuf, uint8 *dstBuf, uint32 srcSize, uint32 padType)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[80] = {
		0,
	};
	uint32 dataSize = 0;
	uint32 dstSize = 0;
	int32 ret;

	if (srcSize > TCCHSM_CIPHER_SRC_MAX) {
		ELOG("Error srcSize(%d) is too big\n", srcSize);
		return TCCHSM_ERR_INVALID_PARAM;
	}

	// Command FIFO
	cmd[0] = 1U;
	cmd[1] = TCCHSM_CMD_RUN_CIPHER;
	cmd[2] = 0U;
	cmd[3] = 0U;
	cmd[4] = (sizeof(uint32) * 6U) + srcSize;

	// Data FIFO
	data[0] = keyIndex;
	data[1] = 0U;
	data[2] = enc;
	data[3] = CPU_Key;
	data[4] = padType;
	data[5] = srcSize;
	OSAL_MemCopy((uint8 *)&data[6], (uint8 *)srcBuf, srcSize);

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = (sizeof(uint32) * 2U);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];
	if (ret == TCCHSM_OK) {
		dstSize = cmd[1];
		if (dstSize > 0) {
			ret = HAL_Read(hHSM, (uint8 *)dstBuf, dstSize);
			if (ret < 0) {
				ELOG("Error HAL_Read(%d)\n", ret);
				return TCCHSM_ERR;
			}
		}
	}

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_RunCMAC(uint32 keyIndex, uint8 *srcBuf, uint8 *dstBuf, uint32 srcSize, uint32 flag)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[80] = {
		0,
	};
	uint32 dataSize = 0;
	uint32 dstSize = 0;
	int32 ret;

	if (srcSize > TCCHSM_CIPHER_SRC_MAX) {
		ELOG("Error srcSize(%d) is too big\n", srcSize);
		return TCCHSM_ERR_INVALID_PARAM;
	}

	// Command FIFO
	cmd[0] = 1U;
	cmd[1] = TCCHSM_CMD_RUN_CMAC;
	cmd[2] = 0U;
	cmd[3] = 0U;
	cmd[4] = (sizeof(uint32) * 3U) + srcSize;

	// Data FIFO
	data[0] = keyIndex;
	data[1] = flag;
	data[2] = srcSize;
	OSAL_MemCopy((uint8 *)&data[3], (uint8 *)srcBuf, srcSize);

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32) * 2U;

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];
	if (ret == TCCHSM_OK) {
		dstSize = cmd[1];
		if (dstSize > 0) {
			ret = HAL_Read(hHSM, (uint8 *)dstBuf, dstSize);
			if (ret < 0) {
				ELOG("Error HAL_Read(%d)\n", ret);
				return TCCHSM_ERR;
			}
		}
	}

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_RunSHA256(uint8 *srcBuf, uint8 *dstBuf, uint32 srcSize, uint32 flag)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[80] = {
		0,
	};
	uint32 dataSize = 0;
	uint32 dstSize = 0;
	int32 ret;

	if (srcSize > TCCHSM_CIPHER_SRC_MAX) {
		ELOG("Error srcSize(%d) is too big\n", srcSize);
		return TCCHSM_ERR_INVALID_PARAM;
	}

	// Command FIFO
	cmd[0] = 1;                              // multibox channel
	cmd[1] = TCCHSM_CMD_RUN_SHA256;          // cmd
	cmd[2] = 0;                              // dma_addr
	cmd[3] = 0;                              // trans_type
	cmd[4] = (sizeof(uint32) * 2U) + srcSize; // data_size

	// Data FIFO
	data[0] = flag;
	data[1] = srcSize;
	OSAL_MemCopy((uint8 *)&data[2], (uint8 *)srcBuf, srcSize);

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", dataSize);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32) * 2U;
	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d) ret=%d\n", dataSize, ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];
	if (ret == TCCHSM_OK) {
		dstSize = cmd[1];
		if (dstSize > 0) {
			ret = HAL_Read(hHSM, (uint8 *)dstBuf, dstSize);
			if (ret < 0) {
				ELOG("Error HAL_Read(%d)\n", ret);
				return TCCHSM_ERR;
			}
		}
	}

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_WriteOTP(uint32 otpAddr, uint32 *otpBuf, uint32 otpSize)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[10] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	if (hHSM == NULL) {
		ELOG("Error hHSM is NULL\n");
		return TCCHSM_ERR;
	}

	// Command FIFO
	cmd[0] = 1;
	cmd[1] = TCCHSM_CMD_WRITE_OTP;
	cmd[2] = 0;
	cmd[3] = 0;
	cmd[4] = (sizeof(uint32) * 2U) + otpSize;

	// Data FIFO
	data[0] = otpAddr;
	data[1] = otpSize;
	OSAL_MemCopy((uint8 *)&data[2], (uint8 *)otpBuf, otpSize);

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];

	DLOG("ret %d\n", ret);

	return ret;
}
#define START_ADDR 0x0000 // Start Address for write OTP Image
#define MAX_LEN 0x0400    // Max length of OTP Image
int32 TCCHSM_WriteOTPImage(const uint8 *imageAddr, uint32 size)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[10] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;
	uint32 addr = SRAM1_BASEADDR + START_ADDR;

	if (size > MAX_LEN) {
		printf("[%s] Error OTP Image size(0x%x) exceeds MAX_LEN\n", __func__, size);
		return -1;
	}

	// Copy OTP Image to SRAM1
	OSAL_MemCopy((uint8 *)addr, imageAddr, size);

	// Change to Physical SRAM1 Base Address
	addr = 0xC1000000 + START_ADDR;

	if (hHSM == NULL) {
		ELOG("Error hHSM is NULL\n");
		return TCCHSM_ERR;
	}

	// Command FIFO
	cmd[0] = 1U;
	cmd[1] = TCCHSM_CMD_WRITE_OTP_IMAGE;
	cmd[2] = 0U;
	cmd[3] = 0U;
	cmd[4] = sizeof(uint32) * 2U;

	// Data FIFO
	data[0] = addr;
	data[1] = size;

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_GetRand(uint32 *rng, uint32 rngSize)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[10] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	if (hHSM == NULL) {
		ELOG("Error hHSM is NULL\n");
		return TCCHSM_ERR;
	}

	if (rngSize > TCCHSM_RNG_MAX) {
		ELOG("Error rngSize(%d) is too big\n", rngSize);
		return TCCHSM_ERR;
	}

	// Command FIFO
	cmd[0] = 1;
	cmd[1] = TCCHSM_CMD_GET_RNG;
	cmd[2] = 0;
	cmd[3] = 0;
	cmd[4] = sizeof(uint32);

	// Data FIFO
	data[0] = rngSize;

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = (sizeof(uint32) * 2U) + rngSize;

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];
	rngSize = cmd[1];
	OSAL_MemCopy((uint8 *)rng, (uint8 *)&cmd[2], rngSize);

	return ret;
}

int32 TCCHSM_EncryptKey(uint8 *iv, uint8 *key, uint8 *encryptedKey, uint32 keySize)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[80] = {
		0,
	};
	uint32 dataSize = 0;
	uint32 dstSize = 0;
	int32 ret;

	if (keySize != KEY_SIZE_128) {
		ELOG("Error keySize(%d) is not matched\n", keySize);
		return TCCHSM_ERR_INVALID_PARAM;
	}

	// Command FIFO
	cmd[0] = 1U;
	cmd[1] = TCCHSM_CMD_ENCRYPT_KEY;
	cmd[2] = 0U;
	cmd[3] = 0U;
	cmd[4] = sizeof(uint32) + (keySize * 2U);

	// Data FIFO
	data[0] = keySize;
	OSAL_MemCopy((uint8 *)&data[1], iv, keySize);
	OSAL_MemCopy((uint8 *)&data[5], key, keySize);

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = (sizeof(uint32) * 2U);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];
	if (ret == TCCHSM_OK) {
		dstSize = cmd[1];
		if (dstSize > 0U) {
			ret = HAL_Read(hHSM, encryptedKey, dstSize);
			if (ret < 0) {
				ELOG("Error HAL_Read(%d)\n", ret);
				return TCCHSM_ERR;
			}
		}
	}

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_SetEncryptedKey(
	uint32 keyIndex, uint32 keyType, uint8 *iv, uint8 *encryptedKey, uint32 keySize)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[80] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	if (keySize != KEY_SIZE_128) {
		ELOG("Error keySize(%d) is not matched\n", keySize);
		return TCCHSM_ERR_INVALID_PARAM;
	}

	// Command FIFO
	cmd[0] = 1U;
	cmd[1] = TCCHSM_CMD_SET_ENCRYPTED_KEY;
	cmd[2] = 0U;
	cmd[3] = 0U;
	cmd[4] = (sizeof(uint32) * 3U) + (keySize * 2U);

	// Data FIFO
	data[0] = keyIndex;
	data[1] = keyType;
	data[2] = keySize;
	OSAL_MemCopy((uint8 *)&data[3], iv, keySize);
	OSAL_MemCopy((uint8 *)&data[7], encryptedKey, keySize);

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_WriteRootKey(uint32 *otpRootKey, uint32 otpRootKeySize)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[10] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	if (hHSM == NULL) {
		ELOG("Error hHSM is NULL\n");
		return TCCHSM_ERR;
	}

	// Command FIFO
	cmd[0] = 1U;
	cmd[1] = TCCHSM_CMD_WRITE_ROOT_KEY;
	cmd[2] = 0U;
	cmd[3] = 0U;
	cmd[4] = sizeof(uint32) + otpRootKeySize;

	// Data FIFO
	data[0] = otpRootKeySize;
	OSAL_MemCopy((uint8 *)&data[1], (uint8 *)otpRootKey, otpRootKeySize);

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];

	DLOG("ret %d\n", ret);

	return ret;
}

int32 TCCHSM_CheckKLRootKey(uint32 klRootKeyIndex)
{
	uint32 cmd[TCCHSM_CMD_FIFO_SIZE] = {
		0,
	};
	uint32 data[10] = {
		0,
	};
	uint32 dataSize = 0;
	int32 ret;

	if (hHSM == NULL) {
		ELOG("Error hHSM is NULL\n");
		return TCCHSM_ERR;
	}

	// Command FIFO
	cmd[0] = 1U;
	cmd[1] = TCCHSM_CMD_CHECK_KLROOT_KEY;
	cmd[2] = 0U;
	cmd[3] = 0U;
	cmd[4] = sizeof(uint32);

	// Data FIFO
	data[0] = klRootKeyIndex;

	dataSize = cmd[4];

	ret = HAL_Ioctl(hHSM, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&data[0], (void *)&dataSize, 0);
	if (ret != HAL_OK) {
		ELOG("Error HAL_Write(%d)\n", ret);
		return TCCHSM_ERR;
	}

	dataSize = sizeof(uint32);

	ret = HAL_Read(hHSM, (uint8 *)cmd, dataSize);
	if (ret < 0) {
		ELOG("Error HAL_Read(%d)\n", ret);
		return TCCHSM_ERR;
	}

	ret = cmd[0];

	DLOG("ret %d\n", ret);

	return ret;
}

#ifdef TCCHSM_TEST_ENABLE
// test AES 128
static uint8 iv[16] = {0x49, 0x56, 0x30, 0x31, 0x69, 0x76, 0x30, 0x31,
					   0x49, 0x56, 0x30, 0x31, 0x69, 0x76, 0x30, 0x31};
static uint8 key_aes128[16] = {0x61, 0x6c, 0x67, 0x6f, 0x20, 0x41, 0x45, 0x53,
							   0x61, 0x6c, 0x67, 0x6f, 0x20, 0x61, 0x65, 0x73};
static uint8 Plain_Text_0000_32[32] = {
	0x49, 0x73, 0x20, 0x74, 0x68, 0x69, 0x73, 0x20, 0x74, 0x68, 0x65, 0x20, 0x72, 0x65, 0x61, 0x6c,
	0x20, 0x6c, 0x69, 0x66, 0x65, 0x3f, 0x20, 0x49, 0x73, 0x20, 0x74, 0x68, 0x69, 0x73, 0x20, 0x6a};
static uint8 AES128_32_1100[32] = {0x30, 0x7a, 0xec, 0xf8, 0x7f, 0x89, 0xf1, 0xa1, 0xe2, 0x5f, 0xa3,
								   0xec, 0x18, 0x6c, 0x13, 0x47, 0xe1, 0xa8, 0x9,  0xce, 0xe7, 0xb0,
								   0x41, 0x91, 0x6c, 0x51, 0x3,  0xf5, 0x4f, 0x70, 0x6,  0x3a};
static uint8 AES128_32_1100_RK[48] = {
	0xD8, 0x30, 0x14, 0x5E, 0xB0, 0xDE, 0xF8, 0x23, 0x8E, 0xB9, 0xF9, 0xA1, 0x13, 0xF7, 0x05, 0x1F,
	0x53, 0x9C, 0x78, 0xF8, 0x50, 0x08, 0x3F, 0x5D, 0xFA, 0x29, 0xB9, 0x05, 0x5B, 0x81, 0x0A, 0xCB,
	0xA4, 0x1A, 0xAE, 0x36, 0x10, 0xAE, 0xF8, 0xCA, 0x3C, 0x45, 0x64, 0x48, 0x17, 0x36, 0xDB, 0xEE};

// test CMAC
static uint8 msg_cmac[64] = {
	0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96, 0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a,
	0xae, 0x2d, 0x8a, 0x57, 0x1e, 0x03, 0xac, 0x9c, 0x9e, 0xb7, 0x6f, 0xac, 0x45, 0xaf, 0x8e, 0x51,
	0x30, 0xc8, 0x1c, 0x46, 0xa3, 0x5c, 0xe4, 0x11, 0xe5, 0xfb, 0xc1, 0x19, 0x1a, 0x0a, 0x52, 0xef,
	0xf6, 0x9f, 0x24, 0x45, 0xdf, 0x4f, 0x9b, 0x17, 0xad, 0x2b, 0x41, 0x7b, 0xe6, 0x6c, 0x37, 0x10};
static uint8 key_cmac[16] = {0xe6, 0x6b, 0xca, 0x84, 0x94, 0xb9, 0xa0, 0x55,
							 0x0c, 0x2c, 0x50, 0x89, 0x02, 0x18, 0x51, 0xf7};
static uint8 enckey_cmac[16] = {0xF4, 0xFF, 0xB2, 0xBA, 0x08, 0x14, 0xA8, 0x24,
								0xFB, 0x8E, 0x18, 0x5E, 0xA6, 0x58, 0x84, 0xCE};
static uint8 result_cmac[16] = {0x05, 0x48, 0x53, 0x6b, 0xc2, 0xbe, 0x59, 0xb3,
								0x67, 0xf4, 0x6e, 0xf8, 0x64, 0xcb, 0x1d, 0x4e};

// test SHA256
static uint8 msg_sha256[46] = {
	0x61, 0x3B, 0x64, 0x66, 0x6E, 0x6B, 0x61, 0x6C, 0x64, 0x6E, 0x66, 0x3B, 0x61, 0x6C, 0x6B, 0x64,
	0x66, 0x6C, 0x61, 0x6B, 0x64, 0x6E, 0x66, 0x6C, 0x61, 0x6B, 0x64, 0x3B, 0x66, 0x6C, 0x61, 0x6B,
	0x64, 0x6E, 0x66, 0x3B, 0x6C, 0x61, 0x6B, 0x6E, 0x64, 0x6C, 0x66, 0x6B, 0x61, 0x64};
static uint8 result_sha256[32] = {0x28, 0x21, 0x0f, 0xde, 0x1f, 0x51, 0xc0, 0x0b, 0x59, 0x68, 0x33,
								  0x6a, 0x4a, 0x87, 0x83, 0x12, 0x7a, 0x33, 0x56, 0xca, 0xfc, 0xfd,
								  0xcf, 0x31, 0x1f, 0x7a, 0xc8, 0x99, 0xe5, 0x55, 0xf6, 0x4b};

// test encrypt key
static uint8 enckey_aes128[16] = {0x31, 0x26, 0xa3, 0xfa, 0x35, 0xe0, 0xd6, 0xd5,
								  0xe5, 0x09, 0xc2, 0xc4, 0x5e, 0x6b, 0x68, 0xe4};

// OTP Image Buf for OTP write
// otp_addr = 0x3c04, data = 0x01, size = 0x04
static const uint8 otpImage[] = {
		0x5B, 0x48, 0x45, 0x41, 0x44, 0x45, 0x52, 0x5D, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x52, 0x41, 0x57, 0x5F, 0x49, 0x4D, 0x41, 0x47, 0x45, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x4F, 0x54, 0x50, 0x20, 0x20, 0x20, 0x20, 0x20, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x54, 0x5A, 0x4F, 0x57, 0x04, 0x00,
		0x00, 0x00, 0x0E, 0xEA, 0xA4, 0xB1, 0x0A, 0x00, 0x00, 0xEA, 0x4F, 0x54, 0x50, 0x44,
		0x50, 0x00, 0x00, 0x00, 0xB0, 0x48, 0x4B, 0xB4, 0x4F, 0x54, 0x50, 0x32, 0x01, 0x00,
		0x00, 0x00, 0x50, 0xF3, 0x9E, 0xB7, 0x5C, 0x2C, 0xB1, 0xDC, 0x58, 0x09, 0x04, 0x1A,
		0x60, 0x08, 0x91, 0x67, 0xE1, 0x4C, 0x01, 0x93, 0x4B, 0xDB, 0xB6, 0xBC, 0x54, 0x98,
		0x8F, 0x49, 0x03, 0xAF, 0x4C, 0x8B, 0xBE, 0x07, 0x82, 0x51, 0xC4, 0xDA, 0x10, 0xA4,
		0x49, 0xA7, 0xE8, 0x43, 0xAB, 0x7B, 0x71, 0x47, 0x32, 0xF7, 0xD4, 0x70, 0xAF, 0x2D,
		0xE4, 0xD7, 0x36, 0x2E, 0xEC, 0x5B, 0x1A, 0x35, 0xE3, 0x4A, 0x05, 0x8E, 0xDF, 0xCC,
		0xCF, 0xFC, 0x37, 0x97, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00,
	};

void TCCHSM_Print(uint8 *p, int size)
{
	int i;

	for (i = 0; i < size; i += 16) {
		DLOG(
			"[%x %x %x %x %x %x %x %x %x %x %x %x %x %x %x %x\n", p[i], p[i + 1], p[i + 2],
			p[i + 3], p[i + 4], p[i + 5], p[i + 6], p[i + 7], p[i + 8], p[i + 9], p[i + 10],
			p[i + 11], p[i + 12], p[i + 13], p[i + 14], p[i + 15]);
	}

	return;
}

int32 TCCHSM_AES128_Test(void)
{
	uint8 dstBuf[48] = {
		0,
	};
	uint32 keyIndex = 0x10;
	uint32 srcSize = 0;

	DLOG("Start AES128 test\n");

	srcSize = sizeof(Plain_Text_0000_32);

	TCCHSM_SetMode(
		0xFFFFFFFF, AES_128, CBC, No_Residual_Block_Processing_For_AES,
		No_Solitary_Block_Processing);
	TCCHSM_SetIV(0xFFFFFFFF, iv, KEY_SIZE_128);
	TCCHSM_RunCipher(0xFFFFFFFF, ENCRYPTION, Plain_Text_0000_32, dstBuf, srcSize, PAD_PKCS7);
	if (OSAL_MemCmp(dstBuf, AES128_32_1100_RK, sizeof(AES128_32_1100_RK)) != 0) {
		ELOG("Fail AES128 encryption by RootKey\n");
		return TCCHSM_ERR;
	}
	TCCHSM_RunCipher(0xFFFFFFFF, DECRYPTION, dstBuf, dstBuf, srcSize, PAD_PKCS7);
	if (OSAL_MemCmp(dstBuf, Plain_Text_0000_32, sizeof(Plain_Text_0000_32)) != 0) {
		ELOG("Fail AES128 decryption by RootKey\n");
		return TCCHSM_ERR;
	}

	TCCHSM_SetMode(
		keyIndex, AES_128, CBC, No_Residual_Block_Processing_For_AES, No_Solitary_Block_Processing);
	TCCHSM_SetKey(keyIndex, CORE_Key, key_aes128, KEY_SIZE_128);
	// TCCHSM_SetKeyFromOTP(keyIndex, CORE_Key, 0x00000004, KEY_SIZE_128);
	TCCHSM_SetIV(keyIndex, iv, KEY_SIZE_128);
	TCCHSM_RunCipher(keyIndex, ENCRYPTION, Plain_Text_0000_32, dstBuf, srcSize, PAD_NONE);
	if (OSAL_MemCmp(dstBuf, AES128_32_1100, sizeof(AES128_32_1100)) != 0) {
		ELOG("Fail AES128 encryption by SetKey\n");
		return TCCHSM_ERR;
	}
	TCCHSM_RunCipher(keyIndex, DECRYPTION, dstBuf, dstBuf, srcSize, PAD_NONE);
	if (OSAL_MemCmp(dstBuf, Plain_Text_0000_32, sizeof(Plain_Text_0000_32)) != 0) {
		ELOG("Fail AES128 decryption by SetKey\n");
		return TCCHSM_ERR;
	}

	DLOG("Success AES128 test\n");

	return TCCHSM_OK;
}

int32 TCCHSM_CMAC_Test(void)
{
	uint8 encryptedKey_aes128[16] = {
		0,
	};
	uint8 dstBuf[48] = {
		0,
	};
	uint32 keyIndex = 0x10;
	uint32 srcSize = 0;
	uint32 flag = 0;

	DLOG("Start CMAC test\n");

	srcSize = sizeof(msg_cmac);

	flag = CMAC_FLAG_FIRST | CMAC_FLAG_LAST;
	TCCHSM_RunCMAC(0xFFFFFFFF, msg_cmac, dstBuf, srcSize, flag);
	if (OSAL_MemCmp(dstBuf, result_cmac, sizeof(result_cmac)) != 0) {
		ELOG("Fail CMAC test by RootKey\n");
		return TCCHSM_ERR;
	}

	srcSize = sizeof(msg_cmac);
	flag = CMAC_FLAG_FIRST | CMAC_FLAG_LAST;
	TCCHSM_EncryptKey(iv, key_cmac, encryptedKey_aes128, KEY_SIZE_128);
	if (OSAL_MemCmp(encryptedKey_aes128, enckey_cmac, sizeof(enckey_cmac)) != 0) {
		ELOG("Fail CMAC test by EncKey\n");
		TCCHSM_Print(encryptedKey_aes128, 16);
		return TCCHSM_ERR;
	}
	TCCHSM_SetEncryptedKey(keyIndex, CMAC_Key, iv, encryptedKey_aes128, KEY_SIZE_128);
	TCCHSM_RunCMAC(keyIndex, msg_cmac, dstBuf, srcSize, flag);
	if (OSAL_MemCmp(dstBuf, result_cmac, sizeof(result_cmac)) != 0) {
		ELOG("Fail CMAC test by EncKey\n");
		return TCCHSM_ERR;
	}

	flag = CMAC_FLAG_FIRST | CMAC_FLAG_LAST;
	TCCHSM_SetKey(keyIndex, CMAC_Key, key_cmac, KEY_SIZE_128);
	TCCHSM_RunCMAC(keyIndex, msg_cmac, dstBuf, srcSize, flag);
	if (OSAL_MemCmp(dstBuf, result_cmac, sizeof(result_cmac)) != 0) {
		ELOG("Fail CMAC test by SetKey\n");
		return TCCHSM_ERR;
	}

	TCCHSM_SetKey(keyIndex, CMAC_Key, key_cmac, KEY_SIZE_128);
	srcSize = 16U;
	flag = CMAC_FLAG_FIRST;
	TCCHSM_RunCMAC(keyIndex, msg_cmac, dstBuf, srcSize, flag);
	srcSize = 32U;
	flag = CMAC_FLAG_NONE;
	TCCHSM_RunCMAC(keyIndex, &msg_cmac[16], dstBuf, srcSize, flag);
	srcSize = 16U;
	flag = CMAC_FLAG_LAST;
	TCCHSM_RunCMAC(keyIndex, &msg_cmac[48], dstBuf, srcSize, flag);
	if (OSAL_MemCmp(dstBuf, result_cmac, sizeof(result_cmac)) != 0) {
		ELOG("Fail CMAC 3 steps test by SetKey\n");
		return TCCHSM_ERR;
	}

	DLOG("Success CMAC test\n");

	return TCCHSM_OK;
}

int32 TCCHSM_EncKey_Test(void)
{
	uint8 encryptedKey_aes128[16] = {
		0,
	};
	uint8 dstBuf[48] = {
		0,
	};
	uint32 keyIndex = 0x10;
	uint32 srcSize = 0;

	DLOG("Start EncKey test\n");

	srcSize = sizeof(AES128_32_1100);

	TCCHSM_EncryptKey(iv, key_aes128, encryptedKey_aes128, KEY_SIZE_128);
	if (OSAL_MemCmp(encryptedKey_aes128, enckey_aes128, sizeof(enckey_aes128)) != 0) {
		ELOG("Fail encrypt key by RootKey\n");
		return TCCHSM_ERR;
	}

	TCCHSM_SetEncryptedKey(keyIndex, CORE_Key, iv, encryptedKey_aes128, KEY_SIZE_128);
	TCCHSM_SetMode(
		keyIndex, AES_128, CBC, No_Residual_Block_Processing_For_AES, No_Solitary_Block_Processing);
	TCCHSM_SetIV(keyIndex, iv, KEY_SIZE_128);
	TCCHSM_RunCipher(keyIndex, ENCRYPTION, Plain_Text_0000_32, dstBuf, srcSize, PAD_NONE);
	if (OSAL_MemCmp(dstBuf, AES128_32_1100, sizeof(AES128_32_1100)) != 0) {
		ELOG("Fail AES128 test by EncKey\n");
		return TCCHSM_ERR;
	}
	TCCHSM_RunCipher(keyIndex, DECRYPTION, AES128_32_1100, dstBuf, srcSize, PAD_NONE);
	if (OSAL_MemCmp(dstBuf, Plain_Text_0000_32, sizeof(Plain_Text_0000_32)) != 0) {
		ELOG("Fail AES128 test by EncKey\n");
		return TCCHSM_ERR;
	}

	DLOG("Success EncKey test\n");

	return TCCHSM_OK;
}

int32 TCCHSM_SHA256_Test(void)
{
	uint8 dstBuf[48] = {
		0,
	};
	uint32 srcSize = 0;
	uint32 flag = 0;

	DLOG("Start SHA256 test\n");

	srcSize = sizeof(msg_sha256);

	flag = SHA256_FLAG_FIRST | SHA256_FLAG_LAST;
	TCCHSM_RunSHA256(msg_sha256, dstBuf, srcSize, flag);
	if (OSAL_MemCmp(dstBuf, result_sha256, sizeof(result_sha256)) != 0) {
		ELOG("Fail SHA256 test\n");
		return TCCHSM_ERR;
	}

	DLOG("Success SHA256 test\n");

	return TCCHSM_OK;
}

void TCCHSM_RNG_Test(void)
{
	uint32 rng[4] = {
		0,
	};
	uint32 rngSize = 16;

	TCCHSM_GetRand(rng, rngSize);

	DLOG("%x %x %x %x\n", rng[0], rng[1], rng[2], rng[3]);

	return;
}

void TCCHSM_Full_Test(int cnt)
{
	int i;
	int32 ret = TCCHSM_OK;

	for (i = 0; i < cnt; i++) {
		TCCHSM_RNG_Test();

		ret |= TCCHSM_AES128_Test();
		ret |= TCCHSM_CMAC_Test();
		ret |= TCCHSM_EncKey_Test();
		ret |= TCCHSM_SHA256_Test();
		if (ret != TCCHSM_OK) {
			ELOG("Fail test(%d, %d)\n", i, cnt);
			return;
		}
	}

	DLOG("Success test(%d, %d)\n", i, cnt);

	return;
}

int32 TCCHSM_Test(uint8 *cmd)
{
	int32 ret = TCCHSM_OK;

	TCCHSM_Init();

	DLOG("cmd:%s\n", cmd);

	if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"aes128") == 0) {
		TCCHSM_AES128_Test();
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"cmac") == 0) {
		TCCHSM_CMAC_Test();
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"enckey") == 0) {
		TCCHSM_EncKey_Test();
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"sha256") == 0) {
		TCCHSM_SHA256_Test();
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"rng") == 0) {
		TCCHSM_RNG_Test();
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"full") == 0) {
		TCCHSM_Full_Test(1);
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"aging") == 0) {
		TCCHSM_Full_Test(10000);
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"otp") == 0) {
		uint32 otpAddr = 0x00000004U;
		uint32 otpSize = 16U;

		TCCHSM_WriteOTP(otpAddr, (uint32 *)key_aes128, otpSize);

		DLOG("%x\n", otpSize);
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"writeRK") == 0) {
		uint32 otpRootKey[4] = {0xABCDEF01, 0x23456789, 0x89ABCDEF, 0x01234567};
		uint32 otpRootKeySize = 16U;

		TCCHSM_WriteRootKey(otpRootKey, otpRootKeySize);
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"checkKLRK") == 0) {
		uint32 klRootKeyIndex = 0U;

		TCCHSM_CheckKLRootKey(klRootKeyIndex);
	} else if (OSAL_StrCmp((const int8 *)cmd, (const int8 *)"otpimage") == 0) // TEST CMD : write OTP Image using
																 // SRAM1
	{
		uint32 otpSize = sizeof(otpImage);

		ret = TCCHSM_WriteOTPImage(otpImage, otpSize);

		if (ret == 0) {
			printf("OTP fuse OK!!\n");
		} else {
			printf("OTP fuse Fail...\n");
		}

		DLOG("%x\n", otpSize);
	}

	// TCCHSM_Close();

	return TCCHSM_OK;
}
#else
int32 TCCHSM_Test(uint8 *cmd)
{
	DLOG("%s is not supported\n", cmd);
	return TCCHSM_ERR_UNSUPPORT_FUNC;
}
#endif

#endif
