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

#include "py32f4xx.h"
#include "DAP_config.h"
#include "gpio.h"
#include "daplink.h"
#include "util.h"
#include "cortex_m.h"

#if !defined(USE_HAL_DRIVER)
/* Defines used for Flags */
#define CR_REG_INDEX                     ((uint8_t)1)
#define BDCR_REG_INDEX                   ((uint8_t)2)
#define CSR_REG_INDEX                    ((uint8_t)3)
#define CFGR1_REG_INDEX                  ((uint8_t)4)

#define RCC_FLAG_MASK                    ((uint8_t)0x1F)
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
#define RCC_FLAG_HSIRDY                  ((uint8_t)((CR_REG_INDEX << 5U) | RCC_CR_HSIRDY_Pos)) /*!< Internal High Speed clock ready flag */
#define RCC_FLAG_HSERDY                  ((uint8_t)((CR_REG_INDEX << 5U) | RCC_CR_HSERDY_Pos)) /*!< External High Speed clock ready flag */
#define RCC_FLAG_PLLRDY                  ((uint8_t)((CR_REG_INDEX << 5U) | RCC_CR_PLLRDY_Pos)) /*!< PLL clock ready flag */

/* Flags in the CSR register */
#define RCC_FLAG_LSIRDY                  ((uint8_t)((CSR_REG_INDEX << 5U) | RCC_CSR_LSIRDY_Pos))   /*!< Internal Low Speed oscillator Ready */
#define RCC_FLAG_OBLRST                  ((uint8_t)((CSR_REG_INDEX << 5U) | RCC_CSR_OBLRSTF_Pos))  /*!< Option byte loader reset flag */
#define RCC_FLAG_PINRST                  ((uint8_t)((CSR_REG_INDEX << 5U) | RCC_CSR_PINRSTF_Pos))  /*!< PIN reset flag reset flag*/
#define RCC_FLAG_PWRRST                  ((uint8_t)((CSR_REG_INDEX << 5U) | RCC_CSR_PWRRSTF_Pos))  /*!< POR/PDR reset flag */
#define RCC_FLAG_SFTRST                  ((uint8_t)((CSR_REG_INDEX << 5U) | RCC_CSR_SFTRSTF_Pos))  /*!< Software Reset flag */
#define RCC_FLAG_IWDGRST                 ((uint8_t)((CSR_REG_INDEX << 5U) | RCC_CSR_IWDGRSTF_Pos)) /*!< Independent Watchdog reset flag */
#define RCC_FLAG_WWDGRST                 ((uint8_t)((CSR_REG_INDEX << 5U) | RCC_CSR_WWDGRSTF_Pos)) /*!< Window watchdog reset flag */
#define RCC_FLAG_LPWRRST                 ((uint8_t)((CSR_REG_INDEX << 5U) | RCC_CSR_LPWRRSTF_Pos)) /*!< Low-Power reset flag */

/* Flags in the BDCR register */
#define RCC_FLAG_LSERDY                  ((uint8_t)((BDCR_REG_INDEX << 5U) | RCC_BDCR_LSERDY_Pos)) /*!< External Low Speed oscillator Ready */

/* Flags in the CFGR1 register */
#define RCC_FLAG_HSI48MRDY               ((uint8_t)((CFGR1_REG_INDEX << 5U) | RCC_CFGR1_HSI48RDY_Pos)) /*!< Internal High Speed clock ready flag */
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
#define DAP_RCC_GET_FLAG(__FLAG__) (((((((__FLAG__) >> 5U) == CR_REG_INDEX)?   RCC->CR  : \
                                        ((((__FLAG__) >> 5U) == BDCR_REG_INDEX)? RCC->BDCR : \
                                        ((((__FLAG__) >> 5U) == CFGR1_REG_INDEX)? RCC->CFGR1 : RCC->CSR))) & \
                                       (1U << ((__FLAG__) & RCC_FLAG_MASK))) != RESET) ? 1U : 0U)

                                       /** @defgroup RCC_APB2_Clock_Enable_Disable APB2 Clock Enable Disable
  * @brief  Enable or disable the High Speed APB (APB2) peripheral clock.
  * @note   After reset, the peripheral clock (used for registers read/write access)
  *         is disabled and the application software has to enable this clock before
  *         using it.
  * @{
  */
#define DAP_RCC_SYSCFG_CLK_ENABLE()   do { \
                                        __IO uint32_t tmpreg; \
                                        SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);\
                                        /* Delay after an RCC peripheral clock enabling */\
                                        tmpreg = READ_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);\
                                        (void)(tmpreg); \
                                      } while(0U)

/** @defgroup RCC_APB1_Clock_Enable_Disable APB1 Clock Enable Disable
  * @brief  Enable or disable the Low Speed APB (APB1) peripheral clock.
  * @note   After reset, the peripheral clock (used for registers read/write access)
  *         is disabled and the application software has to enable this clock before
  *         using it.
  * @{
  */
#define DAP_RCC_PWR_CLK_ENABLE()   do { \
                                        __IO uint32_t tmpreg; \
                                        SET_BIT(RCC->APB1ENR, RCC_APB1ENR_PWREN);\
                                        /* Delay after an RCC peripheral clock enabling */\
                                        tmpreg = READ_BIT(RCC->APB1ENR, RCC_APB1ENR_PWREN);\
                                        (void)(tmpreg); \
                                      } while(0U)


#define LL_OK                         0
#define LL_ERR_TIMEOUT                -2

/** @defgroup RCC_PLL_Clock_Source PLL Clock Source
  * @{
  */

#define RCC_PLLSOURCE_HSI             0x00000000U                            /*!< HSI clock selected as PLL entry clock source */
#define RCC_PLLSOURCE_HSE             RCC_CFGR_PLLSRC                        /*!< HSE clock selected as PLL entry clock source */
#define RCC_PLLSOURCE_HSE_DIV2        (RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE)
/** @defgroup RCC_HSE_Freq HSE Config
  * @{
  */
#define RCC_HSE_4_6MHz                0x00000000U                                 /*!< HSE low drive capability */
#define RCC_HSE_4_8MHz                RCC_CFGR2_HSEDRV_0                          /*!< HSE medium drive capability */
#define RCC_HSE_8_16MHz               RCC_CFGR2_HSEDRV_1                          /*!< HSE hign drive capability */
#define RCC_HSE_16_32MHz              RCC_CFGR2_HSEDRV                            /*!< HSE very high drive capability */

/** @defgroup FLASH_Latency FLASH Latency
  * @{
  */
#define FLASH_LATENCY_0               0x00000000UL                                                       /*!< FLASH Zero wait state */
#define FLASH_LATENCY_1               FLASH_ACR_LATENCY_0                                                /*!< FLASH One wait state */
#define FLASH_LATENCY_3               (FLASH_ACR_LATENCY_0 | FLASH_ACR_LATENCY_1)                        /*!< FLASH Three wait state */
#define FLASH_LATENCY_4               FLASH_ACR_LATENCY_2                                                /*!< FLASH Four wait state */
#define FLASH_LATENCY_5               (FLASH_ACR_LATENCY_0 | FLASH_ACR_LATENCY_2)                        /*!< FLASH Five wait state */
#define FLASH_LATENCY_6               (FLASH_ACR_LATENCY_1 | FLASH_ACR_LATENCY_2)                        /*!< FLASH Six wait state */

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
  *            APB1 Prescaler                 = 2
  *            APB2 Prescaler                 = 1
  *            HSE Frequency(Hz)              = 24000000
  *            HSE PREDIV1                    = 1
  *            PLLMUL                         = 6
  *            Flash Latency(WS)              = 2
  * @param  None
  * @retval None
  */
void sdk_init(void)
{
    /* Set the PRIGROUP[10:8] bits according to the PriorityGroup parameter value */
    NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_3);

    /* Reset of all peripherals  */
    DAP_RCC_SYSCFG_CLK_ENABLE();
    DAP_RCC_PWR_CLK_ENABLE();

    /* Make sure HSI is ON and SYSCLK is switched back to HSI before touching
     * HSE/PLL. When the bootloader jumps to the interface application it may
     * leave SYSCLK running from PLL; disabling PLL while it is the system
     * clock would hang the interface in sdk_init(). */
    RCC->CR |= RCC_CR_HSION;
    if (CLK_WaitStable(RCC_FLAG_HSIRDY, SET, 0x00020000U) == LL_ERR_TIMEOUT) {
        return;
    }
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_HSI);
    while ((RCC->CFGR & RCC_CFGR_SWS_Msk) != RCC_CFGR_SWS_HSI) {
    }
    if ((RCC->CR & RCC_CR_PLLON) != 0U) {
        RCC->CR &= ~RCC_CR_PLLON;
        while ((RCC->CR & RCC_CR_PLLRDY) != 0U) {
        }
    }


    /*----------------------------- HSI48M Configuration --------------------------*/
#if USB_CLK_USE_HSI48M
    /* Enable the Internal High Speed oscillator (HSI48M). */
    RCC->CFGR1 |= RCC_CFGR1_HSI48ON;

    /* Wait till HSI48M is ready */
    if( CLK_WaitStable( RCC_FLAG_HSI48MRDY, SET, 0x00020000) == LL_ERR_TIMEOUT ) { 
        return;
    }
#endif

    /* Configure oscillator */
#if defined(DAPLINK_BL)
    /*-------------------------------- PLL Configuration -----------------------*/
    /* Disable the main PLL. */
    //for bootloader pll default is off

    /* Configure the main PLL clock source and multiplication factors. 
     * PLL output frequency range : 48MHz~168MHz
     * PLL input frequency range : 8MHz~25MHz
     * HSI used as PLL clock source : PLLCLK = HSI * PLLMUL = 8 * 18 = 144MHz
    */
    MODIFY_REG(RCC->CFGR, (RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL | RCC_CFGR_PLLXTPRE),(RCC_PLLSOURCE_HSI | RCC_CFGR_PLLMULL18));
#else
    /*----------------------------- HSE Configuration --------------------------*/
    /* Switch Off HSE. */
    RCC->CR &= ~RCC_CR_HSEON;
    RCC->CR &= ~RCC_CR_HSEBYP;
    
    /* Wait till HSE is off */
    if( CLK_WaitStable( RCC_FLAG_HSERDY, RESET, 0x00020000) == LL_ERR_TIMEOUT ) { 
        return;
    }

    /*Set HSE Driver*/
    MODIFY_REG(RCC->CFGR2, RCC_CFGR2_HSEDRV, RCC_HSE_16_32MHz);

    /* Switch On HSE. */
    RCC->CR |= RCC_CR_HSEON;

    /* Check the HSE State */
    if( CLK_WaitStable( RCC_FLAG_HSERDY, SET, 0x00020000) == LL_ERR_TIMEOUT ) {
        /* No valid HSE: fall back to HSI PLL (same 144MHz as bootloader) */
        RCC->CR &= ~RCC_CR_HSEON;
        MODIFY_REG(RCC->CFGR, (RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL | RCC_CFGR_PLLXTPRE),
                   (RCC_PLLSOURCE_HSI | RCC_CFGR_PLLMULL18));
    } else {
        /* Configure the main PLL clock source and multiplication factors.
         * PLL output frequency range : 48MHz~168MHz
         * PLL input frequency range : 8MHz~25MHz
         * HSE used as PLL clock source : PLLCLK = HSE/PREDIV1 * PLLMUL = HSE/(RCC_CFGR_PLLXTPRE+1)=24MHz*6=144MHz
         */
        MODIFY_REG(RCC->CFGR, (RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL | RCC_CFGR_PLLXTPRE),
                   (RCC_PLLSOURCE_HSE | RCC_CFGR_PLLMULL6));
    }
#endif
    /* Enable the main PLL. */
    RCC->CR |= RCC_CR_PLLON;
    /* Wait till PLL is ready */
    while (( RCC->CR & RCC_CR_PLLRDY ) == RESET) {

    }


    /* Increasing the number of wait states because of higher CPU frequency
     * Fhclk <= 28MHz: 0 (1 HCLK cycles)
     * 28MHz < Fhclk <= 60MHz: 1 (2 HCLK cycles)
     * 60MHz < Fhclk <= 90MHz: 3 (4 HCLK cycles)
     * 90MHz < Fhclk <= 120MHz: 4 (5 HCLK cycles)
     * 120MHz < Fhclk <= 140MHz: 5 (6 HCLK cycles) 
     * 140MHz < Fhclk: 6 (7 HCLK cycles)
     */
    /* Program the new number of wait states to the LATENCY bits in the FLASH_ACR register */
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_LATENCY_6);

    /*------------------------- HCLK Configuration ---------------------------*/
    /* Set the highest APBx dividers in order to ensure that we do not go through
    a non-spec phase whatever we decrease or increase HCLK. */
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV16);
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, (RCC_CFGR_PPRE1_DIV16<<3));
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1);       /* AHB clock 1 division base SYSCLK */
    /*------------------------- SYSCLK Configuration ---------------------------*/
    /* PLL is selected as System Clock Source */
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    /* Wait till SYSCLK switch is ready */
    while (( RCC->CFGR & RCC_CFGR_SWS_Msk ) != RCC_CFGR_SWS_PLL) {
    }

    /* Decreasing the number of wait states because of lower CPU frequency
     * Fhclk <= 28MHz: 0 (1 HCLK cycles)
     * 28MHz < Fhclk <= 60MHz: 1 (2 HCLK cycles)
     * 60MHz < Fhclk <= 90MHz: 3 (4 HCLK cycles)
     * 90MHz < Fhclk <= 120MHz: 4 (5 HCLK cycles)
     * 120MHz < Fhclk <= 140MHz: 5 (6 HCLK cycles) 
     * 140MHz < Fhclk: 6 (7 HCLK cycles)
     */
    /* Program the new number of wait states to the LATENCY bits in the FLASH_ACR register */
    //MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_LATENCY_6);

    /*-------------------------- PCLK1 Configuration ---------------------------*/
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV1);     /* APB1 clock 1 division base HCLK */
    /*-------------------------- PCLK2 Configuration ---------------------------*/
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE1_DIV2<<3);  /* APB2 clock 2 division base HCLK */

    /* Update SystemCoreClock variable according to Clock Register Values. */
    SystemCoreClockUpdate();

#if USB_CLK_USE_HSI48M
    /* Set USB clock source */
    MODIFY_REG(RCC->CFGR1, RCC_CFGR1_USBSELHSI48, RCC_CFGR1_USBSELHSI48);
#else 
    /* Set USB division */
    MODIFY_REG(RCC->CFGR, RCC_CFGR_USBPRE, RCC_CFGR_USBPRE_2);      /* USB clock 3 division base HCLK */
    /* Set USB clock source */
    MODIFY_REG(RCC->CFGR1, RCC_CFGR1_USBSELHSI48, 0);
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
