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

#include "gd32f30x.h"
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
#define DAP_RCC_AFIO_CLK_ENABLE()           RCU_APB2EN |= RCU_APB2EN_AFEN
#define DAP_RCC_GPIOA_CLK_ENABLE()          RCU_APB2EN |= RCU_APB2EN_PAEN
#define DAP_RCC_GPIOB_CLK_ENABLE()          RCU_APB2EN |= RCU_APB2EN_PBEN
#define DAP_RCC_GPIOC_CLK_ENABLE()          RCU_APB2EN |= RCU_APB2EN_PCEN
#define DAP_RCC_GPIOD_CLK_ENABLE()          RCU_APB2EN |= RCU_APB2EN_PDEN
#define DAP_RCC_GPIOE_CLK_ENABLE()          RCU_APB2EN |= RCU_APB2EN_PEEN

#define DAP_RCC_GPIOA_CLK_DISABLE()         RCU_APB2EN &= ~RCU_APB2EN_AFEN
#define DAP_RCC_GPIOB_CLK_DISABLE()         RCU_APB2EN &= ~RCU_APB2EN_PBEN
#define DAP_RCC_GPIOC_CLK_DISABLE()         RCU_APB2EN &= ~RCU_APB2EN_PCEN
#define DAP_RCC_GPIOD_CLK_DISABLE()         RCU_APB2EN &= ~RCU_APB2EN_PDEN
#define DAP_RCC_GPIOE_CLK_DISABLE()         RCU_APB2EN &= ~RCU_APB2EN_PEEN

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

    USB_CONNECT_PORT_ENABLE();

    /* Configure USB Connect */
    USB_CONNECT_OFF();
    pin_out_init(USB_CONNECT_PORT, USB_CONNECT_PIN_Bit);

    /* Configure Runing LED */
    pin_out_init(RUNNING_LED_PORT, RUNNING_LED_Bit);
    GPIO_BOP(RUNNING_LED_PORT) = RUNNING_LED_PIN;
    
    /* Configure Connected LED */
    pin_out_init(CONNECTED_LED_PORT, CONNECTED_LED_PIN_Bit);
    GPIO_BOP(CONNECTED_LED_PORT) = CONNECTED_LED_PIN;

    /* Configure CDC LED */
    pin_out_init(PIN_CDC_LED_PORT, PIN_CDC_LED_Bit);
    GPIO_BOP(PIN_CDC_LED_PORT) = PIN_CDC_LED;

    /* Configure MSC LED */
    pin_out_init(PIN_MSC_LED_PORT, PIN_MSC_LED_Bit);
    GPIO_BOP(PIN_MSC_LED_PORT) = PIN_MSC_LED;

    // reset button configured as gpio open drain output with a pullup
    pin_out_od_init(nRESET_PIN_PORT, nRESET_PIN_Bit);
    GPIO_BOP(nRESET_PIN_PORT) = nRESET_PIN;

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
        GPIO_BOP(PIN_HID_LED_PORT) = PIN_HID_LED;
    } else {
        GPIO_BC(PIN_HID_LED_PORT) = PIN_HID_LED;
    }
}

void gpio_set_cdc_led(gpio_led_state_t state)
{
    if( state ) {
        // LED is active high
        GPIO_BOP(PIN_CDC_LED_PORT) = PIN_CDC_LED;
    } else {
        GPIO_BC(PIN_CDC_LED_PORT) = PIN_CDC_LED;
    }
}

void gpio_set_msc_led(gpio_led_state_t state)
{
    if( state ) {
        // LED is active high
        GPIO_BOP(PIN_MSC_LED_PORT) = PIN_MSC_LED;
    } else {
        GPIO_BC(PIN_MSC_LED_PORT) = PIN_MSC_LED;
    }
}

uint8_t gpio_get_reset_btn_no_fwrd(void)
{
    //Button press is high level, realse state is low
    return ((GPIO_ISTAT(BOOTUF2_PIN_PORT) & BOOTUF2_PIN) ?  1 : 0);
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
