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
#include "py32f4xx.h"
#include "util.h"
#include "string.h"
#include "target_board.h"

/*********************************************************************
*
*       Static code
*
**********************************************************************
*/

/*********************************************************************
*
*       Public code
*
**********************************************************************
*/
uint32_t Init(uint32_t adr, uint32_t clk, uint32_t fnc)
{
    /* Authorize the FLASH Registers access */
    FLASH->KEYR = FLASH_KEY1;
    FLASH->KEYR = FLASH_KEY2;
    return (0);
}

uint32_t UnInit(uint32_t fnc)
{
    /* Set the LOCK Bit to lock the FLASH Registers access */
    FLASH->CR |= FLASH_CR_LOCK;
    return (0);
}

uint32_t EraseChip(void)
{
    uint32_t u32TimesOut, SectorAddress, NbSector;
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

        /* Check the parameters */
        //util_assert(IS_FLASH_PROGRAM_ADDRESS(pEraseInit->SectorAddress));
        //util_assert(IS_FLASH_NB_SECTORS(pEraseInit->SectorAddress, pEraseInit->NbSectors));

        /* Authorize the FLASH Registers access */
        //FLASH->KEYR = FLASH_KEY1;
        //FLASH->KEYR = FLASH_KEY2;

        /* Wait for last operation to be completed */
        u32TimesOut=0x20000;
        while (( FLASH->SR & FLASH_SR_BSY) == FLASH_SR_BSY ) {
            u32TimesOut --;
            if( u32TimesOut == 0 ) { return 1; } 
        }
        
        /* Sector Erase is requested */
        for( uint8_t k=0; k < NbSector; k++ ) {
            /* Sector erase of FLASH memory */
            FLASH->CR |= FLASH_CR_SER;
            *(__IO uint32_t *)(SectorAddress) = 0xFF;
            /* Wait for last operation to be completed */
            u32TimesOut=0x20000;
            while (( FLASH->SR & FLASH_SR_BSY) == FLASH_SR_BSY ) {
                u32TimesOut --;
                if( u32TimesOut == 0 ) { return 1; } 
            }

            /* If the erase operation is completed, disable the SER Bit */
            CLEAR_BIT(FLASH->CR, FLASH_CR_SER);

            SectorAddress = SectorAddress + FLASH_SECTOR_SIZE;
        }

        /* Set the LOCK Bit to lock the FLASH Registers access */
        //FLASH->CR |= FLASH_CR_LOCK;
    } else {
        ret = 1;
    }
    return ret;
}

uint32_t EraseSector(uint32_t adr)
{
    uint32_t u32TimesOut;
    uint32_t ret = 0;  // O.K.

    /* Check the parameters */
    //util_assert(IS_FLASH_PROGRAM_ADDRESS(adr));
    //util_assert(IS_FLASH_NB_SECTORS(adr, 1));

    /* Authorize the FLASH Registers access */
    //FLASH->KEYR = FLASH_KEY1;
    //FLASH->KEYR = FLASH_KEY2;

    /* Wait for last operation to be completed */
    u32TimesOut=0x20000;
    while (( FLASH->SR & FLASH_SR_BSY) == FLASH_SR_BSY ) {
        u32TimesOut --;
        if( u32TimesOut == 0 ) { return 1; } 
    }

    /* Sector erase of FLASH memory */
    FLASH->CR |= FLASH_CR_SER;
    *(__IO uint32_t *)(adr) = 0xFF;
    /* Wait for last operation to be completed */
    u32TimesOut=0x20000;
    while (( FLASH->SR & FLASH_SR_BSY) == FLASH_SR_BSY ) {
        u32TimesOut --;
        if( u32TimesOut == 0 ) { return 1; } 
    }
    /* If the erase operation is completed, disable the SER Bit */
    CLEAR_BIT(FLASH->CR, FLASH_CR_SER);

    /* Set the LOCK Bit to lock the FLASH Registers access */
    //FLASH->CR |= FLASH_CR_LOCK;

    return ret;
}

uint32_t ProgramPage(uint32_t adr, uint32_t sz, uint32_t *buf)
{
    uint32_t primask_bit;
    uint32_t u32TimesOut;
    uint32_t ret = 0;  // O.K.

    /* The hardware programs 256-byte pages. DAPLink always passes
     * contiguous page-aligned blocks (1KB minimum write size). */
    if ((adr % FLASH_PAGE_SIZE) != 0) {
        return 1;
    }
    if ((sz == 0) || ((sz % FLASH_PAGE_SIZE) != 0)) {
        return 1;
    }

    /* Program Flash page by page, only for the requested length */
    while (sz > 0) {
        /* Wait for last operation to be completed */
        u32TimesOut=0x20000;
        while (( FLASH->SR & FLASH_SR_BSY) == FLASH_SR_BSY ) {
            u32TimesOut --;
            if( u32TimesOut == 0 ) { return 1; }
        }

        /* Page Program */
        FLASH->CR |= FLASH_CR_PG;
        /* Enter critical section */
        primask_bit = __get_PRIMASK();
        __disable_irq();

        /* Write 64 words (256 bytes). Per the PY32F403 reference/HAL
         * sequence, PGSTRT must be set after the 63rd word and before
         * writing the final (64th) word. */
        uint8_t index = 0;
        while (index < (FLASH_PAGE_SIZE / 4U)) {
            *(volatile uint32_t *)adr = *buf;
            buf += 1U;
            adr += 4U;
            index++;
            if (index == ((FLASH_PAGE_SIZE / 4U) - 1U)) {
                SET_BIT(FLASH->CR, FLASH_CR_PGSTRT);
            }
        }

        /* Exit critical section: restore previous priority mask */
        __set_PRIMASK(primask_bit);

        /* Wait for last operation to be completed */
        u32TimesOut=0x20000;
        while (( FLASH->SR & FLASH_SR_BSY) == FLASH_SR_BSY ) {
            u32TimesOut --;
            if( u32TimesOut == 0 ) { return 1; }
        }

        /* If the program operation is completed, disable the PG Bit */
        FLASH->CR &= ~FLASH_CR_PG;

        sz -= FLASH_PAGE_SIZE;
    }

    /* Set the LOCK Bit to lock the FLASH Registers access */
    //FLASH->CR |= FLASH_CR_LOCK;

    return ret;
}
