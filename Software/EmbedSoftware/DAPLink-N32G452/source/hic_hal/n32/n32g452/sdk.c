/**
 * @file    sdk.c
 * @brief
 *
 * DAPLink Interface Firmware
 * Copyright (c) 2017-2017, ARM Limited, All Rights Reserved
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

#include "n32g45x.h"
#include "DAP_config.h"
#include "gpio.h"
#include "daplink.h"
#include "util.h"
#include "cortex_m.h"

#if !defined(USE_HAL_DRIVER)

/** @addtogroup Preemption_Priority_Group
 * @{
 */

#define NVIC_PriorityGroup_0        ((uint32_t)0x700) /*!< 0 bits for pre-emption priority 4 bits for subpriority */
#define NVIC_PriorityGroup_1        ((uint32_t)0x600) /*!< 1 bits for pre-emption priority 3 bits for subpriority */
#define NVIC_PriorityGroup_2        ((uint32_t)0x500) /*!< 2 bits for pre-emption priority 2 bits for subpriority */
#define NVIC_PriorityGroup_3        ((uint32_t)0x400) /*!< 3 bits for pre-emption priority 1 bits for subpriority */
#define NVIC_PriorityGroup_4        ((uint32_t)0x300) /*!< 4 bits for pre-emption priority 0 bits for subpriority */


/* Defines used for Flags */
#define CR_REG_INDEX                ((uint8_t)1)
#define BDCR_REG_INDEX              ((uint8_t)2)
#define CSR_REG_INDEX               ((uint8_t)3)
#define CFGR1_REG_INDEX             ((uint8_t)4)

#define RCC_FLAG_MASK               ((uint8_t)0x1F)
/** @defgroup RCC_Flag Flags
  *        Elements values convention: XXXYYYYYb
  *           - YYYYY  : Flag position in the register
  *           - XXX  : Register index
  *                 - 001: CR register
  *                 - 010: BDCR register
  *                 - 011: CSR register
  *                 - 100: CFGR1 register
  * @{
  */
/* Flags in the CR register */
#define RCC_FLAG_HSIRDY                  ((uint8_t)((CR_REG_INDEX << 5U) | 1 )) /*!< Internal High Speed clock ready flag */
#define RCC_FLAG_HSERDY                  ((uint8_t)((CR_REG_INDEX << 5U) | 17)) /*!< External High Speed clock ready flag */
#define RCC_FLAG_PLLRDY                  ((uint8_t)((CR_REG_INDEX << 5U) | 25)) /*!< PLL clock ready flag */

/* Flags in the CSR register */
#define RCC_FLAG_LSIRDY                  ((uint8_t)((CSR_REG_INDEX << 5U) | 1 ))   /*!< Internal Low Speed oscillator Ready */
#define RCC_FLAG_OBLRST                  ((uint8_t)((CSR_REG_INDEX << 5U) | 21))  /*!< Option byte loader reset flag */
#define RCC_FLAG_PINRST                  ((uint8_t)((CSR_REG_INDEX << 5U) | 26))  /*!< PIN reset flag reset flag*/
#define RCC_FLAG_PWRRST                  ((uint8_t)((CSR_REG_INDEX << 5U) | 27))  /*!< POR/PDR reset flag */
#define RCC_FLAG_SFTRST                  ((uint8_t)((CSR_REG_INDEX << 5U) | 28))  /*!< Software Reset flag */
#define RCC_FLAG_IWDGRST                 ((uint8_t)((CSR_REG_INDEX << 5U) | 29))  /*!< Independent Watchdog reset flag */
#define RCC_FLAG_WWDGRST                 ((uint8_t)((CSR_REG_INDEX << 5U) | 30))  /*!< Window watchdog reset flag */
#define RCC_FLAG_LPWRRST                 ((uint8_t)((CSR_REG_INDEX << 5U) | 31))  /*!< Low-Power reset flag */

/* Flags in the BDCR register */
#define RCC_FLAG_LSERDY                  ((uint8_t)((BDCR_REG_INDEX << 5U) | 1 )) /*!< External Low Speed oscillator Ready */

/** @brief  Check RCC flag is set or not.
  * @param  __FLAG__ specifies the flag to check.
  *          This parameter can be one of the following values:
  *            @arg @ref RCC_FLAG_HSIRDY HSI oscillator clock ready.
  *            @arg @ref RCC_FLAG_HSERDY HSE oscillator clock ready.
  *            @arg @ref RCC_FLAG_PLLRDY Main PLL clock ready.
  *            @arg @ref RCC_FLAG_LSERDY LSE oscillator clock ready.
  *            @arg @ref RCC_FLAG_LSIRDY LSI oscillator clock ready.
  *            @arg @ref RCC_FLAG_HSI48MRDY HSI48M oscillator clock ready.
               @arg @ref RCC_FLAG_OBLRST Option byte loader reset flag
  *            @arg @ref RCC_FLAG_PINRST  Pin reset.
  *            @arg @ref RCC_FLAG_PWRRST  POR/PDR reset.
  *            @arg @ref RCC_FLAG_SFTRST  Software reset.
  *            @arg @ref RCC_FLAG_IWDGRST Independent Watchdog reset.
  *            @arg @ref RCC_FLAG_WWDGRST Window Watchdog reset.
  *            @arg @ref RCC_FLAG_LPWRRST Low Power reset.
  * @retval The new state of __FLAG__ (TRUE or FALSE).
  */
#define DAP_RCC_GET_FLAG(__FLAG__) (((((((__FLAG__) >> 5U) == CR_REG_INDEX)?   RCC->CTRL  : \
                                        ((((__FLAG__) >> 5U) == BDCR_REG_INDEX)? RCC->BDCTRL : \
                                        ((((__FLAG__) >> 5U) == CFGR1_REG_INDEX)? RCC->CFG : RCC->CTRLSTS))) & \
                                       (1U << ((__FLAG__) & RCC_FLAG_MASK))) != RESET) ? 1U : 0U)

                                       /** @defgroup RCC_APB2_Clock_Enable_Disable APB2 Clock Enable Disable
  * @brief  Enable or disable the High Speed APB (APB2) peripheral clock.
  * @note   After reset, the peripheral clock (used for registers read/write access)
  *         is disabled and the application software has to enable this clock before
  *         using it.
  * @{
  */


/** @defgroup RCC_APB1_Clock_Enable_Disable APB1 Clock Enable Disable
  * @brief  Enable or disable the Low Speed APB (APB1) peripheral clock.
  * @note   After reset, the peripheral clock (used for registers read/write access)
  *         is disabled and the application software has to enable this clock before
  *         using it.
  * @{
  */
#define DAP_RCC_PWR_CLK_ENABLE()   do { \
                                        __IO uint32_t tmpreg; \
                                        SET_BIT(RCC->APB1PCLKEN, RCC_APB1PCLKEN_PWREN);\
                                        /* Delay after an RCC peripheral clock enabling */\
                                        tmpreg = READ_BIT(RCC->APB1PCLKEN, RCC_APB1PCLKEN_PWREN);\
                                        (void)(tmpreg); \
                                      } while(0U)


#define LL_OK                         0
#define LL_ERR_TIMEOUT                -2

/** @defgroup RCC_PLL_Clock_Source PLL Clock Source
  * @{
  */

#define RCC_PLLSOURCE_HSI             0x00000000U                               /*!< HSI clock selected as PLL entry clock source */
#define RCC_PLLSOURCE_HSE             RCC_CFG_PLLSRC                            /*!< HSE clock selected as PLL entry clock source */
#define RCC_PLLSOURCE_HSE_DIV2        (RCC_CFG_PLLSRC | RCC_CFG_PLLHSEPRES_HSE_DIV2)

/** @defgroup FLASH_Latency FLASH Latency
  * @{
  */
#define FLASH_LATENCY_0               0x00000000UL                                                       /*!< FLASH Zero wait state */
#define FLASH_LATENCY_1               FLASH_AC_LATENCY_0                                                /*!< FLASH One wait state */
#define FLASH_LATENCY_2               FLASH_AC_LATENCY_1                                                /*!< FLASH One wait state */
#define FLASH_LATENCY_3               (FLASH_AC_LATENCY_0 | FLASH_AC_LATENCY_1)                        /*!< FLASH Three wait state */
#define FLASH_LATENCY_4               FLASH_AC_LATENCY_2                                                /*!< FLASH Four wait state */
#define FLASH_LATENCY_5               (FLASH_AC_LATENCY_0 | FLASH_AC_LATENCY_2)                        /*!< FLASH Five wait state */
#define FLASH_LATENCY_6               (FLASH_AC_LATENCY_1 | FLASH_AC_LATENCY_2)                        /*!< FLASH Six wait state */

#endif

#define USB_CLK_USE_HSI48M            1                

void DelayUS(uint32_t u32Count);
void DelayMS(uint32_t u32Count);
int32_t CLK_WaitStable(uint32_t u32Flag, uint32_t state, uint32_t u32Time);

/**
    * @brief  Switch the PLL source from HSI to HSE bypass, and select the PLL as SYSCLK
  *         source.
  *         The system Clock is configured as follow :
  *            System Clock source            = PLL (HSE bypass)
  *            SYSCLK(Hz)                     = 144000000
  *            HCLK(Hz)                       = 144000000
  *            AHB Prescaler                  = 1
  *            APB1 Prescaler                 = 4
  *            APB2 Prescaler                 = 2
  *            HSE Frequency(Hz)              = 8000000
  *            HSE PREDIV1                    = 1
  *            PLLMUL                         = 18
  *            Flash Latency(WS)              = 6
  * @param  None
  * @retval None
  */
void sdk_init(void)
{
    /* Set the PRIGROUP[10:8] bits according to the PriorityGroup parameter value */
    NVIC_SetPriorityGrouping(NVIC_PriorityGroup_4);

    /* Reset of all peripherals  */
    DAP_RCC_PWR_CLK_ENABLE();

    /* Switch-Off PLL */
    if ((RCC->CTRL & RCC_CTRL_PLLEN) != 0U) {
        RCC->CTRL &= ~RCC_CTRL_PLLEN;
        while ((RCC->CTRL & RCC_CTRL_PLLRDF) != 0U) {
        }
    }

    /* Configure oscillator */
#if defined(DAPLINK_BL)
    /*-------------------------------- PLL Configuration -----------------------*/
    /* Disable the main PLL. */
    //for bootloader pll default is off

    /* Configure the main PLL clock source and multiplication factors. 
     * PLL output frequency range : 32MHz~144MHz
     * PLL input frequency range : 4MHz~32MHz
     * HSI used as PLL clock source : PLLCLK = HSI * PLLMUL = 4 * 24 = 96MHz
    */
    MODIFY_REG(RCC->CFG, (RCC_CFG_PLLSRC | RCC_CFG_PLLMULFCT | RCC_CFG_PLLHSEPRES_HSE_DIV2),(RCC_PLLSOURCE_HSI | RCC_CFG_PLLMULFCT24));
#else
    /*----------------------------- HSE Configuration --------------------------*/
    /* Switch On HSE. */
    RCC->CTRL |= RCC_CTRL_HSEEN;

    /* Check the HSE State */
    if( CLK_WaitStable( RCC_FLAG_HSERDY, SET, 0x00020000) == LL_ERR_TIMEOUT ) {
        /* No valid HSE: fall back to HSI PLL (same 144MHz as bootloader) */
        RCC->CTRL &= ~RCC_CTRL_HSEEN;
        MODIFY_REG(RCC->CFG, (RCC_CFG_PLLSRC | RCC_CFG_PLLMULFCT | RCC_CFG_PLLHSEPRES_HSE_DIV2),(RCC_PLLSOURCE_HSI | RCC_CFG_PLLMULFCT18));
    } else {
        /* Configure the main PLL clock source and multiplication factors.
         * PLL output frequency range : 32MHz~144MHz
         * PLL input frequency range : 4MHz~32MHz
         * HSE used as PLL clock source : PLLCLK = HSE/PREDIV1 * PLLMUL = HSE/(RCC_CFGR_PLLXTPRE+1)=24MHz*6=144MHz
         */
        MODIFY_REG(RCC->CFG, (RCC_CFG_PLLSRC | RCC_CFG_PLLMULFCT | RCC_CFG_PLLHSEPRES_HSE_DIV2),(RCC_PLLSOURCE_HSE | RCC_CFG_PLLMULFCT18));
    }
#endif
    /* Enable the main PLL. */
    RCC->CTRL |= RCC_CTRL_PLLEN;
    /* Wait till PLL is ready */
    while (( RCC->CTRL & RCC_CTRL_PLLRDF ) == RESET) {

    }

    /* Increasing the number of wait states because of higher CPU frequency
     * Fhclk <= 32MHz: 0
     * 32MHz < Fhclk <= 64MHz: 1
     * 64MHz < Fhclk <= 96MHz: 2
     * 96MHz < Fhclk <= 128MHz: 3
     * 128MHz < Fhclk <= 144MHz: 4
     * 144MHz < Fhclk: 5
     */
    /* Program the new number of wait states to the LATENCY bits in the FLASH_ACR register */
#if defined(DAPLINK_BL)
    MODIFY_REG(FLASH->AC, FLASH_AC_LATENCY, FLASH_LATENCY_2); //96MHz
#else
    MODIFY_REG(FLASH->AC, FLASH_AC_LATENCY, FLASH_LATENCY_4); //144MHz
#endif

    /*------------------------- HCLK Configuration ---------------------------*/
    /* Set the highest APBx dividers in order to ensure that we do not go through
    a non-spec phase whatever we decrease or increase HCLK. */
    MODIFY_REG(RCC->CFG, RCC_CFG_APB1PRES, RCC_CFG_APB1PRES_DIV16);
    MODIFY_REG(RCC->CFG, RCC_CFG_APB2PRES, RCC_CFG_APB2PRES_DIV16);
    MODIFY_REG(RCC->CFG, RCC_CFG_AHBPRES, RCC_CFG_AHBPRES_DIV1);       /* AHB clock 1 division base SYSCLK */
    /*------------------------- SYSCLK Configuration ---------------------------*/
    /* PLL is selected as System Clock Source */
    MODIFY_REG(RCC->CFG, RCC_CFG_SCLKSW, RCC_CFG_SCLKSW_PLL);
    /* Wait till SYSCLK switch is ready */
    while (( RCC->CFG & RCC_CFG_SCLKSTS ) != RCC_CFG_SCLKSTS_PLL) {
    }

    /* Decreasing the number of wait states because of lower CPU frequency
     * Fhclk <= 32MHz: 0
     * 32MHz < Fhclk <= 64MHz: 1
     * 64MHz < Fhclk <= 96MHz: 2
     * 96MHz < Fhclk <= 128MHz: 3
     * 128MHz < Fhclk <= 144MHz: 4
     * 144MHz < Fhclk: 5
     */
    /* Program the new number of wait states to the LATENCY bits in the FLASH_ACR register */
#if defined(DAPLINK_BL)
    //MODIFY_REG(FLASH->AC, FLASH_AC_LATENCY, FLASH_LATENCY_2); //96MHz
#else
    //MODIFY_REG(FLASH->AC, FLASH_AC_LATENCY, FLASH_LATENCY_4); //144MHz
#endif

    /*-------------------------- PCLK1 Configuration max 36MHz ---------------------------*/
#if defined(DAPLINK_BL)
    MODIFY_REG(RCC->CFG, RCC_CFG_APB1PRES, RCC_CFG_APB1PRES_DIV4);  /* APB1 clock 4 division base HCLK */
#else
    MODIFY_REG(RCC->CFG, RCC_CFG_APB1PRES, RCC_CFG_APB1PRES_DIV4);  /* APB1 clock 4 division base HCLK */
#endif
    /*-------------------------- PCLK2 Configuration max 72MHz ---------------------------*/
#if defined(DAPLINK_BL)
    MODIFY_REG(RCC->CFG, RCC_CFG_APB2PRES, RCC_CFG_APB2PRES_DIV2);  /* APB2 clock 2 division base HCLK */
#else
    MODIFY_REG(RCC->CFG, RCC_CFG_APB2PRES, RCC_CFG_APB2PRES_DIV2);  /* APB2 clock 2 division base HCLK */
#endif

    /* Update SystemCoreClock variable according to Clock Register Values. */
    SystemCoreClockUpdate();

#if defined(DAPLINK_BL)
    /* Set USB division */
    MODIFY_REG(RCC->CFG, RCC_CFG_USBPRES, RCC_CFG_USBPRES_PLLDIV2); /* USB clock 2 division base PLLCLK */
#else
    /* Set USB division */
    MODIFY_REG(RCC->CFG, RCC_CFG_USBPRES, RCC_CFG_USBPRES_PLLDIV3); /* USB clock 3 division base PLLCLK */
#endif
}


/**
 * @brief Delay function, delay ms approximately
 * @param [in] u32Count                   ms
 * @retval None
 */
#if defined (__CC_ARM)  /*!< ARM Compiler */
#pragma push
#pragma O0
#endif
void DelayMS(uint32_t u32Count)
{
    __IO uint32_t i;
    const uint32_t u32Cyc = (SystemCoreClock + 6000UL - 1UL) / 6000UL;

    while (u32Count-- > 0UL) {
        i = u32Cyc;
        while (i-- > 0UL) {
        }
    }
}

/**
 * @brief Delay function, delay us approximately
 * @param [in] u32Count                   us
 * @retval None
 */
void DelayUS(uint32_t u32Count)
{
    __IO uint32_t i;
    const uint32_t u32Cyc = (SystemCoreClock + 6000000UL - 1UL) / 6000000UL;

    while (u32Count-- > 0UL) {
        i = u32Cyc;
        while (i-- > 0UL) {
        }
    }
}
#if defined (__CC_ARM)  /*!< ARM Compiler */
#pragma pop
#endif


/**
 * @brief  Wait clock stable flag.
 * @param  [in] u32Flag      Specifies the stable flag to be wait. @ref CLK_STB_Flag
 * @param  [in] u32Time     Specifies the time to wait while the flag not be set.
 * @retval int32_t
 */
int32_t CLK_WaitStable(uint32_t u32Flag, uint32_t state, uint32_t u32Time)
{
    volatile uint32_t u32Timeout = 0UL;
    int32_t i32Ret = LL_ERR_TIMEOUT;

    while (u32Timeout <= u32Time) {
        if(DAP_RCC_GET_FLAG(u32Flag) == state ) {
            i32Ret = LL_OK;
            break;
        }
        u32Timeout++;
    }

    return i32Ret;
}
