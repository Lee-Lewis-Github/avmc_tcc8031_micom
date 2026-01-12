/****************************************************************************
 *   FileName    : bsp.c
 *   Description : Board Support Package for MICOM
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


#include "types.h"
#include "pll_config.h"
#include "clock.h"
#include "tcc_ckc.h"
#include "reg_phys.h"
#include "debug.h"
#include <bsp_int.h>
#include "device_share_config.h"
#include "uart.h"
#include "pwm.h"
#include "bsp.h"
#include <mmu.h>
#include <i2c.h>
#include <spi.h>
#include <mt_adc.h>
#include <tcc_timer.h>
#include <ictc.h>
#include "tcc_pmgpio.h"

#define REG_TEST_GPSB

typedef enum
{
#ifdef REG_TEST_GPSB
	 TEST_ID_GPSB = 0,
#endif
	 TEST_ID_MAX
} PERI_TYPE;

typedef const struct {
    char name[8];
    word addr;
    unsigned int value;
    unsigned int mask_check_write; 				// 1= bit is normal writable
    unsigned int mask_check_write_protected;	// 1= bit is only writable in protected mode
    char apply_normal_write_test;			// TRUE=> Test the normal writable bits in an RW register
    char apply_protected_write_test;			// TRUE=> Test the write protected bits in an RP register
} register_properties;

typedef const struct {
	char name[8];
	word addr;
	unsigned int chnum;
	unsigned int choffset;
	register_properties * reg_prop;
} register_test;

register_properties dummy_register_properties = {"DUMY", 0x00000000, 0x00000000, 0x00000000, 0x00000000, TRUE, TRUE, TRUE};
#define ADDR_GPSB (0x16900000)
#define ADDR_GPSB_OFFSET (0x10000)
#define NUM_OF_GPSB (0x3)

#define ADDR_OFF_PORT  	(0x00000000ul)
#define ADDR_OFF_STAT  	(0x00000004ul)
#define ADDR_OFF_INTEN 	(0x00000008ul)
#define ADDR_OFF_MODE 	(0x0000000cul)
#define ADDR_OFF_CTRL  	(0x00000010ul)
#define ADDR_OFF_EVTCTL	(0x00000014ul)
#define ADDR_OFF_CCV  	(0x00000018ul)
#define ADDR_OFF_TXBASE 	(0x00000020ul)
#define ADDR_OFF_RXBASE 	(0x00000024ul)
#define ADDR_OFF_PACKET	(0x00000028ul)
#define ADDR_OFF_DMACTR	(0x0000002Cul)
#define ADDR_OFF_DMASTR	(0x00000030ul)
#define ADDR_OFF_DMAICR	(0x00000034ul)

#define RESET_VAL_PORT  	(0x00000000ul)
#define RESET_VAL_STAT  	(0x00000000ul)
#define RESET_VAL_INTEN 	(0x00000000ul)
#define RESET_VAL_MODE  	(0x00000004ul)
#define RESET_VAL_CTRL  	(0x00000000ul)
#define RESET_VAL_EVTCTL	(0x20000000ul)
#define RESET_VAL_CCV   	(0x20000000ul)
#define RESET_VAL_TXBASE	(0x20000000ul)
#define RESET_VAL_RXBASE	(0x20000000ul)
#define RESET_VAL_PACKET	(0x20000000ul)
#define RESET_VAL_DMACTR (0x20000000ul)
#define RESET_VAL_DMASTR (0x20000000ul)	
#define RESET_VAL_DMAICR (0x20000000ul)

#ifdef REG_TEST_GPSB
register_properties gpsb_register_properties[] = {
	  //name,    addr,                          value,                    mask_wr,    mask_wp,   apply_wr, apply_wp
	  // MISC ------------------------- 7
	  {"PORT  ", ADDR_OFF_PORT  , RESET_VAL_PORT  , 0xFFFFFFFF, 0x00000000, TRUE, FALSE },
	  {"STAT  ", ADDR_OFF_STAT  , RESET_VAL_STAT  , 0x0F0F0000, 0x00000000, TRUE, FALSE },
	  {"INTEN ", ADDR_OFF_INTEN  , RESET_VAL_INTEN  , 0x00000000, 0x009F1FFF, TRUE, FALSE  },
	  {"MODE ", ADDR_OFF_MODE  , RESET_VAL_MODE  , 0x00000000, 0x00000070, TRUE, FALSE },
	  {"CTRL   ", ADDR_OFF_CTRL   , RESET_VAL_CTRL   , 0x00000000, 0x0000FFFF, TRUE, FALSE  },
	  {"EVTCTL", ADDR_OFF_EVTCTL  , RESET_VAL_EVTCTL  , 0x00000011, 0x0000F3C7, TRUE, FALSE  },
	  {"CCV  ", ADDR_OFF_CCV  , RESET_VAL_CCV  , 0x00000000, 0xFFFFFF7F, TRUE, FALSE  },
	  {"TXBASE ", ADDR_OFF_TXBASE  , RESET_VAL_TXBASE  , 0x00000000, 0x000F0003, TRUE, FALSE },
	  {"RXBASE ", ADDR_OFF_RXBASE  , RESET_VAL_RXBASE  , 0x00000000, 0x00000000, TRUE, FALSE },
	  {"PACKET ", ADDR_OFF_PACKET  , RESET_VAL_PACKET  , 0x00000000, 0xFFFF0007, TRUE, FALSE },
	  {"DMACTR", ADDR_OFF_DMACTR  , RESET_VAL_DMACTR  , 0x00000000, 0x00000000, TRUE, FALSE },
	  {"DMASTR", ADDR_OFF_DMASTR  , RESET_VAL_DMASTR  , 0x00000000, 0x00000000, TRUE, FALSE },
	  {"DMAICR", ADDR_OFF_DMAICR  , RESET_VAL_DMAICR  , 0x00000000, 0x00000000, TRUE, FALSE },
};
#endif
register_test testperi[TEST_ID_MAX] = 
{
#ifdef REG_TEST_GPSB
	{"BPSB  ", ADDR_GPSB  , NUM_OF_GPSB   , ADDR_GPSB_OFFSET, &gpsb_register_properties },
#endif
	{"PORT  ", ADDR_OFF_PORT  , RESET_VAL_PORT  , 0x00000000, 0x00000000, TRUE, FALSE }
}
 
/* Check the M_CAN & M_TTCAN Register properties */
void m_can_register_test(can_struct *can_ptr, boolean reset_value_test_only)
{
 /* Description:
  * This test function performs the following tests. Both M_CAN and M_TTCAN registers are tested.
  * 1. reset_value_test => - Test if the registers contain proper reset values
  * 2. write_test       => - Test if a Normal WRITE is possible to writable bits(RW) in a register
  *                        - Test if a WRITE is possible to write Protected bits(RP) in a register
  *                        - Test if a Read Only bit is writable in a register
  *                        - Does not modify register content (i.e. restores previous content after test)
  *                        - Therefore M_CAN or M_TTCAN is set temporarily to INIT and CCE Mode! (= M_CAN is disconnected from the bus)
  * Parameters:
  *  - can_ptr             :  pointer to the M_CAN node, of which the registers should be tested
  *  - m_can_regs_only     :  TRUE  => Check only M_CAN specific registers
  *                           FALSE => Check M_CAN and M_TTCAN specific registers
  *  - reset_value_test_only:  TRUE  => Perform only the reset value test
  *                           FALSE => Perform all tests. Reset value and write tests
  * Note:
  *  - function tests M_CAN or M_TTCAN register set based on "can_ptr->is_m_ttcan_node == TRUE/FALSE"
  *	 - Some bits (special cases) are not checked for the writeability to keep the test understandable.
  *	   The comments in the structure definition of m_can_register_properties mention the excluded bits.
  */

  typedef const struct {
    char name[8];
    word addr;
    unsigned int value;
    unsigned int mask_check_write; 				// 1= bit is normal writable
    unsigned int mask_check_write_protected;	// 1= bit is only writable in protected mode
    boolean m_can_only;							// TRUE=> M_CAN register, FALSE=> M_TTCAN specific register
    boolean apply_normal_write_test;			// TRUE=> Test the normal writable bits in an RW register
    boolean apply_protected_write_test;			// TRUE=> Test the write protected bits in an RP register
  } register_properties;
  
  register_properties m_can_register_properties[] = {
		  //name,    addr,             value,            mask_wr,    mask_wp,   m_can, apply_wr, apply_wp
		  // MISC ------------------------- 7
		  {"CREL  ", ADR_M_CAN_CREL  , DEF_M_CAN_CREL  , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"ENDN  ", ADR_M_CAN_ENDN  , DEF_M_CAN_ENDN  , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"DBTP  ", ADR_M_CAN_DBTP  , DEF_M_CAN_DBTP  , 0x00000000, 0x009F1FFF, TRUE, FALSE, TRUE  },
		  {"TEST  ", ADR_M_CAN_TEST  , DEF_M_CAN_TEST  , 0x00000000, 0x00000070, TRUE, FALSE, FALSE },
		  {"RWD   ", ADR_M_CAN_RWD   , DEF_M_CAN_RWD   , 0x00000000, 0x0000FFFF, TRUE, FALSE, TRUE  },
		  {"CCCR  ", ADR_M_CAN_CCCR  , DEF_M_CAN_CCCR  , 0x00000011, 0x0000F3C7, TRUE, FALSE, TRUE  }, // INIT bit(RW) has an update delay. Nevertheless, INIT and CCE bits are implicitly checked during configuration change enable. Therefore, omit these the bits from write test.
		  {"NBTP  ", ADR_M_CAN_NBTP  , DEF_M_CAN_NBTP  , 0x00000000, 0xFFFFFF7F, TRUE, FALSE, TRUE  },
		  // Timestamp & Timeout ---------- 4
		  {"TSCC  ", ADR_M_CAN_TSCC  , DEF_M_CAN_TSCC  , 0x00000000, 0x000F0003, TRUE, FALSE, TRUE  },
		  {"TSCV  ", ADR_M_CAN_TSCV  , DEF_M_CAN_TSCV  , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"TOCC  ", ADR_M_CAN_TOCC  , DEF_M_CAN_TOCC  , 0x00000000, 0xFFFF0007, TRUE, FALSE, TRUE  },
		  {"TOCV  ", ADR_M_CAN_TOCV  , DEF_M_CAN_TOCV  , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  // Misc      -------------------- 3
		  {"ECR   ", ADR_M_CAN_ECR   , DEF_M_CAN_ECR   , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"PSR   ", ADR_M_CAN_PSR   , DEF_M_CAN_PSR   , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"TDCR  ", ADR_M_CAN_TDCR  , DEF_M_CAN_TDCR  , 0x00000000, 0x00007F7F, TRUE, FALSE, TRUE  },
		  // Interrupt -------------------- 4
		  {"IR    ", ADR_M_CAN_IR    , DEF_M_CAN_IR    , 0x3FFFFFFF, 0x3FFFFFFF, TRUE, FALSE, FALSE },// the register is writable. But writing a 1 clears the bit position and so impossible to validate the write. So, omit this register from Write tests
		  {"IE    ", ADR_M_CAN_IE    , DEF_M_CAN_IE    , 0x3FFFFFFF, 0x3FFFFFFF, TRUE, TRUE , FALSE },
		  {"ILS   ", ADR_M_CAN_ILS   , DEF_M_CAN_ILS   , 0x3FFFFFFF, 0x3FFFFFFF, TRUE, TRUE , FALSE },
		  {"ILE   ", ADR_M_CAN_ILE   , DEF_M_CAN_ILE   , 0x00000003, 0x00000003, TRUE, TRUE , FALSE },
		  // Rx Message Handler ----------- 15
		  {"GFC   ", ADR_M_CAN_GFC   , DEF_M_CAN_GFC   , 0x00000000, 0x0000003F, TRUE, FALSE, TRUE  },
		  {"SIDFC ", ADR_M_CAN_SIDFC , DEF_M_CAN_SIDFC , 0x00000000, 0x00FFFFFC, TRUE, FALSE, TRUE  },
		  {"XIDFC ", ADR_M_CAN_XIDFC , DEF_M_CAN_XIDFC , 0x00000000, 0x007FFFFC, TRUE, FALSE, TRUE  },
		  {"XIDAM ", ADR_M_CAN_XIDAM , DEF_M_CAN_XIDAM , 0x00000000, 0x1FFFFFFF, TRUE, FALSE, TRUE  },
		  {"HPMS  ", ADR_M_CAN_HPMS  , DEF_M_CAN_HPMS  , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"NDAT1 ", ADR_M_CAN_NDAT1 , DEF_M_CAN_NDAT1 , 0xFFFFFFFF, 0xFFFFFFFF, TRUE, FALSE, FALSE }, // the register is writable. But writing a 1 clears the bit position and so impossible to validate the write. So, omit this register from write tests
		  {"NDAT2 ", ADR_M_CAN_NDAT2 , DEF_M_CAN_NDAT2 , 0xFFFFFFFF, 0xFFFFFFFF, TRUE, FALSE, FALSE }, // the register is writable. But writing a 1 clears the bit position and so impossible to validate the write. So, omit this register from write tests
		  {"RXF0C ", ADR_M_CAN_RXF0C , DEF_M_CAN_RXF0C , 0x00000000, 0xFF7FFFFC, TRUE, FALSE, TRUE  },
		  {"RXF0S ", ADR_M_CAN_RXF0S , DEF_M_CAN_RXF0S , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"RXF0A ", ADR_M_CAN_RXF0A , DEF_M_CAN_RXF0A , 0x0000003F, 0x0000003F, TRUE, TRUE , FALSE },
		  {"RXBC  ", ADR_M_CAN_RXBC  , DEF_M_CAN_RXBC  , 0x00000000, 0x0000FFFC, TRUE, FALSE, TRUE  },
		  {"RXF1C ", ADR_M_CAN_RXF1C , DEF_M_CAN_RXF1C , 0x00000000, 0xFF7FFFFC, TRUE, FALSE, TRUE  },
		  {"RXF1S ", ADR_M_CAN_RXF1S , DEF_M_CAN_RXF1S , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"RXF1A ", ADR_M_CAN_RXF1A , DEF_M_CAN_RXF1A , 0x0000003F, 0x0000003F, TRUE,  TRUE, FALSE },
		  {"RXESC ", ADR_M_CAN_RXESC , DEF_M_CAN_RXESC , 0x00000000, 0x00000777, TRUE, FALSE, TRUE  },
		  // Tx Message Handler ----------- 13
		  {"TXBC  ", ADR_M_CAN_TXBC  , DEF_M_CAN_TXBC  , 0x00000000, 0x7F3FFFFC, TRUE, FALSE, TRUE  },
		  {"TXFQS ", ADR_M_CAN_TXFQS , DEF_M_CAN_TXFQS , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"TXESC ", ADR_M_CAN_TXESC , DEF_M_CAN_TXESC , 0x00000000, 0x00000007, TRUE, FALSE, TRUE  },
		  {"TXBRP ", ADR_M_CAN_TXBRP , DEF_M_CAN_TXBRP , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"TXBAR ", ADR_M_CAN_TXBAR , DEF_M_CAN_TXBAR , 0xFFFFFFFF, 0xFFFFFFFF, TRUE, FALSE, FALSE }, // bits in this register are writable only for those Tx buffers that are configured via TXBC. Omit this register from write tests as this is a special case.
		  {"TXBCR ", ADR_M_CAN_TXBCR , DEF_M_CAN_TXBCR , 0xFFFFFFFF, 0xFFFFFFFF, TRUE, FALSE, FALSE }, // bits in this register are writable only for those Tx buffers that are configured via TXBC. Omit this register from write tests as this is a special case.
		  {"TXBTO ", ADR_M_CAN_TXBTO , DEF_M_CAN_TXBTO , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"TXBCF ", ADR_M_CAN_TXBCF , DEF_M_CAN_TXBCF , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"TXBTIE", ADR_M_CAN_TXBTIE, DEF_M_CAN_TXBTIE, 0xFFFFFFFF, 0xFFFFFFFF, TRUE,  TRUE, FALSE },
		  {"TXBCIE", ADR_M_CAN_TXBCIE, DEF_M_CAN_TXBCIE, 0xFFFFFFFF, 0xFFFFFFFF, TRUE,  TRUE, FALSE },
		  {"TXEFC ", ADR_M_CAN_TXEFC , DEF_M_CAN_TXEFC , 0x00000000, 0x3F3FFFFC, TRUE, FALSE, TRUE  },
		  {"TXEFS ", ADR_M_CAN_TXEFS , DEF_M_CAN_TXEFS , 0x00000000, 0x00000000, TRUE, FALSE, FALSE },
		  {"TXEFA ", ADR_M_CAN_TXEFA , DEF_M_CAN_TXEFA , 0x0000001F, 0x0000001F, TRUE,  TRUE, FALSE },
		  // M_TTCAN specific registers ---- 17
		  // TT Registers have to be at the END of this array!
		  {"TTTMC ", ADR_M_CAN_TTTMC , DEF_M_CAN_TTTMC , 0x00000000, 0x007FFFFC, FALSE, FALSE, TRUE  },
		  {"TTRMC ", ADR_M_CAN_TTRMC , DEF_M_CAN_TTRMC , 0x00000000, 0xDFFFFFFF, FALSE, FALSE, TRUE  },
		  {"TTOCF ", ADR_M_CAN_TTOCF , DEF_M_CAN_TTOCF , 0x00000000, 0x07FFFFFB, FALSE, FALSE, TRUE  },
		  {"TTMLM ", ADR_M_CAN_TTMLM , DEF_M_CAN_TTMLM , 0x00000000, 0x0FFF0FFF, FALSE, FALSE, TRUE  },
		  {"TURCF ", ADR_M_CAN_TURCF , DEF_M_CAN_TURCF , 0x00000000, 0xBFFFFFFF, FALSE, FALSE, FALSE }, // some bits in this register can be set only on specific conditions and 0 is an illegal value for a few bits. So omitting to keep the test simple and understandable.
		  {"TTOCN ", ADR_M_CAN_TTOCN , DEF_M_CAN_TTOCN , 0x00002FFC, 0x00002FFC, FALSE, FALSE, FALSE }, // bits NIG, ECS and SGT can be set only on specific conditions. Omitting these bits from normal write test for simplicity of test. So the mask value is set accordingly
		  {"TTGTP ", ADR_M_CAN_TTGTP , DEF_M_CAN_TTGTP , 0xFFFFFFFF, 0xFFFFFFFF, FALSE, FALSE, FALSE }, // all the bits in this register are write-protected and are writable only on specific conditions. Omit this register from write tests as this is a special case.
		  {"TTTMK ", ADR_M_CAN_TTTMK , DEF_M_CAN_TTTMK , 0x007FFFFF, 0x007FFFFF, FALSE, TRUE , FALSE },
		  {"TTIR  ", ADR_M_CAN_TTIR  , DEF_M_CAN_TTIR  , 0xFFFFFFFF, 0xFFFFFFFF, FALSE, FALSE, FALSE }, // the register is writable. But writing a 1 clears the bit position and so impossible to validate the write. Therefore, Mask value omits all the bits from write test.
		  {"TTIE  ", ADR_M_CAN_TTIE  , DEF_M_CAN_TTIE  , 0x0007FFFF, 0x0007FFFF, FALSE, TRUE , FALSE },
		  {"TTILS ", ADR_M_CAN_TTILS , DEF_M_CAN_TTILS , 0x0007FFFF, 0x0007FFFF, FALSE, TRUE , FALSE },
		  {"TTOST ", ADR_M_CAN_TTOST , DEF_M_CAN_TTOST , 0x00000000, 0x00000000, FALSE, FALSE, FALSE },
		  {"TURNA ", ADR_M_CAN_TURNA , DEF_M_CAN_TURNA , 0x00000000, 0x00000000, FALSE, FALSE, FALSE },
		  {"TTLGT ", ADR_M_CAN_TTLGT , DEF_M_CAN_TTLGT , 0x00000000, 0x00000000, FALSE, FALSE, FALSE },
		  {"TTCTC ", ADR_M_CAN_TTCTC , DEF_M_CAN_TTCTC , 0x00000000, 0x00000000, FALSE, FALSE, FALSE },
		  {"TTCPT ", ADR_M_CAN_TTCPT , DEF_M_CAN_TTCPT , 0x00000000, 0x00000000, FALSE, FALSE, FALSE },
		  {"TTCSM ", ADR_M_CAN_TTCSM , DEF_M_CAN_TTCSM , 0x00000000, 0x00000000, FALSE, FALSE, FALSE },
  };

  unsigned int i, j, number_of_registers_to_check = 0;
  dword value_read_reg, expected_value_reg, original_value_reg, read_value_witten_to_reg, masked_result, set_value_reg;
  boolean reg_reset_values_ok = TRUE, reg_write_ok = TRUE, reg_write_prot_ok = TRUE;

  if(can_ptr->is_m_ttcan_node == FALSE) {
	  // M_CAN register test
	  CAN_DBG(" M_CAN Version 3.2.1 Register Test\n");
	  CAN_DBG(" M_CAN Base_Addr: 0x%08x\n", can_ptr->base);

	  // this loop counts the number of m_can specific registers
	  for(i=0; i<(int)ARRAYSIZE(m_can_register_properties); i++) { 
		  if(m_can_register_properties[i].m_can_only == TRUE) {
			  number_of_registers_to_check++;
		  }
	  }
  } else {
	  // M_TTCAN register test
	  CAN_DBG(" M_TTCAN Version 3.2.1 Register Test\n");
	  CAN_DBG(" M_CAN Base_Addr: 0x%08x\n", can_ptr->base);
	  number_of_registers_to_check = (int)ARRAYSIZE(m_can_register_properties);
  }


  /* Test - 1 => Test if the registers contain proper reset values
   *   - read value from each register and check if the register contains the proper reset value */
  CAN_DBG(" => Reset value Test: ");

  // for all register do...
  for (i = 0; i < number_of_registers_to_check; i++) {
	  value_read_reg = reg_get(can_ptr, m_can_register_properties[i].addr);
	  expected_value_reg = m_can_register_properties[i].value;
	  if (value_read_reg != expected_value_reg) {
    	  CAN_DBG("\n      Read Error:  %s (0x%03x): read: 0x%08x, expected read: 0x%08x) ", m_can_register_properties[i].name, m_can_register_properties[i].addr, value_read_reg, expected_value_reg);
    	  reg_reset_values_ok = FALSE;
      } // if
  } // for

  if (reg_reset_values_ok == TRUE) { CAN_DBG("PASS"); } // Test-1 completed

  if (reset_value_test_only == TRUE) {
	  CAN_DBG("\n => Number of registers checked: %d\n", number_of_registers_to_check);
	  return; // after the reset_value_test, do not proceed to the write test
  } // if


  /* Test - 2 => Test if a Normal WRITE is possible to writable bits(RW) in a register
   *   - write '1' to all the normal writable bits (RW) and check if write happened
   *   - write '0' to all the normal writable bits (RW) and check if write happened */
  CAN_DBG("\n => Normal writable Bits Test: ");

  // for all register do...
  for (i = 0; i < number_of_registers_to_check; i++) {

	  if (m_can_register_properties[i].apply_normal_write_test == TRUE)
	  {
		  // read the value of the register. This value will be restored at the end of test.
		  original_value_reg = reg_get(can_ptr, m_can_register_properties[i].addr);

		  /* this loop runs twice
		   * 	- run 1: write '1' to all Normal Writable bits and check if write was possible
		   * 	- run 2: write '0' to all Normal Writable bits and check if write was possible */
		  for (j=0 ; j<2; j++) {
			  if (j==0) { // loop run-1
				  set_value_reg = m_can_register_properties[i].mask_check_write;
			  } else {   // loop run-2
				  set_value_reg = 0x0;
			  }

			  reg_set(can_ptr, m_can_register_properties[i].addr, set_value_reg); // write to the Normal Writable bits of the register

			  read_value_witten_to_reg = reg_get(can_ptr, m_can_register_properties[i].addr); // read the value that was just written in the register

			  // do a bitwise AND with the WRITE Mask and the 'new value read' from register and compare
			  masked_result = read_value_witten_to_reg & m_can_register_properties[i].mask_check_write;
			  if (set_value_reg != masked_result) {
				  reg_write_ok = FALSE;
				  CAN_DBG("\n      Write Error: %s (0x%03x): written: 0x%08x, read: 0x%08x, expected read: 0x%08x", (char *) &m_can_register_properties[i].name,
						  m_can_register_properties[i].addr, set_value_reg, read_value_witten_to_reg, set_value_reg);
			  } // if
		  } // for

		  // set the register value to its initial value as the test is complete
		  reg_set_and_check(can_ptr, m_can_register_properties[i].addr, original_value_reg);

	  }// if RW register

  }//for

  if (reg_write_ok == TRUE) { CAN_DBG("PASS"); }	// Test-2 completed message


  /* Test - 3 => Test if a WRITE is possible to write Protected bits(RP) in a register
   * Steps followed :
   * 		- 	enable configuration change mode to enable writes to RP registers
   * 		-	clear all the bits
   * 		- 	write '1' to all the write protected bits (RP) and check if the write happened
   * 		- 	write '0' to all the write protected bits (RP) and check if the write happened
   * 		- 	disable configuration change mode */
  CAN_DBG("\n => Protected writable Bits Test: ");

  // for all registers
  for (i = 0; i < number_of_registers_to_check; i++) {

	  if (m_can_register_properties[i].apply_protected_write_test == TRUE)
	  {
		  // read the original value in the register. This value will be restored at the end of test
		  original_value_reg = reg_get(can_ptr, m_can_register_properties[i].addr);

		  // set CCCR.INIT=1 and CCCR.CCE=1 so that the RP bits can be write enabled.
		  m_can_set_config_change_enable(can_ptr);

		   /* this loop runs twice
		   * 	- run 1: write '1' to all write protected bits and check if write was possible
		   * 	- run 2: write '0' to all write protected bits and check if write was possible
		   */
		  for (j=0 ; j<2; j++) {

			  if (j==0) { // loop run-1
				  set_value_reg = m_can_register_properties[i].mask_check_write_protected;
			  } else {	  // loop run-2
				  set_value_reg = 0x0;
			  }

			  reg_set(can_ptr, m_can_register_properties[i].addr, set_value_reg); // write to the write protected bits of the register

			  read_value_witten_to_reg = reg_get(can_ptr, m_can_register_properties[i].addr); // read the value that was just written in the register

			  // do a bitwise AND with the Write Mask and the 'new value read' from register and compare
			  masked_result = read_value_witten_to_reg & m_can_register_properties[i].mask_check_write_protected;
			  if (set_value_reg != masked_result){
				  reg_write_prot_ok = FALSE;
				  CAN_DBG("\n      Write Error: %s (0x%03x): written: 0x%08x, read: 0x%08x, expected read: 0x%08x", (char *) &m_can_register_properties[i].name,
						  m_can_register_properties[i].addr, set_value_reg, read_value_witten_to_reg, set_value_reg);
			  } // if
		  } // for

		  reg_set_and_check(can_ptr, m_can_register_properties[i].addr, original_value_reg); // restore the initial value in the register

		  // set CCCR.INIT=0 and CCCR.CCE=0. Disable the configuration change mode
		  m_can_reset_config_change_enable(can_ptr);

	  }//if
  }//for

   if (reg_write_prot_ok == TRUE) { CAN_DBG("PASS"); } // Test-3 completed message


   /* Test - 4: Test if a READ ONLY Bit is writable => not implemented yet
    * Description:
    * In normal operation mode (init = '1')
    *  - write '0' to read only bits => check that this did not happen
    *  - write '1' to read only bits => check that this did not happen
    */


  // end of test case, print number tested registers
  CAN_DBG("\n => Number of registers checked: %d\n", number_of_registers_to_check);

} // end of m_can_register_test()
