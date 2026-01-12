/****************************************************************************
 *   FileName    : HAL_ADCKey.c
 *   Description : HAL ADC key device using ADC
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
*    2016/10/31     0.1            created                      hskim
*******************************************************************************/
#include <types.h>
#include <osal.h>
#include "bsp.h"
#include "HAL_API.h"
#include "HAL_devices.h"
#include "HAL_ADCKey.h"
#include "mt_adc.h"
//#include "tcc_adc_event.h"
#include "debug.h"
#include "gpio.h"


#ifdef USE_HAL_ADC_KEY

//#define ADCKEY_DEBUG
#ifdef ADCKEY_DEBUG
#define ADCKEY_DBG(fmt, args...)   printf(fmt, ## args)
#else
#define ADCKEY_DBG(fmt, args...)   do {} while(0)
#endif

static Hal_ADCKeyType HalADCKey_Main;

//static int32 adc_key_pad_type = KEYPAD_MANY_PUSHKEY; //Msg(4:3218) File scope static, 'key_pad_type', only accessed in one function. MISRA-C:2004 Rule 8.7

static tcc_keyinfo tcc_key = {-1, 0, 0, 0, 0};

static int32 ADCKey_Getkeycodebyscancode(int32 ch, uint32 adcdata);
static int32 ADCKey_Scan(int32 *key_val, int32 *key_pressed);
static void ADCKey_ResetKeystatus (void);

#if defined(TCC803X_KEY)

	static struct tcc_button buttons0[5] = {
		{ 0x00,  0x83, KEY_ENTER},
		{0x266, 0x2EE, KEY_SCAN},
		{0x732, 0x8CC, KEY_SETUP},
		{0x9E5, 0xC18, KEY_MENU},
		{0xD4A, 0xFA0, KEY_DISP},
	};
	
	static struct tcc_button buttons1[4] = {
		{ 0x6B,  0x83, KEY_TRACKDOWN},
		{0x732, 0x8CC, KEY_TRACKUP},
		{0x9E5, 0xC18, KEY_FOLDERDOWN},
		{0xD4A, 0xFA0, KEY_FOLDERUP},
	};
	
	static struct tcc_button buttons2[4] = {
		{ 0x00,  0x83, KEY_POWER},
		{0x732, 0x8CC, KEY_RADIO},
		{0x9E5, 0xC18, KEY_MEDIA},
		{0xD4A, 0xFA0, KEY_PHONE},
	};
	
	static struct tcc_button buttons3[6] = {
		{ 0x6B,  0x83, KEY_1},
		{0x266, 0x2EE, KEY_2},
		{0x52B, 0x651, KEY_3},
		{0x732, 0x8CC, KEY_4},
		{0x9E5, 0xC18, KEY_5},
		{0xD4A, 0xFA0, KEY_6},
	};
#endif


static int32 ADCKey_Getkeycodebyscancode(int32 ch, uint32 adcdata)
{
	uint32 i;
	int32 key = -1;
	int32 data=0;

	data = (adcdata & 0x00000FFF);
    
	switch(ch)
	{
		case 0: //ch 2 //MC_FRT_ADKEY1
			for (i = 0; i < (sizeof(buttons0)/sizeof(tcc_button)); i++) {
				if ((data >= buttons0[i].s_scancode) && (data <= buttons0[i].e_scancode))
				{
					key = buttons0[i].vkcode;
					ADCKEY_DBG("(adc key (%d) : 0x%x\n", ch, key);
					break;
				}
			}
			break;
		#if defined(TCC803X_KEY)
		case 1: //ch 3 //MC_FRT_ADKEY2
			for (i = 0; i < (sizeof(buttons1)/sizeof(tcc_button)); i++) {
				if ((data >= buttons1[i].s_scancode) && (data <= buttons1[i].e_scancode))
				{
					key = buttons1[i].vkcode;
					ADCKEY_DBG("(adc key (%d) : 0x%x\n", ch, key);
					break;
				}
			}
			break;
		#endif
		#if defined(TCC803X_KEY)
		case 2: //ch 4 //MC_FRT_ADKEY3
			for (i = 0; i < (sizeof(buttons2)/sizeof(tcc_button)); i++) {
				if ((data >= buttons2[i].s_scancode) && (data <= buttons2[i].e_scancode))
				{
					key = buttons2[i].vkcode;
					ADCKEY_DBG("(adc key (%d) : 0x%x\n", ch, key);
					break;
				}
			}
			break;
		#endif
		#if defined(TCC803X_KEY)
		case 3: //ch 5 //MC_FRT_ADKEY4
			for (i = 0; i < (sizeof(buttons3)/sizeof(tcc_button)); i++) {
				if ((data >= buttons3[i].s_scancode) && (data <= buttons3[i].e_scancode))
				{
					key = buttons3[i].vkcode;
					ADCKEY_DBG("(adc key (%d) : 0x%x\n", ch, key);
					break;
				}
			}
			break;
		#endif
		default :
			ADCKEY_DBG("%s : Wrong parameter - %d\n", __func__, ch);
			break;
	}
	//if (key > -1)
		//ADCKEY_DBG("(adc key (%d) : %d\n", num, key);
	return key;
}

static int32 ADCKey_Scan(int32 *key_val, int32 *key_pressed)
{
	uint32 read_buf[MAX_ADC_KEY]={0}; //CS : Uninitialized Variable
#ifdef TCC803X_KEY
	uint32 *dev_read_buf = NULL;
#else
	uint32 *pbuf = &read_buf[0];
	int32 key_mask=0;
#endif
	int32 ret_key = -1;
	int32 key = -1;
	int32 i;
	int32 key_checked = 0;

	#if defined(TCC803X_KEY)
	//key_mask = 0; //key_mask is not needed for tcc803x adc driver.
	#endif

#ifdef TCC803X_KEY

	dev_read_buf = mt_adc_auto_scan();

	for (i=0; i<MAX_ADC_KEY; i++)
	{
		switch (i)
		{
			case 0:
				read_buf[i]= (dev_read_buf[ADC_CHANNEL0]&0xfff);
				break;
			case 1:
				read_buf[i]= (dev_read_buf[ADC_CHANNEL1]&0xfff);
				break;
			case 2:
				read_buf[i]= (dev_read_buf[ADC_CHANNEL2]&0xfff);
				break;
			case 3:
				read_buf[i]= (dev_read_buf[ADC_CHANNEL10]&0xfff);
				break;	
			default:
				break;
		}
	}
#else
	(void) mt_adc_auto_scan(0, pbuf, key_mask);
#endif
	//if(ret != 0) //CS : Unused Value
	{
		//ADCKEY_DBG("mt_adc_auto_scan() is failed(%d)\n", ret);
	}
	//else //CS : Unused Value
	{
		for (i=0; i<MAX_ADC_KEY; i++) {
				
			key = ADCKey_Getkeycodebyscancode(i, read_buf[i]);
			if (key > 0)
			{
				if((tcc_key.key_pressed == KEY_RELEASED)  && (tcc_key.old_key != key)) //first pressed
				{
					ADCKEY_DBG("Key info[%d] : [Pressed]old_key = %d / cur_key=%d\n", i, tcc_key.old_key, key);
					tcc_key.old_key = key;
					tcc_key.ch = i;
					tcc_key.key_pressed = KEY_PRESSED;
					tcc_key.key_status = KEY_CHECK; // to verify
					tcc_key.key_chk_cnt = 0;
					//*key_val = tcc_key.old_key[i];
					*key_pressed = 0;
					ret_key = -1;
				}
				else if ((tcc_key.key_pressed == KEY_PRESSED)  && (tcc_key.old_key == key)) //keep pressed
				{
					if (tcc_key.key_status == KEY_CHECK)
					{
						if(tcc_key.key_chk_cnt > 5)
						{
							ADCKEY_DBG("Key info[%d] : [chk]ch = %d / old_key = %d / cur_key=%d\n", i, tcc_key.ch, tcc_key.old_key, key);
							tcc_key.key_status = KEY_PRESSED;
							tcc_key.key_chk_cnt = 0;
							*key_val = tcc_key.old_key;
							*key_pressed = 1;
							ret_key = 0;
							key_checked = 1;
							//break;
						}
						else
						{
							tcc_key.key_chk_cnt++;
						}
					}
					else {
						tcc_key.key_status = KEY_PRESSING;
						*key_val = tcc_key.old_key;
						*key_pressed = 1;
						ret_key = -1;
					}
					ADCKEY_DBG("Key info[%d] : [Pressing]old_key = %d / cur_key=%d\n", i, tcc_key.old_key, key);
				}
				else
				{
					if((tcc_key.key_status == KEY_PRESSED) || (tcc_key.key_status == KEY_PRESSING))
					{
						ADCKEY_DBG("Key info[%d] : [Released_1]ch = %d / old_key = %d / cur_key=%d\n", i, tcc_key.ch, tcc_key.old_key, key);
						tcc_key.key_pressed = KEY_RELEASED;
						tcc_key.key_status = KEY_RELEASED;
						tcc_key.key_chk_cnt = 0;
						*key_val = tcc_key.old_key;
						*key_pressed = 0;
						ret_key = 0;
						key_checked = 1;
						//break;
					}
					else {
						ADCKEY_DBG("Key info[%d](No pressed key) : [Released_1]ch = %d / old_key = %d / cur_key=%d\n", i, tcc_key.ch, tcc_key.old_key, key);
						tcc_key.old_key = -1;
						tcc_key.key_pressed = KEY_RELEASED;
						tcc_key.key_status = KEY_RELEASED;
						key_checked = 0;
					}
				}
				ADCKEY_DBG("Key info[%d] : ch = %d / old_key = %d / cur_key=%d / pressed=%d\n", i, tcc_key.ch, tcc_key.old_key, key, tcc_key.key_pressed);
			}
			else
			{
				if(tcc_key.key_status == NULL)
				{
					ADCKey_ResetKeystatus();
					ret_key = -1;
				}
				else if((tcc_key.key_status > KEY_CHECK) && (tcc_key.old_key > 0) && (tcc_key.ch == i)) //released
				{
					ADCKEY_DBG("Key info[%d] : [Released_2]ch = %d /old_key = %d / cur_key=%d\n", i, tcc_key.ch, tcc_key.old_key, key);
					*key_val = tcc_key.old_key;
					*key_pressed = 0;
					ADCKey_ResetKeystatus();
					ret_key = 0;
					key_checked = 1;
					//break;
				}
				else
				{
					ret_key = -1; //none key
				}
			}

			if (key_checked == 1) //stop scaning key
			{
				key_checked = 0; //key detected
				break;
			}
			else //keep scaning key
			{
				; //none key
			}
		}
	}

	return ret_key;
}

static void ADCKey_ResetKeystatus (void)
{
	tcc_key.old_key = -1;
	tcc_key.key_pressed=KEY_RELEASED;
	tcc_key.key_status=KEY_RELEASED;
	tcc_key.key_chk_cnt=0;
	tcc_key.ch = 0;
}

int32 ADCKey_Open(uint32 OPTIONS)
{
	int32 lRet;
#if (TCC_EVM_BD_VERSION >= TCC803x_BD_VER_0_1)	
	static int32 adc_key_pad_type = KEYPAD_MANY_PUSHKEY;
#endif
	lRet = HAL_OK;
	
	HalADCKey_Main.gHALADCKeyStatus = HAL_DEVICE_ST_NO_OPEN; //CS : Useless Assignment - Modify initial value

	if (OPTIONS  != NULL )
	{
		lRet = HAL_ERR_NOT_SUPPORTED;
	}
	else
	{
		HalADCKey_Main.gHALADCOpenOptions  = OPTIONS;
		HalADCKey_Main.gHALADCKeyStatus = HAL_DEVICE_ST_OPENED;
		// open driver
	}
#if (TCC_EVM_BD_VERSION >= TCC803x_BD_VER_0_1)
	//check key type
    (void)gpio_config(TCC_GPK((uint32)5), GPIO_FUNC((uint32)0)|GPIO_INPUT|GPIO_INPUTBUF_EN);
	adc_key_pad_type = gpio_get(TCC_GPK(5));

	ADCKEY_DBG("OPEN : adc_key_pad_type = %d\n",adc_key_pad_type);

	if(adc_key_pad_type == KEYPAD_ONLY_ROTARY)
	{	
		OSAL_MemSet(&buttons0[0], 0x00, sizeof(tcc_button));
		buttons0[0].s_scancode = 0x9E5;
		buttons0[0].e_scancode = 0xC18;
		buttons0[0].vkcode = KEY_POWER;

		OSAL_MemSet(&buttons1[0], 0x00, sizeof(tcc_button));
		buttons1[1].s_scancode = 0x732;
		buttons1[1].e_scancode = 0x8CC;
		buttons1[1].vkcode = KEY_MODE;
		buttons1[2].s_scancode = 0x9E5;
		buttons1[2].e_scancode = 0xC18;
		buttons1[2].vkcode = KEY_5;
		buttons1[3].s_scancode = 0xD4A;
		buttons1[3].e_scancode = 0xFA0;
		buttons1[3].vkcode = KEY_6;		
		OSAL_MemSet(&buttons2[0], 0x00, sizeof(tcc_button)); //QAC
		buttons2[0].s_scancode = 0x00;
		buttons2[0].e_scancode = 0x83;
		buttons2[0].vkcode = KEY_ENTER;
	}
 #endif
	return lRet;
}

int32 ADCKey_Read(uint8 *buff, uint32 size)
{
	int32 lRet;
	int32 ret_key = -1;

	lRet = HAL_OK;

	if (HalADCKey_Main.gHALADCKeyStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		if ( buff !=0)
		{
			OSAL_MemCopy(buff, &ret_key, size);
		}
		else
		{
			lRet = HAL_ERR_BAD_PARAMETER;
		}
	}

	return lRet;
}

int32 ADCKey_Close(void)
{
	int32 lRet;

	if (HalADCKey_Main.gHALADCKeyStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		//CS : Redundant Condition - Remove redundant if statement.
		HalADCKey_Main.gHALADCKeyStatus = HAL_DEVICE_ST_NO_OPEN;
		//close driver
		lRet = HAL_OK;
	}

	return lRet;
}

int32 ADCKey_Ioctl(uint32 OPT, void* PAR1, void* PAR2, void* PAR3, void* PAR4)
{
	int32 lRet;

	lRet = HAL_OK;

	if (HalADCKey_Main.gHALADCKeyStatus != HAL_DEVICE_ST_OPENED )
	{
		lRet = HAL_ERR_NOT_OPENED;
	}
	else
	{
		switch (OPT)
		{
			case HAL_IO_ADCKEY_READ:
				{
					int32 ret_key = -1;
					int32 key_val = -1;
					int32 key_pressed = -1;

					ret_key = ADCKey_Scan(&key_val, &key_pressed);
					if(ret_key == HAL_OK) {
						*((uint32 *)PAR3) = key_val;
						*((uint32 *)PAR4) = key_pressed;
					} else {
						lRet = HAL_ERR_DEVICE_BUSY;
					}
				}
				break;

			default:
				break;
		}
	}

	return lRet;
}
#endif
