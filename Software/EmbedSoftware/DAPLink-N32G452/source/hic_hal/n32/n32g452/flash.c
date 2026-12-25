/**
 * @file    flash_hal_stm32f103xb.c
 * @brief
 *
 * DAPLink Interface Firmware
 * Copyright (c) 2009-2019, ARM Limited, All Rights Reserved
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "flash_hal.h"        // FlashOS Structures
#include "target_config.h"    // target_device
#include "n32g45x.h"
#include "util.h"
#include "string.h"
#include "target_board.h"

/*********************************************************************
*
*       Static code
*
**********************************************************************
*/
/* FLASH Keys */
#define L1_RDP_Key          ((uint32_t)0xFFFF00A5)
#define RDP_USER_Key        ((uint32_t)0xFFF800A5)
#define L2_RDP_Key          ((uint32_t)0xFFFF33CC)
#define FLASH_KEY1          ((uint32_t)0x45670123)
#define FLASH_KEY2          ((uint32_t)0xCDEF89AB)

/* Flash Control Register bits */
#define CTRL_Set_PG         ((uint32_t)0x00000001)
#define CTRL_Reset_PG       ((uint32_t)0x00003FFE)
#define CTRL_Set_PER        ((uint32_t)0x00000002)
#define CTRL_Reset_PER      ((uint32_t)0x00003FFD)
#define CTRL_Set_MER        ((uint32_t)0x00000004)
#define CTRL_Reset_MER      ((uint32_t)0x00003FFB)
#define CTRL_Set_OPTPG      ((uint32_t)0x00000010)
#define CTRL_Reset_OPTPG    ((uint32_t)0x00003FEF)
#define CTRL_Set_OPTER      ((uint32_t)0x00000020)
#define CTRL_Reset_OPTER    ((uint32_t)0x00003FDF)
#define CTRL_Set_START      ((uint32_t)0x00000040)
#define CTRL_Set_LOCK       ((uint32_t)0x00000080)
#define CTRL_Reset_SMPSEL   ((uint32_t)0x00003EFF)
#define CTRL_SMPSEL_SMP1    ((uint32_t)0x00000000)
#define CTRL_SMPSEL_SMP2    ((uint32_t)0x00000100)

/** @addtogroup FLASH_Flags
 * @{
 */
#define FLASH_FLAG_BUSY     ((uint32_t)0x00000001) /*!< FLASH Busy flag */
#define FLASH_FLAG_PGERR    ((uint32_t)0x00000004) /*!< FLASH Program error flag */
#define FLASH_FLAG_PVERR    ((uint32_t)0x00000008) /*!< FLASH Program Verify ERROR flag after program */
#define FLASH_FLAG_WRPERR   ((uint32_t)0x00000010) /*!< FLASH Write protected error flag */
#define FLASH_FLAG_EOP      ((uint32_t)0x00000020) /*!< FLASH End of Operation flag */
#define FLASH_FLAG_EVERR    ((uint32_t)0x00000040) /*!< FLASH Erase Verify ERROR flag after page erase */
#define FLASH_FLAG_OBERR    ((uint32_t)0x00000001) /*!< FLASH Option Byte error flag */

#define IS_FLASH_CLEAR_FLAG(FLAG) ((((FLAG) & 0xFFFFFF83) == 0x00) && (FLAG != 0x00))

#define IS_FLASH_GET_FLAG(FLAG)                                                                                       \
       (((FLAG) == FLASH_FLAG_BUSY)   || ((FLAG) == FLASH_FLAG_PGERR) || ((FLAG) == FLASH_FLAG_PVERR)                 \
     || ((FLAG) == FLASH_FLAG_WRPERR) || ((FLAG) == FLASH_FLAG_EOP)   || ((FLAG) == FLASH_FLAG_EVERR)                 \
     || ((FLAG) == FLASH_FLAG_OBERR))

/**
 * @}
 */

/** @addtogroup FLASH_STS_CLRFLAG
 * @{
 */
#define FLASH_STS_CLRFLAG   (FLASH_FLAG_PGERR | FLASH_FLAG_PVERR | FLASH_FLAG_WRPERR | FLASH_FLAG_EOP |FLASH_FLAG_EVERR)

/* Delay definition */
#define EraseTimeout        ((uint32_t)0x000B0000)
#define ProgramTimeout      ((uint32_t)0x00002000)

#define FLASH_SECTOR_SIZE   0x800


int32_t FLASH_WaitForLastOpt(uint32_t Timeout)
{
    int32_t status = 0;
	
	__NOP();
    __NOP();
    __NOP();
	__NOP();
    __NOP();

    /* Wait for a Flash operation to complete or a TIMEOUT to occur */
    while (((FLASH->STS & FLASH_FLAG_BUSY) == FLASH_FLAG_BUSY) && (Timeout != 0x00)) {
        Timeout--;
    }

    if (Timeout == 0x00) {
        status = -1;
    }
    /* Return the operation status */
    return status;
}

/*********************************************************************
*
*       Public code
*
**********************************************************************
*/
uint32_t Init(uint32_t adr, uint32_t clk, uint32_t fnc)
{
    /* Authorize the FPEC of Bank1 Access */
    FLASH->KEY = FLASH_KEY1;
    FLASH->KEY = FLASH_KEY2;
    return (0);
}

uint32_t UnInit(uint32_t fnc)
{
    /* Set the Lock Bit to lock the FPEC and the CTRL of  Bank1 */
    FLASH->CTRL |= CTRL_Set_LOCK;
    return (0);
}

uint32_t EraseChip(void)
{
    uint32_t SectorAddress, NbSector;
    uint32_t ret = 0;  // O.K.

    if (g_board_info.target_cfg) {

        //bootloader, interface flashing only concerns 1 flash region
        util_assert((g_board_info.target_cfg->flash_regions[0].end 
                    - g_board_info.target_cfg->flash_regions[0].start) 
                    % FLASH_SECTOR_SIZE == 0);

        SectorAddress = g_board_info.target_cfg->flash_regions[0].start;
        NbSector = (g_board_info.target_cfg->flash_regions[0].end 
                  - g_board_info.target_cfg->flash_regions[0].start) 
                  / FLASH_SECTOR_SIZE;

        /* Authorize the FPEC of Bank1 Access */
        //FLASH->KEY = FLASH_KEY1;
        //FLASH->KEY = FLASH_KEY2;

        /* Clear the flags */
        FLASH->STS |= FLASH_STS_CLRFLAG;
        /* Wait for last operation to be completed */
        FLASH_WaitForLastOpt(EraseTimeout);

        /* Sector Erase is requested */
        for( uint8_t k=0; k < NbSector; k++ ) {

            /* if the previous operation is completed, proceed to erase the page */
            FLASH->CTRL |= CTRL_Set_PER;
            FLASH->ADD = SectorAddress;
            FLASH->CTRL |= CTRL_Set_START;

            /* Wait for last operation to be completed */
            FLASH_WaitForLastOpt(EraseTimeout);

            /* Disable the PER Bit */
            FLASH->CTRL &= CTRL_Reset_PER;       

            SectorAddress = SectorAddress + FLASH_SECTOR_SIZE;
        }

        /* Set the Lock Bit to lock the FPEC and the CTRL of  Bank1 */
        //FLASH->CTRL |= CTRL_Set_LOCK;
    } else {
        ret = 1;
    }
    return ret;
}

uint32_t EraseSector(uint32_t adr)
{
    uint32_t ret = 0;  // O.K.

    /* Check the parameters */
    //util_assert(IS_FLASH_PROGRAM_ADDRESS(adr));
    //util_assert(IS_FLASH_NB_SECTORS(adr, 1));

    /* Authorize the FPEC of Bank1 Access */
    //FLASH->KEY = FLASH_KEY1;
    //FLASH->KEY = FLASH_KEY2;

    /* Clear the flags */
    FLASH->STS |= FLASH_STS_CLRFLAG;
    /* Wait for last operation to be completed */
    FLASH_WaitForLastOpt(EraseTimeout);

    /* if the previous operation is completed, proceed to erase the page */
    FLASH->CTRL |= CTRL_Set_PER;
    FLASH->ADD = adr;
    FLASH->CTRL |= CTRL_Set_START;

    /* Wait for last operation to be completed */
    FLASH_WaitForLastOpt(EraseTimeout);

    /* Disable the PER Bit */
    FLASH->CTRL &= CTRL_Reset_PER;     

    /* Set the Lock Bit to lock the FPEC and the CTRL of  Bank1 */
    //FLASH->CTRL |= CTRL_Set_LOCK;

    return ret;
}

uint32_t ProgramPage(uint32_t adr, uint32_t sz, uint32_t *buf)
{
    uint32_t primask_bit;
    uint32_t ret = 0;  // O.K.

    util_assert(sz % 4 == 0);

    /* Authorize the FPEC of Bank1 Access */
    //FLASH->KEY = FLASH_KEY1;
    //FLASH->KEY = FLASH_KEY2;

    /* Clear the flags */
    FLASH->STS |= FLASH_STS_CLRFLAG;
    /* Wait for last operation to be completed */
    FLASH_WaitForLastOpt(ProgramTimeout);

    /* Enter critical section */
    primask_bit = __get_PRIMASK();
    __disable_irq();

    /* Program Flash page by page, only for the requested length */
    while (sz > 0) {
        /* if the previous operation is completed, proceed to program the new word */
        FLASH->CTRL |= CTRL_Set_PG;
        
        /* Page Program */
        *(__IO uint32_t*)adr = (uint32_t)*buf;
        /* Wait for last operation to be completed */
        FLASH_WaitForLastOpt(ProgramTimeout);

        /* Disable the PG Bit */
        FLASH->CTRL &= CTRL_Reset_PG;

        sz -= 4;
        buf += 1;
        adr += 4;
    }

    /* Exit critical section: restore previous priority mask */
    __set_PRIMASK(primask_bit);

    /* Set the Lock Bit to lock the FPEC and the CTRL of  Bank1 */
    //FLASH->CTRL |= CTRL_Set_LOCK;

    return ret;
}
