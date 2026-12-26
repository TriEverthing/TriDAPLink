/**
 * @file    IO_Config.h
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

#ifndef __IO_CONFIG_H__
#define __IO_CONFIG_H__

#include "gd32f30x.h"
#include "compiler.h"
#include "daplink.h"


COMPILER_ASSERT(DAPLINK_HIC_ID == 0x97960303);

//USB control pin
#define USB_CONNECT_PORT_ENABLE()    RCU_APB2EN |= RCU_APB2EN_PAEN
#define USB_CONNECT_PORT_DISABLE()   RCU_APB2EN &= ~RCU_APB2EN_PAEN
#define USB_CONNECT_PORT             GPIOA
#define USB_CONNECT_PIN_Bit          8
#define USB_CONNECT_PIN              (0x0001U << USB_CONNECT_PIN_Bit)
#define USB_CONNECT_ON()             GPIO_BC(USB_CONNECT_PORT) = USB_CONNECT_PIN
#define USB_CONNECT_OFF()            GPIO_BOP(USB_CONNECT_PORT) = USB_CONNECT_PIN
//Connected LED
#define CONNECTED_LED_PORT           GPIOB
#define CONNECTED_LED_PIN_Bit        12
#define CONNECTED_LED_PIN            (0x0001U << CONNECTED_LED_PIN_Bit)

//When bootloader, disable the target port(not used)
#define POWER_EN_PIN_PORT            GPIOB
#define POWER_EN_Bit                 15
#define POWER_EN_PIN                 (0x0001U << POWER_EN_Bit)

// nRESET OUT Pin
#define nRESET_PIN_PORT              GPIOA
#define nRESET_PIN_Bit               3
#define nRESET_PIN                   (0x0001U << nRESET_PIN_Bit)

// BOOT OUT Pin
#define BOOTUF2_PIN_PORT             GPIOB
#define BOOTUF2_PIN_Bit              14
#define BOOTUF2_PIN                  (0x0001U << BOOTUF2_PIN_Bit)

//SWD
#define SWCLK_TCK_PIN_PORT           GPIOA
#define SWCLK_TCK_PIN_Bit            5
#define SWCLK_TCK_PIN                (0x0001U << SWCLK_TCK_PIN_Bit)

#define SWDIO_OUT_PIN_PORT           GPIOA
#define SWDIO_OUT_PIN_Bit            7
#define SWDIO_OUT_PIN                (0x0001U << SWDIO_OUT_PIN_Bit)

#define SWDIO_IN_PIN_PORT            GPIOA
#define SWDIO_IN_PIN_Bit             6
#define SWDIO_IN_PIN                 (0x0001U << SWDIO_IN_PIN_Bit)

// TDI Pin   
#define TDI_OUT_PIN_PORT             GPIOB
#define TDI_OUT_PIN_Bit              5
#define TDI_OUT_PIN                  (0x0001U << TDI_OUT_PIN_Bit)

// SWO/TDO Pin
#define TDO_IN_PIN_PORT              GPIOB
#define TDO_IN_PIN_Bit               5
#define TDO_IN_PIN                   (0x0001U << TDO_IN_PIN_Bit)

//LEDs
//USB status LED
#define RUNNING_LED_PORT             GPIOB
#define RUNNING_LED_Bit              13
#define RUNNING_LED_PIN              (0x0001U << RUNNING_LED_Bit)

#define PIN_HID_LED_PORT             GPIOB
#define PIN_HID_LED_Bit              13
#define PIN_HID_LED                  (0x0001U << PIN_HID_LED_Bit)

#define PIN_CDC_LED_PORT             GPIOB
#define PIN_CDC_LED_Bit              13
#define PIN_CDC_LED                  (0x0001U << PIN_CDC_LED_Bit)

#define PIN_MSC_LED_PORT             GPIOB
#define PIN_MSC_LED_Bit              13
#define PIN_MSC_LED                  (0x0001U << PIN_MSC_LED_Bit)



#endif
