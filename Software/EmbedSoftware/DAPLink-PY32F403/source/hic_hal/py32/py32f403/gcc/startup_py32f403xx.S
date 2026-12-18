/**
  ******************************************************************************
  * @file      startup_py32f403xx.s
  * @author    MCU Application Team
  * @brief     PY32F403xx devices vector table GCC toolchain.
  *            This module performs:
  *                - Set the initial SP
  *                - Set the initial PC == Reset_Handler,
  *                - Set the vector table entries with the exceptions ISR address,
  *                - Configure the clock system
  *                - Branches to main in the C library (which eventually
  *                  calls main()).
  *            After Reset the Cortex-M4 processor is in Thread mode,
  *            priority is Privileged, and the Stack is set to Main.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2023 Puya Semiconductor Co.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by Puya under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
    .syntax unified
    .arch   armv7e-m
    //.fpu    softvfp
    .cpu    cortex-m4
    .thumb

/******************************************************************************
*
* The minimal vector table for a Cortex-M4.  Note that the proper constructs
* must be placed on this to ensure that it ends up at physical address
* 0x0000.0000.
*
******************************************************************************/
    .section    .isr_vector,"a",%progbits
    .align      2
    .global     g_pfnVectors
    .type       g_pfnVectors, %object
g_pfnVectors:
    .word       __StackTop              /* Top of Stack */
    .word       Reset_Handler           /* Reset Handler */
    .word       NMI_Handler             /* NMI Handler*/
    .word       HardFault_Handler       /* Hard Fault Handler*/
    .word       MemManage_Handler       /* MPU Fault Handler*/
    .word       BusFault_Handler        /* Bus Fault Handler*/
    .word       UsageFault_Handler      /* Usage Fault Handler*/
    .word       0                       /* Reserved*/
    .word       DAPLINK_BUILD_KEY       /* DAPLINK: Build type (BL/IF)*/
    .word       DAPLINK_HIC_ID          /* DAPLINK: Compatibility*/
    .word       DAPLINK_VERSION         /* DAPLINK: Version*/
    .word       SVC_Handler             /* SVCall Handler*/
    .word       DebugMon_Handler        /* Debug Monitor Handler*/
    .word       g_board_info            /* DAPLINK: Pointer to board/family/target info*/
    .word       PendSV_Handler          /* PendSV Handler*/
    .word       SysTick_Handler         /* SysTick Handler*/

    /* External Interrupts */
    .word       WWDG_IRQHandler             /* Window Watchdog */
    .word       PVD_IRQHandler              /* PVD through EXTI Line detect */
    .word       TAMPER_IRQHandler           /* Tamper */
    .word       RTC_IRQHandler              /* RTC */
    .word       FLASH_IRQHandler            /* Flash */
    .word       RCC_CTC_IRQHandler          /* RCC */
    .word       EXTI0_IRQHandler            /* EXTI Line 0 */
    .word       EXTI1_IRQHandler            /* EXTI Line 1 */
    .word       EXTI2_IRQHandler            /* EXTI Line 2 */
    .word       EXTI3_IRQHandler            /* EXTI Line 3 */
    .word       EXTI4_IRQHandler            /* EXTI Line 4 */
    .word       DMA1_Channel1_IRQHandler    /* DMA1 Channel 1 */
    .word       DMA1_Channel2_IRQHandler    /* DMA1 Channel 2 */
    .word       DMA1_Channel3_IRQHandler    /* DMA1 Channel 3 */
    .word       DMA1_Channel4_IRQHandler    /* DMA1 Channel 4 */
    .word       DMA1_Channel5_IRQHandler    /* DMA1 Channel 5 */
    .word       DMA1_Channel6_IRQHandler    /* DMA1 Channel 6 */
    .word       DMA1_Channel7_IRQHandler    /* DMA1 Channel 7 */
    .word       ADC1_2_IRQHandler           /* ADC1_2 */
    .word       USB_IRQHandler              /* USBFS */
    .word       CAN_IRQHandler              /* CAN */
    .word       0                           /* Reserved*/
    .word       0                           /* Reserved*/
    .word       EXTI9_5_IRQHandler          /* EXTI Line 9..5 */
    .word       TIM1_BRK_TIM9_IRQHandler    /* TIM1 Break，TIM9 */
    .word       TIM1_UP_TIM10_IRQHandler    /* TIM1 Update，TIM10 */
    .word       TIM1_TRG_COM_TIM11_IRQHandler   /* TIM1 Trigger and Commutation, TIM11 */
    .word       TIM1_CC_IRQHandler          /* TIM1 Capture Compare */
    .word       TIM2_IRQHandler             /* TIM2 */
    .word       TIM3_IRQHandler             /* TIM3 */
    .word       TIM4_IRQHandler             /* TIM4 */
    .word       I2C1_EV_IRQHandler          /* I2C1 Event */
    .word       I2C1_ER_IRQHandler          /* I2C1 Error */
    .word       I2C2_EV_IRQHandler          /* I2C2 Event */
    .word       I2C2_ER_IRQHandler          /* I2C2 Error */
    .word       SPI1_IRQHandler             /* SPI1 */
    .word       SPI2_IRQHandler             /* SPI2 */
    .word       USART1_IRQHandler           /* USART1 */
    .word       USART2_IRQHandler           /* USART2 */
    .word       USART3_IRQHandler           /* USART3 */
    .word       EXTI15_10_IRQHandler        /* EXTI Line 15..10 */
    .word       RTC_Alarm_IRQHandler        /* RTC Alarm through EXTI Line */
    .word       0                           /* Reserved*/
    .word       TIM8_BRK_TIM12_IRQHandler   /* TIM8 Break，TIM12 */
    .word       TIM8_UP_TIM13_IRQHandler    /* TIM8 Update，TIM13 */
    .word       TIM8_TRG_COM_TIM14_IRQHandler   /* TIM8 Trigger and Commutation, TIM14 */
    .word       TIM8_CC_IRQHandler          /* TIM8 Capture Compare */
    .word       ADC3_IRQHandler             /* ADC3 */
    .word       ESMC_IRQHandler             /* ESMC */
    .word       SDIO_IRQHandler             /* SDIO */
    .word       TIM5_IRQHandler             /* TIM5 */
    .word       SPI3_IRQHandler             /* SPI3 */
    .word       USART4_IRQHandler           /* USART4 */
    .word       USART5_IRQHandler           /* USART5 */
    .word       TIM6_IRQHandler             /* TIM6 */
    .word       TIM7_IRQHandler             /* TIM7 */
    .word       DMA2_Channel1_IRQHandler    /* DMA2 Channel 1 */
    .word       DMA2_Channel2_IRQHandler    /* DMA2 Channel 2 */
    .word       DMA2_Channel3_IRQHandler    /* DMA3 Channel 3 */
    .word       DMA2_Channel4_5_IRQHandler  /* DMA1 Channel 5..4 */

    .size       g_pfnVectors, .-g_pfnVectors

/**
 * @brief  This is the code that gets called when the processor first
 *          starts execution following a reset event. Only the absolutely
 *          necessary set is performed, after which the application
 *          supplied main() routine is called.
 * @param  None
 * @retval : None
*/
    .text
    .thumb

    .thumb_func
    .globl      Reset_Handler
    .weak       Reset_Handler
    .type       Reset_Handler, %function
Reset_Handler:
    cpsid       i
    /* Remap vector table to the image's own vector table (required for IF offset boot). */
    ldr         r0, =0xE000ED08
    ldr         r1, =g_pfnVectors
    str         r1, [r0]
    ldr         r0, =__StackTop
    mov         sp, r0          /* set stack pointer */
    cpsie       i

    /* Copy the data segment initializers from flash to SRAM */
    ldr         r0, =__data_start__
    ldr         r1, =__data_end__
    ldr         r2, =_etext
    movs        r3, #0
    b           LoopCopyDataInit

CopyDataInit:
    ldr         r4, [r2, r3]
    str         r4, [r0, r3]
    adds        r3, r3, #4

LoopCopyDataInit:
    adds        r4, r0, r3
    cmp         r4, r1
    bcc         CopyDataInit
  
    /* Zero fill the bss segment. */
    ldr         r2, =__bss_start__
    ldr         r4, =__bss_end__
    movs        r3, #0
    b           LoopFillZerobss

FillZerobss:
    str         r3, [r2]
    adds        r2, r2, #4

LoopFillZerobss:
    cmp         r2, r4
    bcc         FillZerobss
#ifndef __NO_SYSTEM_INIT
    /* Call the clock system intitialization function.*/
    bl          SystemInit
#endif
    /* Call static constructors */
    bl          __libc_init_array
    /* Call the application's entry point.*/
    bl          main

LoopForever:
    b           LoopForever
    
    .pool
    .size       Reset_Handler, .-Reset_Handler

/**
 * @brief  This is the code that gets called when the processor receives an
 *         unexpected interrupt.  This simply enters an infinite loop, preserving
 *         the system state for examination by a debugger.
 *
 * @param  None
 * @retval : None
*/
    .align      1
    .thumb_func
    .global     Default_Handler
    .weak       Default_Handler
    .type       Default_Handler, %function
Default_Handler:
    b           Default_Handler
    .size  Default_Handler, .-Default_Handler
/*******************************************************************************
*
* Provide weak aliases for each Exception handler to the Default_Handler.
* As they are weak aliases, any function with the same name will override
* this definition.
*
*******************************************************************************/
    .weak NMI_Handler
    .thumb_set NMI_Handler,Default_Handler

    .weak HardFault_Handler
    .thumb_set HardFault_Handler,Default_Handler

    .weak MemManage_Handler
    .thumb_set MemManage_Handler,Default_Handler

    .weak BusFault_Handler
    .thumb_set BusFault_Handler,Default_Handler

    .weak UsageFault_Handler
    .thumb_set UsageFault_Handler,Default_Handler

    .weak SVC_Handler
    .thumb_set SVC_Handler,Default_Handler

    .weak DebugMon_Handler
    .thumb_set DebugMon_Handler,Default_Handler

    .weak PendSV_Handler
    .thumb_set PendSV_Handler,Default_Handler

    .weak SysTick_Handler
    .thumb_set SysTick_Handler,Default_Handler

    .weak WWDG_IRQHandler
    .thumb_set WWDG_IRQHandler,Default_Handler

    .weak PVD_IRQHandler
    .thumb_set PVD_IRQHandler,Default_Handler

    .weak TAMPER_IRQHandler
    .thumb_set TAMPER_IRQHandler,Default_Handler

    .weak RTC_IRQHandler
    .thumb_set RTC_IRQHandler,Default_Handler

    .weak FLASH_IRQHandler
    .thumb_set FLASH_IRQHandler,Default_Handler

    .weak RCC_CTC_IRQHandler
    .thumb_set RCC_CTC_IRQHandler,Default_Handler

    .weak EXTI0_IRQHandler
    .thumb_set EXTI0_IRQHandler,Default_Handler

    .weak EXTI1_IRQHandler
    .thumb_set EXTI1_IRQHandler,Default_Handler

    .weak EXTI2_IRQHandler
    .thumb_set EXTI2_IRQHandler,Default_Handler

    .weak EXTI3_IRQHandler
    .thumb_set EXTI3_IRQHandler,Default_Handler

    .weak EXTI4_IRQHandler
    .thumb_set EXTI4_IRQHandler,Default_Handler

    .weak DMA1_Channel1_IRQHandler
    .thumb_set DMA1_Channel1_IRQHandler,Default_Handler

    .weak DMA1_Channel2_IRQHandler
    .thumb_set DMA1_Channel2_IRQHandler,Default_Handler

    .weak DMA1_Channel3_IRQHandler
    .thumb_set DMA1_Channel3_IRQHandler,Default_Handler

    .weak DMA1_Channel4_IRQHandler
    .thumb_set DMA1_Channel4_IRQHandler,Default_Handler

    .weak DMA1_Channel5_IRQHandler
    .thumb_set DMA1_Channel5_IRQHandler,Default_Handler

    .weak DMA1_Channel6_IRQHandler
    .thumb_set DMA1_Channel6_IRQHandler,Default_Handler

    .weak DMA1_Channel7_IRQHandler
    .thumb_set DMA1_Channel7_IRQHandler,Default_Handler

    .weak ADC1_2_IRQHandler
    .thumb_set ADC1_2_IRQHandler,Default_Handler

    .weak USB_IRQHandler
    .thumb_set USB_IRQHandler,Default_Handler

    .weak CAN_IRQHandler
    .thumb_set CAN_IRQHandler,Default_Handler

    .weak EXTI9_5_IRQHandler
    .thumb_set EXTI9_5_IRQHandler,Default_Handler

    .weak TIM1_BRK_TIM9_IRQHandler
    .thumb_set TIM1_BRK_TIM9_IRQHandler,Default_Handler

    .weak TIM1_UP_TIM10_IRQHandler
    .thumb_set TIM1_UP_TIM10_IRQHandler,Default_Handler

    .weak TIM1_TRG_COM_TIM11_IRQHandler
    .thumb_set TIM1_TRG_COM_TIM11_IRQHandler,Default_Handler

    .weak TIM1_CC_IRQHandler
    .thumb_set TIM1_CC_IRQHandler,Default_Handler

    .weak TIM2_IRQHandler
    .thumb_set TIM2_IRQHandler,Default_Handler

    .weak TIM3_IRQHandler
    .thumb_set TIM3_IRQHandler,Default_Handler

    .weak TIM4_IRQHandler
    .thumb_set TIM4_IRQHandler,Default_Handler

    .weak I2C1_EV_IRQHandler
    .thumb_set I2C1_EV_IRQHandler,Default_Handler

    .weak I2C1_ER_IRQHandler
    .thumb_set I2C1_ER_IRQHandler,Default_Handler

    .weak I2C2_EV_IRQHandler
    .thumb_set I2C2_EV_IRQHandler,Default_Handler

    .weak I2C2_ER_IRQHandler
    .thumb_set I2C2_ER_IRQHandler,Default_Handler

    .weak SPI1_IRQHandler
    .thumb_set SPI1_IRQHandler,Default_Handler

    .weak SPI2_IRQHandler
    .thumb_set SPI2_IRQHandler,Default_Handler

    .weak USART1_IRQHandler
    .thumb_set USART1_IRQHandler,Default_Handler

    .weak USART2_IRQHandler
    .thumb_set USART2_IRQHandler,Default_Handler

    .weak USART3_IRQHandler
    .thumb_set USART3_IRQHandler,Default_Handler

    .weak EXTI15_10_IRQHandler
    .thumb_set EXTI15_10_IRQHandler,Default_Handler

    .weak RTC_Alarm_IRQHandler
    .thumb_set RTC_Alarm_IRQHandler,Default_Handler

    .weak TIM8_BRK_TIM12_IRQHandler
    .thumb_set TIM8_BRK_TIM12_IRQHandler,Default_Handler

    .weak TIM8_UP_TIM13_IRQHandler
    .thumb_set TIM8_UP_TIM13_IRQHandler,Default_Handler

    .weak TIM8_TRG_COM_TIM14_IRQHandler
    .thumb_set TIM8_TRG_COM_TIM14_IRQHandler,Default_Handler

    .weak TIM8_CC_IRQHandler
    .thumb_set TIM8_CC_IRQHandler,Default_Handler

    .weak ADC3_IRQHandler
    .thumb_set ADC3_IRQHandler,Default_Handler

    .weak ESMC_IRQHandler
    .thumb_set ESMC_IRQHandler,Default_Handler

    .weak SDIO_IRQHandler
    .thumb_set SDIO_IRQHandler,Default_Handler

    .weak TIM5_IRQHandler
    .thumb_set TIM5_IRQHandler,Default_Handler

    .weak SPI3_IRQHandler
    .thumb_set SPI3_IRQHandler,Default_Handler

    .weak USART4_IRQHandler
    .thumb_set USART4_IRQHandler,Default_Handler
    
    .weak USART5_IRQHandler
    .thumb_set USART5_IRQHandler,Default_Handler

    .weak TIM6_IRQHandler
    .thumb_set TIM6_IRQHandler,Default_Handler

    .weak TIM7_IRQHandler
    .thumb_set TIM7_IRQHandler,Default_Handler

    .weak DMA2_Channel1_IRQHandler
    .thumb_set DMA2_Channel1_IRQHandler,Default_Handler

    .weak DMA2_Channel2_IRQHandler
    .thumb_set DMA2_Channel2_IRQHandler,Default_Handler

    .weak DMA2_Channel3_IRQHandler
    .thumb_set DMA2_Channel3_IRQHandler,Default_Handler

    .weak DMA2_Channel4_5_IRQHandler
    .thumb_set DMA2_Channel4_5_IRQHandler,Default_Handler
