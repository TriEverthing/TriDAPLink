/**
 * @file    gpio.c
 * @brief
 *
 * DAPLink Interface Firmware
 * Copyright (c) 2009-2016, ARM Limited, All Rights Reserved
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

static void busy_wait(uint32_t cycles)
{
    volatile uint32_t i;
    i = cycles;

    while (i > 0) {
        i--;
    }
}

/** @defgroup RCC_APB2_Clock_Enable_Disable APB2 Clock Enable Disable
  * @brief  Enable or disable the High Speed APB (APB2) peripheral clock.
  * @note   After reset, the peripheral clock (used for registers read/write access)
  *         is disabled and the application software has to enable this clock before 
  *         using it.
  * @{   
  */
#define DAP_RCC_AFIO_CLK_ENABLE()           do { \
                                                __IO uint32_t tmpreg; \
                                                SET_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_AFIOEN);\
                                                /* Delay after an RCC peripheral clock enabling */\
                                                tmpreg = READ_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_AFIOEN);\
                                                (void)(tmpreg); \
                                            } while(0)

#define DAP_RCC_GPIOA_CLK_ENABLE()          do { \
                                                __IO uint32_t tmpreg; \
                                                SET_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPAEN); \
                                                /* Delay after an RCC peripheral clock enabling */ \
                                                tmpreg = READ_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPAEN); \
                                                (void)(tmpreg); \
                                            } while(0U)

#define DAP_RCC_GPIOB_CLK_ENABLE()          do { \
                                                __IO uint32_t tmpreg; \
                                                SET_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPBEN); \
                                                /* Delay after an RCC peripheral clock enabling */ \
                                                tmpreg = READ_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPBEN); \
                                                (void)(tmpreg); \
                                            } while(0U)

#define DAP_RCC_GPIOC_CLK_ENABLE()          do { \
                                                __IO uint32_t tmpreg; \
                                                SET_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPCEN); \
                                                /* Delay after an RCC peripheral clock enabling */ \
                                                tmpreg = READ_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPCEN); \
                                                (void)(tmpreg); \
                                            } while(0U)

#define DAP_RCC_GPIOD_CLK_ENABLE()          do { \
                                                __IO uint32_t tmpreg; \
                                                SET_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPDEN); \
                                                /* Delay after an RCC peripheral clock enabling */ \
                                                tmpreg = READ_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPDEN); \
                                                (void)(tmpreg); \
                                            } while(0U)

#define DAP_RCC_GPIOE_CLK_ENABLE()          do { \
                                                __IO uint32_t tmpreg; \
                                                SET_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPEEN); \
                                                /* Delay after an RCC peripheral clock enabling */ \
                                                tmpreg = READ_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPEEN); \
                                                (void)(tmpreg); \
                                            } while(0U)

#define DAP_RCC_GPIOA_CLK_DISABLE()          CLEAR_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPAEN)
#define DAP_RCC_GPIOB_CLK_DISABLE()          CLEAR_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPBEN)
#define DAP_RCC_GPIOC_CLK_DISABLE()          CLEAR_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPCEN)
#define DAP_RCC_GPIOD_CLK_DISABLE()          CLEAR_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPDEN)
#define DAP_RCC_GPIOE_CLK_DISABLE()          CLEAR_BIT(RCC->APB2PCLKEN, RCC_APB2PCLKEN_IOPEEN)


void gpio_init(void)
{
    // enable clock to ports
    DAP_RCC_GPIOA_CLK_ENABLE();
    DAP_RCC_GPIOB_CLK_ENABLE();
    DAP_RCC_GPIOC_CLK_ENABLE();
    DAP_RCC_GPIOD_CLK_ENABLE();
    DAP_RCC_GPIOE_CLK_ENABLE();
    // Enable USB connect pin
    DAP_RCC_AFIO_CLK_ENABLE();

    /* Configure Runing LED */
    pin_out_init(RUNNING_LED_PORT, RUNNING_LED_Bit);
    RUNNING_LED_PORT->PBSC = RUNNING_LED_PIN;
    
    /* Configure Connected LED */
    pin_out_init(CONNECTED_LED_PORT, CONNECTED_LED_PIN_Bit);
    CONNECTED_LED_PORT->PBSC = CONNECTED_LED_PIN;

    /* Configure CDC LED */
    pin_out_init(PIN_CDC_LED_PORT, PIN_CDC_LED_Bit);
    PIN_CDC_LED_PORT->PBSC = PIN_CDC_LED;

    /* Configure MSC LED */
    pin_out_init(PIN_MSC_LED_PORT, PIN_MSC_LED_Bit);
    PIN_MSC_LED_PORT->PBSC = PIN_MSC_LED;

    // reset button configured as gpio open drain output with a pullup
    pin_out_od_init(nRESET_PIN_PORT, nRESET_PIN_Bit);
    nRESET_PIN_PORT->PBSC = nRESET_PIN;

    // UF2 button configured as gpio input with a pulldown
    pin_in_init(BOOTUF2_PIN_PORT, BOOTUF2_PIN_Bit, 2);

    // Let the voltage rails stabilize.  This is especailly important
    // during software resets, since the target's 3.3v rail can take
    // 20-50ms to drain.  During this time the target could be driving
    // the reset pin low, causing the bootloader to think the reset
    // button is pressed.
    // Note: With optimization set to -O2 the value 1000000 delays for ~85ms
    busy_wait(1000000);
}

void gpio_set_hid_led(gpio_led_state_t state)
{
    if( state ) {
        // LED is active high
        PIN_HID_LED_PORT->PBSC = PIN_HID_LED;
    } else {
        PIN_HID_LED_PORT->PBC = PIN_HID_LED;
    }
}

void gpio_set_cdc_led(gpio_led_state_t state)
{
    if( state ) {
        // LED is active high
        PIN_CDC_LED_PORT->PBSC = PIN_CDC_LED;
    } else {
        PIN_CDC_LED_PORT->PBC = PIN_CDC_LED;
    }
}

void gpio_set_msc_led(gpio_led_state_t state)
{
    if( state ) {
        // LED is active high
        PIN_MSC_LED_PORT->PBSC = PIN_MSC_LED;
    } else {
        PIN_MSC_LED_PORT->PBC = PIN_MSC_LED;
    }
}

uint8_t gpio_get_reset_btn_no_fwrd(void)
{
    //Button press is high level, realse state is low
    return ((BOOTUF2_PIN_PORT->PID & BOOTUF2_PIN) ?  1 : 0);
}

uint8_t gpio_get_reset_btn_fwrd(void)
{
    return 0;
}


uint8_t GPIOGetButtonState(void)
{
    return 0;
}

void target_forward_reset(bool assert_reset)
{
    // Do nothing - reset is forwarded in gpio_get_sw_reset
}

void gpio_set_board_power(bool powerEnabled)
{
}
