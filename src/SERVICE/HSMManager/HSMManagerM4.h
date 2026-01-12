/****************************************************************************
 *   FileName    : HSMManager.h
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

#ifndef _HSMMANAGER_H_
#define _HSMMANAGER_H_

#define TCCHSM_CIPHER_SRC_MAX 300
#define TCCHSM_CMAC_CHECKSUM 16
#define TCCHSM_SHA256_CHECKSUM 32
#define TCCHSM_RNG_MAX 32

typedef enum _TCCHSM_ERROR {
	TCCHSM_OK = 0,
	TCCHSM_ERR = -1,
	TCCHSM_ERR_INVALID_PARAM = -2,
	TCCHSM_ERR_INVALID_STATE = -3,
	TCCHSM_ERR_INVALID_MEMORY = -4,
	TCCHSM_ERR_UNSUPPORT_FUNC = -5,
	TCCHSM_ERR_SOTB_CIPHER = -6,
	TCCHSM_ERR_OCCUPIED_RESOURCE = -7,
} TCCHSM_ERROR;

typedef enum _CIPHER_ALGO {
	NONE = 0,
	DVB_CSA2 = 1,
	DVB_CSA3 = 2,
	AES_128 = 3,
	DES = 4,
	TDES_128 = 5,
	Multi2 = 6
} CIPHER_ALGO;

typedef enum _CIPHER_OP_MODE {
	ECB = 0,
	CBC = 1,
	Assigned_For_CA_Provider1 = 2,
	Assigned_For_CA_Provider2 = 3,
	CTR_128 = 4,
	CTR_64 = 5
} CIPHER_OP_MODE;

typedef enum _RESDUAL_FOR_AES {
	No_Residual_Block_Processing_For_AES = 0,
	CBC_CS2_For_AES = 1,
	SCTE52_For_AES = 2,
	CTR = 3,
} RESDUAL_FOR_AES;

typedef enum _SMSG {
	No_Solitary_Block_Processing = 0,
	Solitary_Block_handling_Using_IV1 = 1,
	Solitary_Block_handling_Using_IV2 = 2,
	CTR_FOR_AES = 3,
} SMSG;

typedef enum _CIPHER_KEY_SIZE { KEY_SIZE_64 = 8, KEY_SIZE_128 = 16 } CIPHER_KEY_SIZE;

typedef enum _CIPHER_KEY_MODE {
	TCKL = 0,
	CPU_Key = 1,
} CIPHER_KEY_MODE;

typedef enum _CIPHER_KEY_TYPE {
	CORE_Key = 0,
	Multi2_System_Key = 1,
	CMAC_Key = 2,
} CIPHER_KEY_TYPE;

typedef enum _CIPHER_PAD_TYPE {
	PAD_NONE = 0,
	PAD_PKCS7 = 1,
} CIPHER_PAD_TYPE;

typedef enum _CIPHER_RUN_MODE { DECRYPTION = 0, ENCRYPTION = 1 } CIPHER_RUN_MODE;

typedef enum _CMAC_FLAG {
	CMAC_FLAG_NONE = 0,
	CMAC_FLAG_FIRST = 1,
	CMAC_FLAG_LAST = 2,
} CMAC_FLAG;

enum _SHA256_FLAG
{
	SHA256_FLAG_NONE = 0,
	SHA256_FLAG_FIRST = 1,
	SHA256_FLAG_LAST = 2,
} SHA256_FLAG;

extern int32 TCCHSM_Init(void);
extern int32 TCCHSM_Close(void);

extern int32 TCCHSM_GetVersion(uint32* major, uint32* minor);
extern int32
TCCHSM_SetMode(uint32 keyIndex, uint32 algorithm, uint32 opMode, uint32 residual, uint32 sMsg);
extern int32 TCCHSM_SetKey(uint32 keyIndex, uint32 keyType, uint8* key, uint32 keySize);
extern int32 TCCHSM_SetKeyFromOTP(uint32 keyIndex, uint32 keyType, uint32 otpAddr, uint32 keySize);
extern int32 TCCHSM_SetIV(uint32 keyIndex, uint8* iv, uint32 ivSize);
extern int32 TCCHSM_RunCipher(
	uint32 keyIndex, uint32 enc, uint8* srcBuf, uint8* dstBuf, uint32 srcSize, uint32 padType);
extern int32
TCCHSM_RunCMAC(uint32 keyIndex, uint8* srcBuf, uint8* dstBuf, uint32 srcSize, uint32 flag);
extern int32 TCCHSM_RunSHA256(uint8* srcBuf, uint8* dstBuf, uint32 srcSize, uint32 flag);

extern int32 TCCHSM_WriteOTP(uint32 otpAddr, uint32* otpBuf, uint32 otpSize);
extern int32 TCCHSM_GetRand(uint32* rng, uint32 rngSize);

#endif /* _HSMMANAGER_H_ */
