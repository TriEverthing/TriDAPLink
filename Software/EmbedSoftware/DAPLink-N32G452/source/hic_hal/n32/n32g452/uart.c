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

#include "n32g45x.h"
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

// For usart: PA9/PA10 are USART1_TX/RX (AF2)
#define CDC_USART_NUM                   1  //USART1
#define CDC_USART                       MSTR_CAT2(USART,CDC_USART_NUM)
// UART Intterupt
#define CDC_UART_IRQn                   MSTR_CAT3(USART,CDC_USART_NUM,_IRQn)
#define CDC_UART_IRQn_Handler           MSTR_CAT3(USART,CDC_USART_NUM,_IRQHandler)


#if (CDC_USART_NUM==1) || (CDC_USART_NUM==6) || (CDC_USART_NUM==7)
#define CDC_UART_ENABLE()               do { \
                                            __IO uint32_t tmpreg; \
                                            RCC->APB2PCLKEN |= MSTR_CAT3(RCC_APB2PCLKEN_USART,CDC_USART_NUM,EN);\
                                            /* Delay after an RCC peripheral clock enabling */\
                                            tmpreg = RCC->APB2PCLKEN & MSTR_CAT3(RCC_APB2PCLKEN_USART,CDC_USART_NUM,EN);\
                                            (void)(tmpreg); \
                                        } while(0U)
#define CDC_UART_DISABLE()              RCC->APB2PCLKEN &= ~MSTR_CAT3(RCC_APB2PCLKEN_USART,CDC_USART_NUM,EN)
#elif ( CDC_USART_NUM >= 2 && CDC_USART_NUM <= 5 && CDC_USART_NUM != 4)
#define CDC_UART_ENABLE()               do { \
                                            __IO uint32_t tmpreg; \
                                            RCC->APB1PCLKEN |= MSTR_CAT3(RCC_APB1PCLKEN_USART,CDC_USART_NUM,EN);\
                                            /* Delay after an RCC peripheral clock enabling */\
                                            tmpreg = RCC->APB1PCLKEN & MSTR_CAT3(RCC_APB1PCLKEN_USART,CDC_USART_NUM,EN);\
                                            (void)(tmpreg); \
                                        } while(0U)
#define CDC_UART_DISABLE()              RCC->APB2PCLKEN &= ~MSTR_CAT3(RCC_APB1PCLKEN_USART,CDC_USART_NUM,EN)
#else
#error "Devce only support USART1, USART2, USART3, USART3, USART5!"
#endif

#if (CDC_USART_NUM==1)

#define CDC_UARTRX_DMA_MAP              23  //USART1_RD
#define CDC_UARTTX_DMA_MAP              16  //USART1_WR
#define CDC_RX_DMA_NUM                  1   //DMA1
#define CDC_RX_DMA_CH                   5   //Channel5
#define CDC_TX_DMA_NUM                  1   //DMA1
#define CDC_TX_DMA_CH                   4   //Channel4

#elif (CDC_USART_NUM==2)

#define CDC_UARTRX_DMA_MAP              29  //USART2_RD
#define CDC_UARTTX_DMA_MAP              34  //USART2_WR
#define CDC_RX_DMA_NUM                  1   //DMA1
#define CDC_RX_DMA_CH                   6   //Channel6
#define CDC_TX_DMA_NUM                  1   //DMA1
#define CDC_TX_DMA_CH                   7   //Channel7

#elif (CDC_USART_NUM==3)

#define CDC_UARTRX_DMA_MAP              11  //USART3_RD
#define CDC_UARTTX_DMA_MAP              5   //USART3_WR
#define CDC_RX_DMA_NUM                  1   //DMA1
#define CDC_RX_DMA_CH                   3   //Channel3
#define CDC_TX_DMA_NUM                  1   //DMA1
#define CDC_TX_DMA_CH                   2   //Channel2

#elif (CDC_USART_NUM==5)

#define CDC_UARTRX_DMA_MAP              40  //USART3_RD
#define CDC_UARTTX_DMA_MAP              1   //USART3_WR
#define CDC_RX_DMA_NUM                  1   //DMA1
#define CDC_RX_DMA_CH                   8   //Channel8
#define CDC_TX_DMA_NUM                  1   //DMA1
#define CDC_TX_DMA_CH                   1   //Channel1

#endif

//DMA for UART
//DMA for UART_RX
#define CDC_RX_DMA                      MSTR_CAT2(DMA,CDC_RX_DMA_NUM)
#define CDC_RX_DMA_Channel              MSTR_CAT4(DMA,CDC_RX_DMA_NUM,_CH,CDC_RX_DMA_CH) //DMAx_Channelx
#define CDC_RX_DMA_FCG_ENABLE()         do { \
                                            __IO uint32_t tmpreg; \
                                            RCC->AHBPCLKEN |= MSTR_CAT3(RCC_AHBPCLKEN_DMA,CDC_RX_DMA_NUM,EN);\
                                            /* Delay after an RCC peripheral clock enabling */\
                                            tmpreg = RCC->AHBPCLKEN & MSTR_CAT3(RCC_AHBPCLKEN_DMA,CDC_RX_DMA_NUM,EN);\
                                            (void)(tmpreg); \
                                        } while(0U)

//DMA for UART_TX
#define CDC_TX_DMA                      MSTR_CAT2(DMA,CDC_TX_DMA_NUM)
#define CDC_TX_DMA_Channel              MSTR_CAT4(DMA,CDC_TX_DMA_NUM,_CH,CDC_TX_DMA_CH) //DMAx_Channelx
#define CDC_TX_DMA_FCG_ENABLE()         do { \
                                            __IO uint32_t tmpreg; \
                                            RCC->AHBPCLKEN |= MSTR_CAT3(RCC_AHBPCLKEN_DMA,CDC_TX_DMA_NUM,EN);\
                                            /* Delay after an RCC peripheral clock enabling */\
                                            tmpreg = RCC->AHBPCLKEN & MSTR_CAT3(RCC_AHBPCLKEN_DMA,CDC_TX_DMA_NUM,EN);\
                                            (void)(tmpreg); \
                                        } while(0U)

//DMA Interrupt
#if ( CDC_TX_DMA_NUM < 1 || CDC_TX_DMA_NUM > 2 || CDC_RX_DMA_NUM < 1 || CDC_RX_DMA_NUM > 2 ) 
#error "Devce only support DMA1, DMA2!"
#elif ((CDC_TX_DMA_CH < 1 || CDC_TX_DMA_CH > 8 ) && CDC_TX_DMA_NUM == 1 ) || ((CDC_RX_DMA_CH < 1 || CDC_RX_DMA_CH > 8 ) && CDC_RX_DMA_NUM == 1 )
#error "Devce only support DMA1_Channel1~8!"
#else
//DMA TX Interrupt
#define CDC_TX_DMA_IRQsn                MSTR_CAT5(DMA,CDC_TX_DMA_NUM,_Channel,CDC_TX_DMA_CH,_IRQn)
#define CDC_TX_DMA_IRQn_Handler         MSTR_CAT5(DMA,CDC_TX_DMA_NUM,_Channel,CDC_TX_DMA_CH,_IRQHandler)
//DMA RX Interrupt
#define CDC_RX_DMA_IRQsn                MSTR_CAT5(DMA,CDC_RX_DMA_NUM,_Channel,CDC_RX_DMA_CH,_IRQn)
#define CDC_RX_DMA_IRQn_Handler         MSTR_CAT5(DMA,CDC_RX_DMA_NUM,_Channel,CDC_RX_DMA_CH,_IRQHandler)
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
void USART_SetBaudrate(USART_Module *USARTx, uint32_t u32Baudrate)
{
    uint32_t tmpregister = 0x00, apbclock = 0x00;
    uint32_t integerdivider    = 0x00;
    uint32_t fractionaldivider = 0x00;

    /*-------------------------- USART BRR Configuration ---------------------*/
    if(USARTx == USART1 || USARTx == UART6 || USARTx == UART7) {
        /* USART1 is on APB2, Clocks Max 72MHz */
        apbclock = SystemCoreClock >> APBPrescTable[(RCC->CFG & RCC_CFG_APB2PRES) >> 11];
    } else {
        /* USART2..5 are on APB1, Clocks Max 36MHz */
        apbclock = SystemCoreClock >> APBPrescTable[(RCC->CFG & RCC_CFG_APB1PRES) >> 8];
    }

    /* Determine the integer part */
    integerdivider = ((25 * apbclock) / (4*u32Baudrate));
    tmpregister = (integerdivider / 100) << 4;

    /* Determine the fractional part */
    fractionaldivider = (((((integerdivider - (100 * (tmpregister >> 4))) * 16) + 50) / 100));

    /*Determine whether the fractional part needs to carried*/
    if((fractionaldivider >> 4) == 1){
        tmpregister = ((integerdivider / 100) + 1) << 4;
    }
    
    /* Implement the fractional part in the register */
    tmpregister |= fractionaldivider & ((uint8_t)0x0F);

    /* Write to USART PBC */
    USARTx->BRCF = (uint16_t)tmpregister;
}


int32_t uart_initialize(void)
{
    uint32_t u32CTRL1Value=0, u32CTRL2Value=0;

    if( uart_is_initialzed ) { return 1; }

    clear_buffers();

    /* Configure USART TX pin (PA9, AF2 = USART1_TX), input pull-up */
#if (CDC_UART_TX_PIN_Bits >= 8)
    CDC_UART_TX_PORT->PH_CFG = (CDC_UART_TX_PORT->PH_CFG & (~(0xFU<<((CDC_UART_TX_PIN_Bits&0x07) << 2)))) 
                                | (((uint32_t)(0x08|0x03))<<((CDC_UART_TX_PIN_Bits&0x07) << 2));
#else
    CDC_UART_TX_PORT->PL_CFG = (CDC_UART_TX_PORT->PL_CFG & (~(0xFU<<((CDC_UART_TX_PIN_Bits&0x07) << 2)))) 
                                | (((uint32_t)(0x08|0x03)) << ((CDC_UART_TX_PIN_Bits&0x07) << 2));
#endif
    /* Configure USART RX pin (PA10, AF2 = USART1_RX),  */
    CDC_UART_RX_PORT->PBSC = CDC_UART_RX_PIN;
#if (CDC_UART_RX_PIN_Bits >= 8)
    CDC_UART_RX_PORT->PH_CFG = (CDC_UART_RX_PORT->PH_CFG & (~(0xFU<<((CDC_UART_RX_PIN_Bits&0x07) << 2)))) 
                                | (((uint32_t)(0x08|0x00))<<((CDC_UART_RX_PIN_Bits&0x07) << 2));
#else
    CDC_UART_RX_PORT->PL_CFG = (CDC_UART_RX_PORT->PL_CFG & (~(0xFU<<((CDC_UART_RX_PIN_Bits&0x07) << 2)))) 
                                | (((uint32_t)(0x08|0x00)) << ((CDC_UART_RX_PIN_Bits&0x07) << 2));
#endif

    /* Enable peripheral clock */
    CDC_UART_ENABLE();

    /* Initialize UART */
    // Odd, Even, None Parity
    if(configuration.Parity == UART_PARITY_ODD) {
        u32CTRL1Value |= USART_CTRL1_PSEL | USART_CTRL1_PCEN;
    } else if(configuration.Parity == UART_PARITY_EVEN) {
        u32CTRL1Value |= USART_CTRL1_PCEN;
        u32CTRL1Value &= ~USART_CTRL1_PSEL;
    } else { //UART_PARITY_NONE
        u32CTRL1Value &= ~(USART_CTRL1_PSEL | USART_CTRL1_PCEN);
    }

    //Only 8 bit support
    u32CTRL1Value &= ~USART_CTRL1_WL;

    // stop bits
    if(configuration.StopBits == UART_STOP_BITS_2) {
        u32CTRL2Value &= ~USART_CTRL2_STPB_0;
        u32CTRL2Value |= USART_CTRL2_STPB_1;  //Stop_2bit
    } else if(configuration.StopBits == UART_STOP_BITS_1_5) {
        u32CTRL2Value |= USART_CTRL2_STPB;  //Stop_1.5bit        
    } else {
        u32CTRL2Value &= ~USART_CTRL2_STPB; //Stop_1bis
    }

    /* Set control register CTRL1 */
    CDC_USART->CTRL1 = u32CTRL1Value;
    /* Set control register CTRL2 */
    CDC_USART->CTRL2 = u32CTRL2Value;
    /* Set control register CTRL3 */
    CDC_USART->CTRL3 = 0; //Not hardware flowcontrol

    /* Set baudrate */
    USART_SetBaudrate(CDC_USART, configuration.Baudrate);

    /* USART_TX DMA FCG enable */
    CDC_TX_DMA_FCG_ENABLE();
    /* DMA2_Channel1 -> USARTx_TX */
    CDC_TX_DMA_Channel->CHSEL = CDC_UARTTX_DMA_MAP;
    /* USART_TX_DMA, Initialize DMA config structure. Fill each pstcDmaInit with default value */
    /* Source and Dest Address*/
    CDC_TX_DMA_Channel->CHCFG = 0;
    CDC_TX_DMA_Channel->MADDR = (uint32_t)cdc_uart_tx_buf;
    CDC_TX_DMA_Channel->PADDR = (uint32_t)(&CDC_USART->DAT);
    /* BlockSize and TransCount */
    CDC_TX_DMA_Channel->TXNUM = 0;
    /* DMA_Channel Interrupt Disable, 8Bits , Soucre Address inc, Dst Address fixed */
    CDC_TX_DMA_Channel->CHCFG = DMA_CHCFG1_MINC | DMA_CHCFG1_DIR | DMA_CHCFG1_TXCIE;

    /* USART_RX DMA FCG enable */
    CDC_RX_DMA_FCG_ENABLE();
    /* DMA2_Channel1 -> USARTx_RX */
    CDC_TX_DMA_Channel->CHSEL = CDC_UARTRX_DMA_MAP;
    /* USART_RX_DMA, Initialize DMA config structure. Fill each pstcDmaInit with default value */
    /* Source and Dest Address*/
    CDC_RX_DMA_Channel->CHCFG = 0;
    CDC_RX_DMA_Channel->MADDR = (uint32_t)cdc_uart_rx_buf;
    CDC_RX_DMA_Channel->PADDR = (uint32_t)(&CDC_USART->DAT);
    /* BlockSize and TransCount */
    CDC_RX_DMA_Channel->TXNUM = UARTRX_DMA_BUFFER_SIZE;
    /* DMA_Channel Interrupt Enable, 8Bits , Soucre Address fixed, Dst Address inc , Destination Repeat */
    CDC_RX_DMA_Channel->CHCFG = DMA_CHCFG1_MINC | DMA_CHCFG1_CIRC | DMA_CHCFG1_TXCIE | DMA_CHCFG1_HTXIE;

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
    CDC_USART->CTRL1 |= USART_CTRL1_IDLEIEN;
#endif

    /* Global setting, ENABLE DMA_Channel (preserve MINC/CIRC/IRQ config) */
    CDC_RX_DMA_Channel->CHCFG |= DMA_CHCFG1_CHEN;

    /* Enable UART DMA TX/RX function */
    CDC_USART->CTRL3 |= USART_CTRL3_DMARXEN | USART_CTRL3_DMATXEN;
    /* Enable UART TX/RX function */
    CDC_USART->CTRL1 |= USART_CTRL1_RXEN | USART_CTRL1_TXEN | USART_CTRL1_UEN;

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
    uint32_t u32CTRL1Value, u32CTRL2Value;

    // Read USART CTRL1 register
    u32CTRL1Value = CDC_USART->CTRL1;
    // Read USART CTRL2 register
    u32CTRL2Value = CDC_USART->CTRL2;

    // parity
    configuration.Parity = config->Parity;
    if(config->Parity == UART_PARITY_ODD) {
        u32CTRL1Value |= USART_CTRL1_PSEL | USART_CTRL1_PCEN;
    } else if(config->Parity == UART_PARITY_EVEN) {
        u32CTRL1Value |= USART_CTRL1_PCEN;
        u32CTRL1Value &= ~USART_CTRL1_PSEL;
    } else { //UART_PARITY_NONE
        u32CTRL1Value &= ~(USART_CTRL1_PSEL | USART_CTRL1_PCEN);
    }

    //Only 8 bit support
    configuration.DataBits = UART_DATA_BITS_8;

    // stop bits
    if(config->StopBits == UART_STOP_BITS_2) {
        u32CTRL2Value &= ~USART_CTRL2_STPB_0;
        u32CTRL2Value |= USART_CTRL2_STPB_1;  //Stop_2bit
    } else if(config->StopBits == UART_STOP_BITS_1_5) {
        u32CTRL2Value |= USART_CTRL2_STPB;  //Stop_1.5bit        
    } else {
        u32CTRL2Value &= ~USART_CTRL2_STPB; //Stop_1bis
    }

    configuration.FlowControl = UART_FLOW_CONTROL_NONE;
    
    // Disable uart and Tx/Rx functions
    CDC_USART->CTRL1 &= ~(USART_CTRL1_RXEN | USART_CTRL1_TXEN);

    clear_buffers();

    /* Reset RX DMA to the start of its circular buffer */
    CDC_RX_DMA_Channel->CHCFG &= ~DMA_CHCFG1_CHEN;
    CDC_RX_DMA_Channel->TXNUM = UARTRX_DMA_BUFFER_SIZE;
    CDC_RX_DMA->INTCLR = CDC_RX_DMA->INTSTS;
    CDC_RX_DMA_Channel->CHCFG |= DMA_CHCFG1_CHEN;

    /* Set baudrate */
    configuration.Baudrate = config->Baudrate;
    USART_SetBaudrate(CDC_USART, configuration.Baudrate);  

    CDC_USART->CTRL1 = u32CTRL1Value;
    CDC_USART->CTRL2 = u32CTRL2Value;

    // Enable uart Tx/Rx functions
    CDC_USART->CTRL1 |= USART_CTRL1_RXEN | USART_CTRL1_TXEN | USART_CTRL1_UEN;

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
    if( CDC_TX_DMA_Channel->TXNUM == 0 && cdc_uart_tx_wptr > 0 ) { //Channel IDLE
        /* DMA channel function Disable for DMA config */
        CDC_TX_DMA_Channel->CHCFG &= ~DMA_CHCFG1_CHEN;
        /* DMA Destnation Address */
        //CDC_TX_DMA_Channel->PADDR = (uint32_t)(&CDC_USART->DAT);
        /* DMA Source Address */
        CDC_TX_DMA_Channel->MADDR = (uint32_t)cdc_uart_tx_buf;
        /* BlockSize and TransCount */
        CDC_TX_DMA_Channel->TXNUM = cdc_uart_tx_wptr;
        cdc_uart_tx_wptr = 0;
        /* DMA channel function Enbale */
        CDC_TX_DMA_Channel->CHCFG |= DMA_CHCFG1_CHEN;
        /* Triger DMA TX */
        //CDC_USART->CTRL1 &= ~USART_CTRL1_TXEN;
        //CDC_USART->CTRL1 |= USART_CTRL1_TXEN;
        //CDC_USART->CTRL3 |= USART_CTRL3_DMATXEN;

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
        cdc_uart_rx_wptr = UARTRX_DMA_BUFFER_SIZE - CDC_RX_DMA_Channel->TXNUM;
        if (cdc_uart_rx_wptr > UARTRX_DMA_BUFFER_SIZE) {
            cdc_uart_rx_wptr = 0;
        }
        if (cdc_uart_rx_wptr == cdc_uart_rx_rptr) {
            if (CDC_RX_DMA->INTSTS & MSTR_CAT2(DMA_INTSTS_TXCF, CDC_RX_DMA_CH)) {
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
    if((CDC_RX_DMA->INTSTS & (MSTR_CAT2(DMA_INTSTS_HTXF,CDC_RX_DMA_CH) | MSTR_CAT2(DMA_INTSTS_TXCF,CDC_RX_DMA_CH))) != 0 ) {
        uart_rx_dma_fulsh();
    } 
    /* Clear interrupt Flag */
    CDC_RX_DMA->INTCLR = CDC_RX_DMA->INTSTS;

}

void CDC_TX_DMA_IRQn_Handler(void)
{
    if((CDC_TX_DMA->INTSTS & (MSTR_CAT2(DMA_INTSTS_TXCF,CDC_TX_DMA_CH))) != 0 ) {
        uart_tx_dma_fulsh();
    } 
    /* Clear interrupt Flag */
    CDC_TX_DMA->INTCLR = CDC_TX_DMA->INTSTS;
}

void CDC_UART_IRQn_Handler(void) 
{
    if( (CDC_USART->STS & USART_STS_IDLEF ) != 0 ) {
        /* Clear IDLE interrupt Flag */
        (void)CDC_USART->DAT;
        uart_rx_dma_fulsh();
    }
}

