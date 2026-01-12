/****************************************************************************************
 *   FileName    : tcc_ipc_protocol.c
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
#include <app_cfg.h>
#include <types.h>

#if (SERVICE_IPC_EN == 1)

#include "HAL_API.h"
#include "HAL_IPC.h"
#include "tcc_ipc_protocol.h"
#include "debug.h"
#include "tcc_ipc_typedef.h"

tcc_ipc_ch_info ipc_ch_info[IPC_SVC_CH_MAX] = {
#ifdef IPC_CA53_S
	{IPC_SVC_CH_RESERVED0, NULL},
#endif
#ifdef IPC_CA53_NS
	{IPC_SVC_CH_MAIN, NULL},
#endif
#ifdef IPC_CA7_S
	{IPC_SVC_CH_RESERVED1, NULL},
#endif
#ifdef IPC_CA7_NS
	{IPC_SVC_CH_SUB, NULL},
#endif
#ifdef IPC_CM4_NS
	{IPC_SVC_CH_M4, NULL},
#endif
};

static struct tcc_ipc_cb_func cb_func[IPC_SVC_CH_MAX][IPC_PROCESS_NUM];
static uint8 packet_receive[IPC_SVC_CH_MAX][IPC_MAX_PACKET_SIZE];

static uint16 tcc_ipc_calc_crc16(const uint8 *buffer, uint32 length, uint16 init);

void tcc_ipc_register_cb_func(IPC_SVC_CH ch, uint8 id, tcc_ipc_call_back func, void *arg1, void *arg2)
{
	cb_func[ch][id].ipc_cb_func = func;
	cb_func[ch][id].arg1 = arg1;
	cb_func[ch][id].arg2 = arg2;
}

static uint16 tcc_ipc_calc_crc16(const uint8 *buffer, uint32 length, uint16 init)
{
	uint16 crcCode = init;
	uint32 i;
	static const uint16 _crc16Table[256] = {
		0x0000U, 0x1021U, 0x2042U, 0x3063U, 0x4084U, 0x50a5U, 0x60c6U, 0x70e7U,
		0x8108U, 0x9129U, 0xa14aU, 0xb16bU, 0xc18cU, 0xd1adU, 0xe1ceU, 0xf1efU,
		0x1231U, 0x0210U, 0x3273U, 0x2252U, 0x52b5U, 0x4294U, 0x72f7U, 0x62d6U,
		0x9339U, 0x8318U, 0xb37bU, 0xa35aU, 0xd3bdU, 0xc39cU, 0xf3ffU, 0xe3deU,
		0x2462U, 0x3443U, 0x0420U, 0x1401U, 0x64e6U, 0x74c7U, 0x44a4U, 0x5485U,
		0xa56aU, 0xb54bU, 0x8528U, 0x9509U, 0xe5eeU, 0xf5cfU, 0xc5acU, 0xd58dU,
		0x3653U, 0x2672U, 0x1611U, 0x0630U, 0x76d7U, 0x66f6U, 0x5695U, 0x46b4U,
		0xb75bU, 0xa77aU, 0x9719U, 0x8738U, 0xf7dfU, 0xe7feU, 0xd79dU, 0xc7bcU,
		0x48c4U, 0x58e5U, 0x6886U, 0x78a7U, 0x0840U, 0x1861U, 0x2802U, 0x3823U,
		0xc9ccU, 0xd9edU, 0xe98eU, 0xf9afU, 0x8948U, 0x9969U, 0xa90aU, 0xb92bU,
		0x5af5U, 0x4ad4U, 0x7ab7U, 0x6a96U, 0x1a71U, 0x0a50U, 0x3a33U, 0x2a12U,
		0xdbfdU, 0xcbdcU, 0xfbbfU, 0xeb9eU, 0x9b79U, 0x8b58U, 0xbb3bU, 0xab1aU,
		0x6ca6U, 0x7c87U, 0x4ce4U, 0x5cc5U, 0x2c22U, 0x3c03U, 0x0c60U, 0x1c41U,
		0xedaeU, 0xfd8fU, 0xcdecU, 0xddcdU, 0xad2aU, 0xbd0bU, 0x8d68U, 0x9d49U,
		0x7e97U, 0x6eb6U, 0x5ed5U, 0x4ef4U, 0x3e13U, 0x2e32U, 0x1e51U, 0x0e70U,
		0xff9fU, 0xefbeU, 0xdfddU, 0xcffcU, 0xbf1bU, 0xaf3aU, 0x9f59U, 0x8f78U,
		0x9188U, 0x81a9U, 0xb1caU, 0xa1ebU, 0xd10cU, 0xc12dU, 0xf14eU, 0xe16fU,
		0x1080U, 0x00a1U, 0x30c2U, 0x20e3U, 0x5004U, 0x4025U, 0x7046U, 0x6067U,
		0x83b9U, 0x9398U, 0xa3fbU, 0xb3daU, 0xc33dU, 0xd31cU, 0xe37fU, 0xf35eU,
		0x02b1U, 0x1290U, 0x22f3U, 0x32d2U, 0x4235U, 0x5214U, 0x6277U, 0x7256U,
		0xb5eaU, 0xa5cbU, 0x95a8U, 0x8589U, 0xf56eU, 0xe54fU, 0xd52cU, 0xc50dU,
		0x34e2U, 0x24c3U, 0x14a0U, 0x0481U, 0x7466U, 0x6447U, 0x5424U, 0x4405U,
		0xa7dbU, 0xb7faU, 0x8799U, 0x97b8U, 0xe75fU, 0xf77eU, 0xc71dU, 0xd73cU,
		0x26d3U, 0x36f2U, 0x0691U, 0x16b0U, 0x6657U, 0x7676U, 0x4615U, 0x5634U,
		0xd94cU, 0xc96dU, 0xf90eU, 0xe92fU, 0x99c8U, 0x89e9U, 0xb98aU, 0xa9abU,
		0x5844U, 0x4865U, 0x7806U, 0x6827U, 0x18c0U, 0x08e1U, 0x3882U, 0x28a3U,
		0xcb7dU, 0xdb5cU, 0xeb3fU, 0xfb1eU, 0x8bf9U, 0x9bd8U, 0xabbbU, 0xbb9aU,
		0x4a75U, 0x5a54U, 0x6a37U, 0x7a16U, 0x0af1U, 0x1ad0U, 0x2ab3U, 0x3a92U,
		0xfd2eU, 0xed0fU, 0xdd6cU, 0xcd4dU, 0xbdaaU, 0xad8bU, 0x9de8U, 0x8dc9U,
		0x7c26U, 0x6c07U, 0x5c64U, 0x4c45U, 0x3ca2U, 0x2c83U, 0x1ce0U, 0x0cc1U,
		0xef1fU, 0xff3eU, 0xcf5dU, 0xdf7cU, 0xaf9bU, 0xbfbaU, 0x8fd9U, 0x9ff8U,
		0x6e17U, 0x7e36U, 0x4e55U, 0x5e74U, 0x2e93U, 0x3eb2U, 0x0ed1U, 0x1ef0U
	};
	
	if (buffer != NULL) {
		uint32 temp;
		for (i = 0; i < length; i++) {
			temp = ((crcCode >> 8) ^ buffer[i]) & 0xff;
			crcCode = _crc16Table[temp] ^ (crcCode << 8);
		}
	}

	return crcCode;
}

int32 tcc_ipc_packet_parser(IPC_SVC_CH ch)
{
	int32 ret = IPC_SUCCESS;
	uint16 crc1, crc2, cmd1, cmd2, totalLength, dataLength;

	dataLength = (uint16)((((uint16)packet_receive[ch][7]) << 8) | ((uint16)packet_receive[ch][8]));
	if(dataLength == 0) {
		dataLength++; //dummy data length	
	}
	
	totalLength = (uint16)(IPC_PACKET_PREPARE_SIZE + dataLength);
	if (totalLength < (IPC_MAX_PACKET_SIZE-1)) {
		crc1 = tcc_ipc_calc_crc16(&packet_receive[ch][0], totalLength, 0);
		crc2 = (uint16)((uint16)((uint16)packet_receive[ch][totalLength] << 8) | (uint16)(packet_receive[ch][totalLength+1]));

		if (crc1 == crc2)
		{
			if ((packet_receive[ch][0] == IPC_SYNC) && (packet_receive[ch][1] == IPC_START1) && (packet_receive[ch][2] == IPC_START2)) {
				cmd1 = (uint16)((uint16)((uint16)packet_receive[ch][3] << 8) | (uint16)packet_receive[ch][4]);
				cmd2 = (uint16)((uint16)((uint16)packet_receive[ch][5] << 8) | (uint16)packet_receive[ch][6]);
				if(cb_func[ch][cmd1].ipc_cb_func != 0) // null pointer checking
				{
					cb_func[ch][cmd1].ipc_cb_func(cmd2, &packet_receive[ch][9], dataLength);
				}
			}
		}
	} else {
		ret = IPC_ERR_READ;
	}

	//Mem_Set((void *)&packet_receive[0], (CPU_INT08U)0x00,  (CPU_SIZE_T)sizeof(packet_receive));

	return ret;
}

int32 tcc_ipc_send_packet(IPC_SVC_CH ch, uint16 cmd1, uint16 cmd2, const uint8* data, uint16 length)
{
	int32 cnt, halRet, ret = IPC_SUCCESS;
	uint32 packet_size;
	uint16 crc;
	static uint8 packet_send[IPC_MAX_PACKET_SIZE];
	static uint32 cmd[8];

	if (length >= (IPC_MAX_PACKET_SIZE - IPC_PACKET_PREFIX_SIZE)) {
		ret = IPC_ERR_ARGUMENT;
	} else {
		// packaging the ipc packet
		packet_send[0] = IPC_SYNC;
		packet_send[1] = IPC_START1;
		packet_send[2] = IPC_START2;
		packet_send[3] = (uint8)((cmd1 >> 8) & 0xFF);
		packet_send[4] = (uint8)(cmd1 & 0xFF);
		packet_send[5] = (uint8)((cmd2 >> 8) & 0xFF);
		packet_send[6] = (uint8)(cmd2 & 0xFF);
		packet_send[7] = (uint8)((length >> 8) & 0xFF);
		packet_send[8] = (uint8)(length & 0xFF);

		if ((length == 0) || (data == NULL)) {
			packet_send[IPC_PACKET_PREPARE_SIZE] = NULL; //dummy data
			cnt=1; //CS:Useless Assignment - Remove initialized value //dummy data length
			packet_size = IPC_PACKET_PREFIX_SIZE + 1;
		} else {
			for (cnt=0; cnt < length; cnt++) {
				packet_send[IPC_PACKET_PREPARE_SIZE+cnt] = data[cnt];
			}
			packet_size = IPC_PACKET_PREFIX_SIZE + length;
		}

		crc = tcc_ipc_calc_crc16(&packet_send[0], (packet_size-2), 0);
		packet_send[IPC_PACKET_PREPARE_SIZE+cnt] =  (uint8)((crc >> 8) & 0xFF);
		packet_send[IPC_PACKET_PREPARE_SIZE+cnt+1] = (uint8)(crc & 0xFF);

		// packaging the ipc command
		cmd[0] = IPC_APP_ID_IPC; /* IPC */
		cmd[1] = 0; /* sequence ID */
		cmd[2] = (WRITE_CMD<<16)|(IPC_WRITE);
		cmd[3] = packet_size;
		cmd[4] = 0;
		cmd[5] = 0;
		cmd[6] = 0;
		cmd[7] = 0;

		// send the ipc packet
		halRet = HAL_Ioctl(ipc_ch_info[ch].halHandle, IOCTL_IPC_WRITE, (void *)&cmd[0], (void *)&packet_send[0], (void *)&packet_size, 0);
		if(halRet != HAL_OK) {
			ret = IPC_ERR_WRITE;
		}
	}

	return ret;
}

int32 tcc_ipc_receive_packet(IPC_SVC_CH ch)
{
	int32 ret = IPC_ERR_COMMON;
	uint16 packet_size = IPC_PACKET_PREPARE_SIZE;

	ret = HAL_Read(ipc_ch_info[ch].halHandle, &packet_receive[ch][0], packet_size);
	
	if (ret > 0) {
		//packet_size = ((packet_receive[7] << 8) | (packet_receive[8])) + 2; // 2 is crc byte
		packet_size = (uint16)((uint16)((uint16)packet_receive[ch][7] << 8) | (uint16)(packet_receive[ch][8]));
		if (packet_size > (IPC_MAX_PACKET_SIZE-IPC_PACKET_PREPARE_SIZE-2/* crc byte */))		
		{
			ret = IPC_ERR_READ; //IPC read size error		
		}
		else
		{
			if (packet_size < 1) {
				packet_size = 1 + 2; // 1 is data length , 2 is crc byte
			} else {
				packet_size += 2; // 2 is crc byte
			}
			
			(void) HAL_Read(ipc_ch_info[ch].halHandle, &packet_receive[ch][9], packet_size);
			ret = packet_size + IPC_PACKET_PREPARE_SIZE;
		}
	}

	return ret;
}
#else
int32 tcc_ipc_send_packet(int32 ch, uint16 cmd1, uint16 cmd2, const uint8* data, uint16 length)
{
	return -1;
}
#endif
