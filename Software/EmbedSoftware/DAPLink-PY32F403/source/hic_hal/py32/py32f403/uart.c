/**
 * @file    uart.c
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

#include "string.h"

#include "py32f4xx.h"
#include "uart.h"
#include "gpio.h"
#include "util.h"
#include "circ_buf.h"
#include "IO_Config.h"

/*******************************************************************************
 * Global pre-processor symbols/macros ('#define')
 ******************************************************************************/
#define MSTR_CAT2_(a, b)                a##b
#define MSTR_CAT2(a, b)                 MSTR_CAT2_(a, b)

#define MSTR_CAT3_(a, b, c)             a##b##c
#define MSTR_CAT3(a, b, c)              MSTR_CAT3_(a, b, c)

#define MSTR_CAT4_(a, b, c, d)          a##b##c##d
#define MSTR_CAT4(a, b, c, d)           MSTR_CAT4_(a, b, c, d)

#define MSTR_CAT5_(a, b, c, d, e)       a##b##c##d##e
#define MSTR_CAT5(a, b, c, d, e)        MSTR_CAT5_(a, b, c, d, e)

#define UART_DIV_SAMPLING16(_PCLK_, _BAUD_)            (((_PCLK_)*25U)/(4U*(_BAUD_)))
#define UART_DIVMANT_SAMPLING16(_PCLK_, _BAUD_)        (UART_DIV_SAMPLING16((_PCLK_), (_BAUD_))/100U)
#define UART_DIVFRAQ_SAMPLING16(_PCLK_, _BAUD_)        (((UART_DIV_SAMPLING16((_PCLK_), (_BAUD_)) - (UART_DIVMANT_SAMPLING16((_PCLK_), (_BAUD_)) * 100U)) * 16U + 50U) / 100U)
/* UART BRR = mantissa + overflow + fraction
            = (UART DIVMANT << 4) + (UART DIVFRAQ & 0xF0) + (UART DIVFRAQ & 0x0FU) */
#define UART_BRR_SAMPLING16(_PCLK_, _BAUD_)            (((UART_DIVMANT_SAMPLING16((_PCLK_), (_BAUD_)) << 4U) + \
                                                        (UART_DIVFRAQ_SAMPLING16((_PCLK_), (_BAUD_)) & 0xF0U)) + \
                                                        (UART_DIVFRAQ_SAMPLING16((_PCLK_), (_BAUD_)) & 0x0FU))

#define UART_DIV_SAMPLING8(_PCLK_, _BAUD_)             (((_PCLK_)*25U)/(2U*(_BAUD_)))
#define UART_DIVMANT_SAMPLING8(_PCLK_, _BAUD_)         (UART_DIV_SAMPLING8((_PCLK_), (_BAUD_))/100U)
#define UART_DIVFRAQ_SAMPLING8(_PCLK_, _BAUD_)         (((UART_DIV_SAMPLING8((_PCLK_), (_BAUD_)) - (UART_DIVMANT_SAMPLING8((_PCLK_), (_BAUD_)) * 100U)) * 8U + 50U) / 100U)
/* UART BRR = mantissa + overflow + fraction
            = (UART DIVMANT << 4) + ((UART DIVFRAQ & 0xF8) << 1) + (UART DIVFRAQ & 0x07U) */
#define UART_BRR_SAMPLING8(_PCLK_, _BAUD_)             (((UART_DIVMANT_SAMPLING8((_PCLK_), (_BAUD_)) << 4U) + \
                                                        ((UART_DIVFRAQ_SAMPLING8((_PCLK_), (_BAUD_)) & 0xF8U) << 1U)) + \
                                                        (UART_DIVFRAQ_SAMPLING8((_PCLK_), (_BAUD_)) & 0x07U))

// For usart: PA9/PA10 are USART1_TX/RX (AF2)
#define CDC_USART_NUM                   1  //USART1
#define CDC_USART                       MSTR_CAT2(USART,CDC_USART_NUM)
// UART Intterupt
#define CDC_UART_IRQn                   MSTR_CAT3(USART,CDC_USART_NUM,_IRQn)
#define CDC_UART_IRQn_Handler           MSTR_CAT3(USART,CDC_USART_NUM,_IRQHandler)
// DMA request mapping values (SYSCFG CFGR DMA map)
#define CDC_UARTRX_DMA_MAP              0x0BU //USART1_RD
#define CDC_UARTTX_DMA_MAP              0x0CU //USART1_WR


#if (CDC_USART_NUM==1)
#define CDC_UART_ENABLE()               do { \
                                            __IO uint32_t tmpreg; \
                                            RCC->APB2ENR |= RCC_APB2ENR_USART1EN;\
                                            /* Delay after an RCC peripheral clock enabling */\
                                            tmpreg = RCC->APB2ENR & RCC_APB2ENR_USART1EN;\
                                            (void)(tmpreg); \
                                        } while(0U)
#define CDC_UART_DISABLE()              RCC->APB2ENR &= ~RCC_APB2ENR_USART1EN
#elif ( CDC_USART_NUM >= 2 && CDC_USART_NUM <= 5)
#define CDC_UART_ENABLE()               do { \
                                            __IO uint32_t tmpreg; \
                                            RCC->APB1ENR |= MSTR_CAT3(RCC_APB1ENR_USART,CDC_USART_NUM,EN);\
                                            /* Delay after an RCC peripheral clock enabling */\
                                            tmpreg = RCC->APB1ENR & MSTR_CAT3(RCC_APB1ENR_USART,CDC_USART_NUM,EN);\
                                            (void)(tmpreg); \
                                        } while(0U)
#define CDC_UART_DISABLE()              RCC->APB1ENR &= ~MSTR_CAT3(RCC_APB1ENR_USART,CDC_USART_NUM,EN)
#else
#error "Devce only support USART1, USART2, USART3, USART3, USART4, USART5!"
#endif

//DMA for UART
//DMA for UART_RX
#define CDC_RX_DMA_NUM                  1   //DMA1
#define CDC_RX_DMA_CH                   1   //Channel1
#define CDC_RX_DMA                      MSTR_CAT2(DMA,CDC_RX_DMA_NUM)
#define CDC_RX_DMA_Channel              MSTR_CAT4(DMA,CDC_RX_DMA_NUM,_Channel,CDC_RX_DMA_CH) //DMAx_Channelx
#define CDC_RX_DMA_FCG_ENABLE()         do { \
                                            __IO uint32_t tmpreg; \
                                            RCC->AHB1ENR |= MSTR_CAT3(RCC_AHB1ENR_DMA,CDC_RX_DMA_NUM,EN);\
                                            /* Delay after an RCC peripheral clock enabling */\
                                            tmpreg = RCC->AHB1ENR & MSTR_CAT3(RCC_AHB1ENR_DMA,CDC_RX_DMA_NUM,EN);\
                                            (void)(tmpreg); \
                                        } while(0U)

//DMA for UART_TX
#define CDC_TX_DMA_NUM                  2   //DMA2
#define CDC_TX_DMA_CH                   1   //Channel1
#define CDC_TX_DMA                      MSTR_CAT2(DMA,CDC_TX_DMA_NUM)
#define CDC_TX_DMA_Channel              MSTR_CAT4(DMA,CDC_TX_DMA_NUM,_Channel,CDC_TX_DMA_CH) //DMAx_Channelx
#define CDC_TX_DMA_FCG_ENABLE()         do { \
                                            __IO uint32_t tmpreg; \
                                            RCC->AHB1ENR |= MSTR_CAT3(RCC_AHB1ENR_DMA,CDC_TX_DMA_NUM,EN);\
                                            /* Delay after an RCC peripheral clock enabling */\
                                            tmpreg = RCC->AHB1ENR & MSTR_CAT3(RCC_AHB1ENR_DMA,CDC_TX_DMA_NUM,EN);\
                                            (void)(tmpreg); \
                                        } while(0U)
//DMA Interrupt
#if ( CDC_TX_DMA_NUM < 1 || CDC_TX_DMA_NUM > 2 || CDC_RX_DMA_NUM < 1 || CDC_RX_DMA_NUM > 2 ) 
#error "Devce only support DMA1, DMA2!"
#elif ((CDC_TX_DMA_CH < 1 || CDC_TX_DMA_CH > 7 ) && CDC_TX_DMA_NUM == 1 ) || ((CDC_RX_DMA_CH < 1 || CDC_RX_DMA_CH > 7 ) && CDC_RX_DMA_NUM == 1 )
#error "Devce only support DMA1_Channel1~7!"
#elif ((CDC_TX_DMA_CH < 1 || CDC_TX_DMA_CH > 5 ) && CDC_TX_DMA_NUM == 2 ) || ((CDC_RX_DMA_CH < 5 || CDC_RX_DMA_CH > 7 ) && CDC_RX_DMA_NUM == 2 )
#error "Devce only support DMA2_Channel1~5!"
#else

#if ((CDC_TX_DMA_CH == 4 || CDC_TX_DMA_CH == 5 ) && CDC_TX_DMA_NUM == 2 )
//DMA TX Interrupt
#define CDC_TX_DMA_IRQsn                DMA2_Channel4_5_IRQn
#define CDC_TX_DMA_IRQn_Handler         DMA2_Channel4_5_IRQHandler
#else
//DMA TX Interrupt
#define CDC_TX_DMA_IRQsn                MSTR_CAT5(DMA,CDC_TX_DMA_NUM,_Channel,CDC_TX_DMA_CH,_IRQn)
#define CDC_TX_DMA_IRQn_Handler         MSTR_CAT5(DMA,CDC_TX_DMA_NUM,_Channel,CDC_TX_DMA_CH,_IRQHandler)
#endif

#if ((CDC_RX_DMA_CH == 4 || CDC_RX_DMA_CH == 5 ) && CDC_RX_DMA_NUM == 2 )
//DMA RX Interrupt
#define CDC_RX_DMA_IRQsn                DMA2_Channel4_5_IRQn
#define CDC_RX_DMA_IRQn_Handler         DMA2_Channel4_5_IRQHandler
#else
//DMA RX Interrupt
#define CDC_RX_DMA_IRQsn                MSTR_CAT5(DMA,CDC_RX_DMA_NUM,_Channel,CDC_RX_DMA_CH,_IRQn)
#define CDC_RX_DMA_IRQn_Handler         MSTR_CAT5(DMA,CDC_RX_DMA_NUM,_Channel,CDC_RX_DMA_CH,_IRQHandler)
#endif

#endif

//GPIO for UART
//UART_TX
#define CDC_UART_TX_PORT                GPIOA
#define CDC_UART_TX_PIN_Bits            9
#define CDC_UART_TX_PIN                 (0x0001U << CDC_UART_TX_PIN_Bits)

//UART_RX
#define CDC_UART_RX_PORT                GPIOA
#define CDC_UART_RX_PIN_Bits            10
#define CDC_UART_RX_PIN                 (0x0001U << CDC_UART_RX_PIN_Bits)


#define BUFFER_SIZE                     (4096)
#define RX_OVRF_MSG                     "<DAPLink:Overflow>\r\n"
#define RX_OVRF_MSG_SIZE                (sizeof(RX_OVRF_MSG) - 1)
circ_buf_t read_buffer;
uint8_t read_buffer_data[BUFFER_SIZE];


static UART_Configuration configuration = {
    .Baudrate = 115200,
    .DataBits = UART_DATA_BITS_8,
    .Parity = UART_PARITY_NONE,
    .StopBits = UART_STOP_BITS_1,
    .FlowControl = UART_FLOW_CONTROL_NONE,
};

extern uint32_t SystemCoreClock;
extern const uint8_t APBPrescTable[8];

//USART_DMA_RX buffer
#define UARTRX_DMA_BUFFER_SIZE           (512) //Must small 1024
static uint8_t cdc_uart_rx_buf[UARTRX_DMA_BUFFER_SIZE];
static uint16_t cdc_uart_rx_rptr=0;

//USART_DMA_TX buffer
#define UARTTX_DMA_BUFFER_SIZE           (512) //Must small 1024
static uint8_t cdc_uart_tx_buf1[UARTTX_DMA_BUFFER_SIZE];
static uint8_t cdc_uart_tx_buf2[UARTTX_DMA_BUFFER_SIZE];
static uint8_t * cdc_uart_tx_buf = cdc_uart_tx_buf1;
static uint16_t cdc_uart_tx_wptr=0;

static uint8_t uart_is_initialzed=0;



void uart_rx_dma_fulsh(void);
void uart_tx_dma_fulsh(void);

void UART_TimeOout_TMR0_Config(uint16_t u16TimeoutBits);


static void clear_buffers(void)
{
    circ_buf_init(&read_buffer, read_buffer_data, BUFFER_SIZE);
    cdc_uart_rx_rptr = 0;

    cdc_uart_tx_wptr=0;
    cdc_uart_tx_buf = cdc_uart_tx_buf1;
}


/**
 * @brief  Set USART baudrate.
 * @param  [in] USARTx                  Pointer to USART instance register base
 *         This parameter can be one of the following values:
 *           @arg CM_USARTx:            USART unit instance register base
 * @param  [in] u32Baudrate             UART baudrate
 * @retval int32_t:
 *           - LL_OK:                   Set successfully.
 *           - LL_ERR_INVD_PARAM:       Set unsuccessfully.
 * @note The function uses fraction division to ensure baudrate accuracy if USART unit supports baudrate fraction division.
 */
int32_t USART_SetBaudrate(USART_TypeDef *USARTx, uint32_t u32Baudrate)
{
    /* uart mode */
    uint32_t pclk;

    /*-------------------------- USART BRR Configuration ---------------------*/
    if(USARTx == USART1) {
        /* USART1 is on APB2 */
        pclk = SystemCoreClock >> APBPrescTable[(RCC->CFGR & RCC_CFGR_PPRE2) >> RCC_CFGR_PPRE2_Pos];
    } else {
        /* USART2..5 are on APB1 */
        pclk = SystemCoreClock >> APBPrescTable[(RCC->CFGR & RCC_CFGR_PPRE1) >> RCC_CFGR_PPRE1_Pos];
    }

    if ((pclk > 0UL) && (u32Baudrate > 0UL)) {
        if( (USARTx->CR3 & USART_CR3_OVER8) !=0 ) {
            USARTx->BRR = UART_BRR_SAMPLING8(pclk, u32Baudrate);
        } else {  
            USARTx->BRR = UART_BRR_SAMPLING16(pclk, u32Baudrate);
        }
        return 0;
    }
    return -1;
}


int32_t uart_initialize(void)
{
    uint32_t u32CR1Value=0, u32CR2Value=0;

    if( uart_is_initialzed ) { return 1; }

    clear_buffers();

    /* Configure USART TX pin (PA9, AF2 = USART1_TX). */
    CDC_UART_TX_PORT->MODER = (CDC_UART_TX_PORT->MODER & (~(0x03U << (CDC_UART_TX_PIN_Bits * 2U)))) |
                              (0x02U << (CDC_UART_TX_PIN_Bits * 2U));
    CDC_UART_TX_PORT->OTYPER &= ~(GPIO_OTYPER_OT0 << CDC_UART_TX_PIN_Bits);
    CDC_UART_TX_PORT->OSPEEDR |= GPIO_OSPEEDR_OSPEED0 << (CDC_UART_TX_PIN_Bits * 2U);
    /* Configure USART RX pin (PA10, AF2 = USART1_RX). */
    CDC_UART_RX_PORT->MODER = (CDC_UART_RX_PORT->MODER & (~(0x03U << (CDC_UART_RX_PIN_Bits * 2U)))) |
                              (0x02U << (CDC_UART_RX_PIN_Bits * 2U));
    CDC_UART_RX_PORT->PUPDR = (CDC_UART_RX_PORT->PUPDR & (~(0x03U << (CDC_UART_RX_PIN_Bits * 2U)))) |
                              (0x01U << (CDC_UART_RX_PIN_Bits * 2U));
    /* PA9/PA10 alternate function = AF2 (USART1) */
    CDC_UART_TX_PORT->AFR[1] = (CDC_UART_TX_PORT->AFR[1] &
                                ~((0x0FU << ((CDC_UART_TX_PIN_Bits - 8U) * 4U)) |
                                  (0x0FU << ((CDC_UART_RX_PIN_Bits - 8U) * 4U)))) |
                               ((2U << ((CDC_UART_TX_PIN_Bits - 8U) * 4U)) |
                                (2U << ((CDC_UART_RX_PIN_Bits - 8U) * 4U)));

    /* Enable peripheral clock */
    CDC_UART_ENABLE();

    /* Initialize UART */
    // Odd, Even, None Parity
    if(configuration.Parity == UART_PARITY_ODD) {
        u32CR1Value |= USART_CR1_PS | USART_CR1_PCE;
    } else if(configuration.Parity == UART_PARITY_EVEN) {
        u32CR1Value |= USART_CR1_PCE;
        u32CR1Value &= ~USART_CR1_PS;
    } else { //UART_PARITY_NONE
        u32CR1Value &= ~(USART_CR1_PS | USART_CR1_PCE);
    }

    //Only 8 bit support
    u32CR1Value &= ~USART_CR1_M;

    // stop bits
    if(configuration.StopBits == UART_STOP_BITS_2) {
        u32CR2Value &= ~USART_CR2_STOP_0;
        u32CR2Value |= USART_CR2_STOP_1;  //Stop_2bit
    } else if(configuration.StopBits == UART_STOP_BITS_1_5) {
        u32CR2Value |= USART_CR2_STOP;  //Stop_1.5bit        
    } else {
        u32CR2Value &= ~USART_CR2_STOP; //Stop_1bis
    }

    /* Set control register CR1 */
    CDC_USART->CR1 = u32CR1Value;
    /* Set control register CR2 */
    CDC_USART->CR2 = u32CR2Value;
    /* Set control register CR3 */
    CDC_USART->CR3 = 0; //Not hardware flowcontrol

    /* Set baudrate */
    USART_SetBaudrate(CDC_USART, configuration.Baudrate);

    /* Configure DMA request mapping (SYSCFG CFGR) */
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);
    /* DMA1_Channel1 -> USART1_RX */
    MODIFY_REG(SYSCFG->CFGR[2], 0x7FU, CDC_UARTRX_DMA_MAP);
    /* DMA2_Channel1 -> USART1_TX */
    MODIFY_REG(SYSCFG->CFGR[3], (0x7FU << 24U), ((uint32_t)CDC_UARTTX_DMA_MAP << 24U));

    /* USART_TX DMA FCG enable */
    CDC_TX_DMA_FCG_ENABLE();
    /* USART_TX_DMA, Initialize DMA config structure. Fill each pstcDmaInit with default value */
    /* Source and Dest Address*/
    CDC_TX_DMA_Channel->CCR = 0;
    CDC_TX_DMA_Channel->CMAR = (uint32_t)cdc_uart_tx_buf;
    CDC_TX_DMA_Channel->CPAR = (uint32_t)(&CDC_USART->DR);
    /* BlockSize and TransCount */
    CDC_TX_DMA_Channel->CNDTR = 0;
    /* DMA_Channel Interrupt Disable, 8Bits , Soucre Address inc, Dst Address fixed */
    CDC_TX_DMA_Channel->CCR = DMA_CCR_MINC | DMA_CCR_DIR | DMA_CCR_TCIE;

    /* USART_RX DMA FCG enable */
    CDC_RX_DMA_FCG_ENABLE();
    /* USART_RX_DMA, Initialize DMA config structure. Fill each pstcDmaInit with default value */
    /* Source and Dest Address*/
    CDC_RX_DMA_Channel->CCR = 0;
    CDC_RX_DMA_Channel->CMAR = (uint32_t)cdc_uart_rx_buf;
    CDC_RX_DMA_Channel->CPAR = (uint32_t)(&CDC_USART->DR);
    /* BlockSize and TransCount */
    CDC_RX_DMA_Channel->CNDTR = UARTRX_DMA_BUFFER_SIZE;
    /* DMA_Channel Interrupt Enable, 8Bits , Soucre Address fixed, Dst Address inc , Destination Repeat */
    CDC_RX_DMA_Channel->CCR = DMA_CCR_MINC | DMA_CCR_CIRC | DMA_CCR_TCIE | DMA_CCR_HTIE;

    /* Clear Pending */
    NVIC_ClearPendingIRQ(CDC_RX_DMA_IRQsn);
    /* Set priority */
    /* Set CDC_RX_DMA_TC_IRQsn priority, Group Priority[3:0], SubPriority None */
    NVIC_SetPriority(CDC_RX_DMA_IRQsn, 3U);
    /* Enable NVIC */
    NVIC_EnableIRQ(CDC_RX_DMA_IRQsn);

    /* Clear Pending */
    NVIC_ClearPendingIRQ(CDC_TX_DMA_IRQsn);
    /* Set priority */
    /* Set CDC_RX_DMA_TC_IRQsn priority, Group Priority[3:0], SubPriority None */
    NVIC_SetPriority(CDC_TX_DMA_IRQsn, 5U);
    /* Enable NVIC */
    NVIC_EnableIRQ(CDC_TX_DMA_IRQsn);

#if 1
    /* Clear Pending */
    NVIC_ClearPendingIRQ(CDC_UART_IRQn);
    /* Set priority */
    /* Set CDC_RX_DMA_TC_IRQsn priority, Group Priority[3:0], SubPriority None */
    NVIC_SetPriority(CDC_UART_IRQn, 6U);
    /* Enable NVIC */
    NVIC_EnableIRQ(CDC_UART_IRQn);
    /* Enable Rx IDLE intterput. */
    CDC_USART->CR1 |= USART_CR1_IDLEIE;
#endif

    /* Global setting, ENABLE DMA_Channel (preserve MINC/CIRC/IRQ config) */
    CDC_RX_DMA_Channel->CCR |= DMA_CCR_EN;

    /* Enable UART DMA TX/RX function */
    CDC_USART->CR3 |= USART_CR3_DMAR | USART_CR3_DMAT;
    /* Enable UART TX/RX function */
    CDC_USART->CR1 |= USART_CR1_RE | USART_CR1_TE | USART_CR1_TE | USART_CR1_UE;

    uart_is_initialzed=1;
    return 1;
}

int32_t uart_uninitialize(void)
{
    clear_buffers();
    uart_is_initialzed=0;
    return 1;
}

int32_t uart_reset(void)
{
    clear_buffers();
    return 1;
}

int32_t uart_set_configuration(UART_Configuration *config)
{
    uint32_t u32CR1Value, u32CR2Value;

    // Read USART CR1 register
    u32CR1Value = CDC_USART->CR1;
    // Read USART CR2 register
    u32CR2Value = CDC_USART->CR2;

    // parity
    configuration.Parity = config->Parity;
    if(config->Parity == UART_PARITY_ODD) {
        u32CR1Value |= USART_CR1_PS | USART_CR1_PCE;
    } else if(config->Parity == UART_PARITY_EVEN) {
        u32CR1Value |= USART_CR1_PCE;
        u32CR1Value &= ~USART_CR1_PS;
    } else { //UART_PARITY_NONE
        u32CR1Value &= ~(USART_CR1_PS | USART_CR1_PCE);
    }

    //Only 8 bit support
    configuration.DataBits = UART_DATA_BITS_8;

    // stop bits
    if(config->StopBits == UART_STOP_BITS_2) {
        u32CR2Value &= ~USART_CR2_STOP_0;
        u32CR2Value |= USART_CR2_STOP_1;  //Stop_2bit
    } else if(config->StopBits == UART_STOP_BITS_1_5) {
        u32CR2Value |= USART_CR2_STOP;  //Stop_1.5bit        
    } else {
        u32CR2Value &= ~USART_CR2_STOP; //Stop_1bis
    }

    configuration.FlowControl = UART_FLOW_CONTROL_NONE;
    
    // Disable uart and Tx/Rx functions
    CDC_USART->CR1 &= ~(USART_CR1_RE | USART_CR1_TE);

    clear_buffers();

    /* Reset RX DMA to the start of its circular buffer */
    CDC_RX_DMA_Channel->CCR &= ~DMA_CCR_EN;
    CDC_RX_DMA_Channel->CNDTR = UARTRX_DMA_BUFFER_SIZE;
    CDC_RX_DMA->IFCR = CDC_RX_DMA->ISR;
    CDC_RX_DMA_Channel->CCR |= DMA_CCR_EN;

    /* Set baudrate */
    configuration.Baudrate = config->Baudrate;
    USART_SetBaudrate(CDC_USART, configuration.Baudrate);  

    CDC_USART->CR1 = u32CR1Value;
    CDC_USART->CR2 = u32CR2Value;

    // Enable uart Tx/Rx functions
    CDC_USART->CR1 |= USART_CR1_RE | USART_CR1_TE | USART_CR1_TE | USART_CR1_UE;

    return 1;
}

int32_t uart_get_configuration(UART_Configuration *config)
{
    config->Baudrate = configuration.Baudrate;
    config->DataBits = configuration.DataBits;
    config->Parity   = configuration.Parity;
    config->StopBits = configuration.StopBits;
    config->FlowControl = UART_FLOW_CONTROL_NONE;

    return 1;
}

//daplink cdc call funtion, set uart linecoding
void uart_set_control_line_state(uint16_t ctrl_bmp)
{

}

//daplink cdc call funtion, get tx buffer free space
int32_t uart_write_free(void)
{
    return UARTTX_DMA_BUFFER_SIZE - cdc_uart_tx_wptr;
}

//daplink cdc call funtion. write to send buffer
int32_t uart_write_data(uint8_t *data, uint16_t size)
{
    uint16_t remain_bytes = UARTTX_DMA_BUFFER_SIZE - cdc_uart_tx_wptr;
    size = size > remain_bytes ? remain_bytes : size;
    memcpy(cdc_uart_tx_buf + cdc_uart_tx_wptr, data, size);
    cdc_uart_tx_wptr = cdc_uart_tx_wptr + size;
    uart_tx_dma_fulsh();
    return size;
}

void uart_tx_dma_fulsh(void)
{
    if( CDC_TX_DMA_Channel->CNDTR == 0 && cdc_uart_tx_wptr > 0 ) { //Channel IDLE
        /* DMA channel function Disable for DMA config */
        CDC_TX_DMA_Channel->CCR &= ~DMA_CCR_EN;
        /* DMA Destnation Address */
        //CDC_TX_DMA_Channel->CPAR = (uint32_t)(&CDC_USART->DR);
        /* DMA Source Address */
        CDC_TX_DMA_Channel->CMAR = (uint32_t)cdc_uart_tx_buf;
        /* BlockSize and TransCount */
        CDC_TX_DMA_Channel->CNDTR = cdc_uart_tx_wptr;
        cdc_uart_tx_wptr = 0;
        /* DMA channel function Enbale */
        CDC_TX_DMA_Channel->CCR |= DMA_CCR_EN;
        /* Triger DMA TX */
        //CDC_USART->CR1 &= ~USART_CR1_TE;
        //CDC_USART->CR1 |= USART_CR1_TE;
        //CDC_USART->CR3 |= USART_CR3_DMAT;

        if( cdc_uart_tx_buf == cdc_uart_tx_buf1 ) {
            cdc_uart_tx_buf = cdc_uart_tx_buf2;
        } else {
            cdc_uart_tx_buf = cdc_uart_tx_buf1;            
        }
    }
}

//daplink cdc call funtion, read data rx circle buffer 
int32_t uart_read_data(uint8_t *data, uint16_t size)
{
    return circ_buf_read(&read_buffer, data, size);
}

void uart_rx_dma_fulsh(void)
{
    uint32_t cdc_uart_rx_wptr;
    uint16_t len;
    uint32_t free = circ_buf_count_free(&read_buffer); /* Read DMA rx buffer data to circle buffer */

    if (free > RX_OVRF_MSG_SIZE) {
        cdc_uart_rx_wptr = UARTRX_DMA_BUFFER_SIZE - CDC_RX_DMA_Channel->CNDTR;
        if (cdc_uart_rx_wptr > UARTRX_DMA_BUFFER_SIZE) {
            cdc_uart_rx_wptr = 0;
        }
        if (cdc_uart_rx_wptr == cdc_uart_rx_rptr) {
            if (CDC_RX_DMA->ISR & MSTR_CAT2(DMA_ISR_TCIF, CDC_RX_DMA_CH)) {
                cdc_uart_rx_wptr = UARTRX_DMA_BUFFER_SIZE;
            } else {
                return;
            }
        }

        if( cdc_uart_rx_wptr > cdc_uart_rx_rptr ) {
            len = cdc_uart_rx_wptr - cdc_uart_rx_rptr;
            len = circ_buf_write(&read_buffer, cdc_uart_rx_buf + cdc_uart_rx_rptr, len);
            cdc_uart_rx_rptr = ( cdc_uart_rx_rptr + len ) % UARTRX_DMA_BUFFER_SIZE;
        } else if( cdc_uart_rx_wptr < cdc_uart_rx_rptr ) {
            len = UARTRX_DMA_BUFFER_SIZE - cdc_uart_rx_rptr;
            len = circ_buf_write(&read_buffer, cdc_uart_rx_buf + cdc_uart_rx_rptr, len);
            cdc_uart_rx_rptr = ( cdc_uart_rx_rptr + len ) % UARTRX_DMA_BUFFER_SIZE;
            if( cdc_uart_rx_wptr > cdc_uart_rx_rptr ) {
                len = circ_buf_write(&read_buffer, cdc_uart_rx_buf, cdc_uart_rx_wptr);
                cdc_uart_rx_rptr = ( cdc_uart_rx_rptr + len ) % UARTRX_DMA_BUFFER_SIZE;
            }
        }
    } else { //OverFlow buffer or Drop character
        circ_buf_write(&read_buffer, (uint8_t*)RX_OVRF_MSG, RX_OVRF_MSG_SIZE);
    }
}

void CDC_RX_DMA_IRQn_Handler(void)
{
    if((CDC_RX_DMA->ISR & (MSTR_CAT2(DMA_ISR_HTIF,CDC_RX_DMA_CH) | MSTR_CAT2(DMA_ISR_TCIF,CDC_RX_DMA_CH))) != 0 ) {
        uart_rx_dma_fulsh();
    } 
    /* Clear interrupt Flag */
    CDC_RX_DMA->IFCR = CDC_RX_DMA->ISR;

}

void CDC_TX_DMA_IRQn_Handler(void)
{
    if((CDC_TX_DMA->ISR & (MSTR_CAT2(DMA_ISR_TCIF,CDC_TX_DMA_CH))) != 0 ) {
        uart_tx_dma_fulsh();
    } 
    /* Clear interrupt Flag */
    CDC_TX_DMA->IFCR = CDC_TX_DMA->ISR;
}

void CDC_UART_IRQn_Handler(void) 
{
    if( (CDC_USART->SR & USART_SR_IDLE ) != 0 ) {
        /* Clear IDLE interrupt Flag */
        (void)CDC_USART->DR;
        uart_rx_dma_fulsh();
    }
}

