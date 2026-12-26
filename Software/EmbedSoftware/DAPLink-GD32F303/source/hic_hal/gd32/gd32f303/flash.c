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
#include "gd32f30x.h"
#include "util.h"
#include "string.h"
#include "target_board.h"

/*********************************************************************
*
*       Static code
*
**********************************************************************
*/

/* Delay definition */
#define EraseTimeout        ((uint32_t)0x000B0000)
#define ProgramTimeout      ((uint32_t)0x00002000)

#define FLASH_SECTOR_SIZE   0x800

/*!
    \brief      get the FMC bank0 state
    \param[in]  none
    \param[out] none
    \retval     state of FMC, refer to int32_t
*/
int32_t FLASH_Bank0_GetStatus(void)
{
    int32_t fmc_state = FMC_READY;
  
    if((uint32_t)0x00U != (FMC_STAT0 & FMC_STAT0_BUSY)){
        fmc_state = FMC_BUSY;
    }else{
        if((uint32_t)0x00U != (FMC_STAT0 & FMC_STAT0_WPERR)){
            fmc_state = FMC_WPERR;
        }else{
            if((uint32_t)0x00U != (FMC_STAT0 & (FMC_STAT0_PGERR))){
                fmc_state = FMC_PGERR; 
            }
        }
    }
    /* return the FMC state */
    return fmc_state;
}

/*!
    \brief      get the FMC bank1 state
    \param[in]  none
    \param[out] none
    \retval     state of FMC, refer to int32_t
*/
int32_t FLASH_Bank1_GetStatus(void)
{
    int32_t fmc_state = FMC_READY;

    if((uint32_t)0x00U != (FMC_STAT1 & FMC_STAT1_BUSY)){
        fmc_state = FMC_BUSY;
    }else{
        if((uint32_t)0x00U != (FMC_STAT1 & FMC_STAT1_WPERR)){
            fmc_state = FMC_WPERR;
        }else{
            if((uint32_t)0x00U != (FMC_STAT1 & FMC_STAT1_PGERR)){
                fmc_state = FMC_PGERR; 
            }
        }
    }

    /* return the FMC state */
    return fmc_state;
}

/*!
    \brief      check whether FMC bank0 is ready or not
    \param[in]  timeout: count of loop
    \param[out] none
    \retval     state of FMC, refer to int32_t
*/
int32_t FLASH_Bank0_WaitReady(uint32_t timeout)
{
    int32_t fmc_state = FMC_BUSY;
  
    /* wait for FMC ready */
    do{
        /* get FMC state */
        fmc_state = FLASH_Bank0_GetStatus();
        timeout--;
    }while((FMC_BUSY == fmc_state) && (0x00U != timeout));
    
    if(FMC_BUSY == fmc_state){
        fmc_state = FMC_TOERR;
    }
    /* return the FMC state */
    return fmc_state;
}

/*!
    \brief      check whether FMC bank1 is ready or not
    \param[in]  timeout: count of loop
    \param[out] none
    \retval     state of FMC, refer to int32_t
*/
int32_t FLASH_Bank1_WaitReady(uint32_t timeout)
{
    int32_t fmc_state = FMC_BUSY;
  
    /* wait for FMC ready */
    do{
        /* get FMC state */
        fmc_state = FLASH_Bank1_GetStatus();
        timeout--;
    }while((FMC_BUSY == fmc_state) && (0x00U != timeout));
    
    if(FMC_BUSY == fmc_state){
        fmc_state = FMC_TOERR;
    }
    /* return the FMC state */
    return fmc_state;
}

/*!
    \brief      erase page
    \param[in]  page_address: the page address to be erased.
    \param[out] none
    \retval     state of FMC, refer to int32_t
*/
int32_t FLASH_Page_Erase(uint32_t page_address)
{
    int32_t fmc_state;
    
    if(FMC_BANK0_SIZE < FMC_SIZE){
        if(FMC_BANK0_END_ADDRESS > page_address){
            fmc_state = FLASH_Bank0_WaitReady(FMC_TIMEOUT_COUNT);
            /* if the last operation is completed, start page erase */
            if(FMC_READY == fmc_state){
                FMC_CTL0 |= FMC_CTL0_PER;
                FMC_ADDR0 = page_address;
                FMC_CTL0 |= FMC_CTL0_START;
                __NOP();
                __NOP();
                /* wait for the FMC ready */
                fmc_state = FLASH_Bank0_WaitReady(FMC_TIMEOUT_COUNT);
                /* reset the PER bit */
                FMC_CTL0 &= ~FMC_CTL0_PER;
            }
        }else{
            /* wait for the FMC ready */
            fmc_state = FLASH_Bank1_WaitReady(FMC_TIMEOUT_COUNT);
            /* if the last operation is completed, start page erase */
            if(FMC_READY == fmc_state){
                FMC_CTL1 |= FMC_CTL1_PER;
                FMC_ADDR1 = page_address;
                if(FMC_OBSTAT & FMC_OBSTAT_SPC){
                    FMC_ADDR0 = page_address;
                }
                FMC_CTL1 |= FMC_CTL1_START;
                __NOP();
                __NOP();
                /* wait for the FMC ready */
                fmc_state = FLASH_Bank1_WaitReady(FMC_TIMEOUT_COUNT);
                /* reset the PER bit */
                FMC_CTL1 &= ~FMC_CTL1_PER;
            }
        }
    }else{
        fmc_state = FLASH_Bank0_WaitReady(FMC_TIMEOUT_COUNT);
        /* if the last operation is completed, start page erase */
        if(FMC_READY == fmc_state){
            FMC_CTL0 |= FMC_CTL0_PER;
            FMC_ADDR0 = page_address;
            FMC_CTL0 |= FMC_CTL0_START;
            __NOP();
            __NOP();
            /* wait for the FMC ready */
            fmc_state = FLASH_Bank0_WaitReady(FMC_TIMEOUT_COUNT);
            /* reset the PER bit */
            FMC_CTL0 &= ~FMC_CTL0_PER;
        }
    }
    /* return the FMC state */
    return fmc_state;
}

/*!
    \brief      program a word at the corresponding address
    \param[in]  address: address to program
    \param[in]  data: word to program
    \param[out] none
    \retval     state of FMC, refer to int32_t
*/
int32_t FLASH_Word_Program(uint32_t address, uint32_t data)
{
    int32_t fmc_state = FMC_READY;
    if(FMC_BANK0_SIZE < FMC_SIZE){
        if(FMC_BANK0_END_ADDRESS > address){
            fmc_state = FLASH_Bank0_WaitReady(FMC_TIMEOUT_COUNT); 
  
            if(FMC_READY == fmc_state){
                /* set the PG bit to start program */
                FMC_CTL0 |= FMC_CTL0_PG;
                REG32(address) = data;
                /* wait for the FMC ready */
                fmc_state = FLASH_Bank0_WaitReady(FMC_TIMEOUT_COUNT);
                /* reset the PG bit */
                FMC_CTL0 &= ~FMC_CTL0_PG;
            }
        }else{
            fmc_state = FLASH_Bank1_WaitReady(FMC_TIMEOUT_COUNT); 
  
            if(FMC_READY == fmc_state){
                /* set the PG bit to start program */
                FMC_CTL1 |= FMC_CTL1_PG;
                REG32(address) = data;
                /* wait for the FMC ready */
                fmc_state = FLASH_Bank1_WaitReady(FMC_TIMEOUT_COUNT);
                /* reset the PG bit */
                FMC_CTL1 &= ~FMC_CTL1_PG;
            }
        }
    }else{
        fmc_state = FLASH_Bank0_WaitReady(FMC_TIMEOUT_COUNT);
  
        if(FMC_READY == fmc_state){
            /* set the PG bit to start program */
            FMC_CTL0 |= FMC_CTL0_PG;
            REG32(address) = data;
            /* wait for the FMC ready */
            fmc_state = FLASH_Bank0_WaitReady(FMC_TIMEOUT_COUNT);
            /* reset the PG bit */
            FMC_CTL0 &= ~FMC_CTL0_PG;
        } 
    }
    /* return the FMC state */
    return fmc_state;
}

/*!
    \brief      unlock the main FMC operation
    \param[in]  none
    \param[out] none
    \retval     none
*/
void FLASH_Unlock(void)
{
    if((RESET != (FMC_CTL0 & FMC_CTL0_LK))){
        /* write the FMC unlock key */
        FMC_KEY0 = UNLOCK_KEY0;
        FMC_KEY0 = UNLOCK_KEY1;
    }
    if(FMC_BANK0_SIZE < FMC_SIZE){
        /* write the FMC unlock key */
        if(RESET != (FMC_CTL1 & FMC_CTL1_LK)){
            FMC_KEY1 = UNLOCK_KEY0;
            FMC_KEY1 = UNLOCK_KEY1;
        }
    }
}

/*!
    \brief      lock the main FMC operation
    \param[in]  none
    \param[out] none
    \retval     none
*/
void FLASH_Lock(void)
{
    /* set the LK bit */
    FMC_CTL0 |= FMC_CTL0_LK;
    
    if(FMC_BANK0_SIZE < FMC_SIZE){
        /* set the LK bit */
        FMC_CTL1 |= FMC_CTL1_LK;
    }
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
    FLASH_Unlock();
    return (0);
}

uint32_t UnInit(uint32_t fnc)
{
    /* Set the Lock Bit to lock the FPEC and the CTRL of  Bank1 */
    FLASH_Lock();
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
        //FLASH_Unlock();

        /* clear all pending flags */
        FMC_REG_VAL(FMC_FLAG_BANK0_END) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_END));
        FMC_REG_VAL(FMC_FLAG_BANK0_WPERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_WPERR));
        FMC_REG_VAL(FMC_FLAG_BANK0_PGERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_PGERR));

        /* Sector Erase is requested */
        for( uint8_t k=0; k < NbSector; k++ ) {
            /* Erase Page */
            FLASH_Page_Erase(SectorAddress);  
            /* clear all pending flags */
            FMC_REG_VAL(FMC_FLAG_BANK0_END) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_END));
            FMC_REG_VAL(FMC_FLAG_BANK0_WPERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_WPERR));
            FMC_REG_VAL(FMC_FLAG_BANK0_PGERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_PGERR));

            SectorAddress = SectorAddress + FLASH_SECTOR_SIZE;
        }

        /* Set the Lock Bit to lock the FPEC and the CTRL of  Bank1 */
        //FLASH_Lock();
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
    //FLASH_Unlock();

    /* clear all pending flags */
    FMC_REG_VAL(FMC_FLAG_BANK0_END) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_END));
    FMC_REG_VAL(FMC_FLAG_BANK0_WPERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_WPERR));
    FMC_REG_VAL(FMC_FLAG_BANK0_PGERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_PGERR));

    /* Erase Page */
    FLASH_Page_Erase(adr);  
    /* clear all pending flags */
    FMC_REG_VAL(FMC_FLAG_BANK0_END) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_END));
    FMC_REG_VAL(FMC_FLAG_BANK0_WPERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_WPERR));
    FMC_REG_VAL(FMC_FLAG_BANK0_PGERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_PGERR));

    /* Set the Lock Bit to lock the FPEC and the CTRL of  Bank1 */
    //FLASH_Lock();

    return ret;
}

uint32_t ProgramPage(uint32_t adr, uint32_t sz, uint32_t *buf)
{
    uint32_t primask_bit;
    uint32_t ret = 0;  // O.K.

    util_assert(sz % 4 == 0);

    /* Authorize the FPEC of Bank1 Access */
    //FLASH_Unlock();

    /* clear all pending flags */
    FMC_REG_VAL(FMC_FLAG_BANK0_END) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_END));
    FMC_REG_VAL(FMC_FLAG_BANK0_WPERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_WPERR));
    FMC_REG_VAL(FMC_FLAG_BANK0_PGERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_PGERR));

    /* Enter critical section */
    primask_bit = __get_PRIMASK();
    __disable_irq();

    /* Program Flash page by page, only for the requested length */
    while (sz > 0) {
        /* Progarm Word */
        FLASH_Word_Program(adr, (uint32_t)*buf);
        /* clear all pending flags */
        FMC_REG_VAL(FMC_FLAG_BANK0_END) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_END));
        FMC_REG_VAL(FMC_FLAG_BANK0_WPERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_WPERR));
        FMC_REG_VAL(FMC_FLAG_BANK0_PGERR) |= BIT(FMC_BIT_POS(FMC_FLAG_BANK0_PGERR));
        
        sz -= 4;
        buf += 1;
        adr += 4;
    }

    /* Exit critical section: restore previous priority mask */
    __set_PRIMASK(primask_bit);

    /* Set the Lock Bit to lock the FPEC and the CTRL of  Bank1 */
    //FLASH_Lock();

    return ret;
}
