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

#include "gd32f30x.h"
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
#define CDC_USART_NUM                   0  //USART0

#if (CDC_USART_NUM<=2)
#define CDC_USART                       MSTR_CAT2(USART,CDC_USART_NUM)
#else
#define CDC_USART                       MSTR_CAT2(UART,CDC_USART_NUM)
#endif

#if (CDC_USART_NUM<=2)
// UART Intterupt
#define CDC_UART_IRQn                   MSTR_CAT3(USART,CDC_USART_NUM,_IRQn)
#define CDC_UART_IRQn_Handler           MSTR_CAT3(USART,CDC_USART_NUM,_IRQHandler)
#else
// UART Intterupt
#define CDC_UART_IRQn                   MSTR_CAT3(UART,CDC_USART_NUM,_IRQn)
#define CDC_UART_IRQn_Handler           MSTR_CAT3(UART,CDC_USART_NUM,_IRQHandler)
#endif

#if (CDC_USART_NUM==0)
#define CDC_UART_ENABLE()               RCU_APB2EN |= MSTR_CAT3(RCU_APB2EN_USART,CDC_USART_NUM,EN)
#define CDC_UART_DISABLE()              RCU_APB2EN &= ~MSTR_CAT3(RCU_APB2EN_USART,CDC_USART_NUM,EN)
#elif ( CDC_USART_NUM >= 1 && CDC_USART_NUM <= 2 )
#define CDC_UART_ENABLE()               RCU_APB1EN |= MSTR_CAT3(RCU_APB1EN_USART,CDC_USART_NUM,EN)
#define CDC_UART_DISABLE()              RCU_APB1EN &= ~MSTR_CAT3(RCU_APB1EN_USART,CDC_USART_NUM,EN)
#elif ( CDC_USART_NUM >= 3 && CDC_USART_NUM <= 4 )
#define CDC_UART_ENABLE()               RCU_APB1EN |= MSTR_CAT3(RCU_APB1EN_UART,CDC_UART_NUM,EN)
#define CDC_UART_DISABLE()              RCU_APB1EN &= ~MSTR_CAT3(RCU_APB1EN_UART,CDC_UART_NUM,EN)
#else
#error "Devce only support USART0, USART1, USART2,UART3,UART4.!"
#endif

#if (CDC_USART_NUM==0)

#define CDC_RX_DMA_NUM                  0   //DMA0
#define CDC_RX_DMA_CH                   4   //Channel4
#define CDC_TX_DMA_NUM                  0   //DMA0
#define CDC_TX_DMA_CH                   3   //Channel3

#elif (CDC_USART_NUM==1)

#define CDC_RX_DMA_NUM                  0   //DMA0
#define CDC_RX_DMA_CH                   5   //Channel5
#define CDC_TX_DMA_NUM                  0   //DMA0
#define CDC_TX_DMA_CH                   5   //Channel6

#elif (CDC_USART_NUM==2)

#define CDC_RX_DMA_NUM                  0   //DMA0
#define CDC_RX_DMA_CH                   2   //Channel2
#define CDC_TX_DMA_NUM                  0   //DMA0
#define CDC_TX_DMA_CH                   1   //Channel1

#elif (CDC_USART_NUM==3)

#define CDC_RX_DMA_NUM                  1   //DMA1
#define CDC_RX_DMA_CH                   2   //Channel2
#define CDC_TX_DMA_NUM                  1   //DMA1
#define CDC_TX_DMA_CH                   4   //Channel4

#else

#error "DMA only support USRAT0, USART1, USART2, UART3!"

#endif

//DMA for UART
//DMA for UART_RX
#define CDC_RX_DMA                      MSTR_CAT2(DMA,CDC_RX_DMA_NUM)
//#define CDC_RX_DMA_Channel              MSTR_CAT4(DMA,CDC_RX_DMA_NUM,_Channel,CDC_RX_DMA_CH) //DMAx_Channelx
#define CDC_RX_DMA_FCG_ENABLE()         RCU_AHBEN |= MSTR_CAT3(RCU_AHBEN_DMA,CDC_RX_DMA_NUM,EN)

//DMA for UART_TX
#define CDC_TX_DMA                      MSTR_CAT2(DMA,CDC_TX_DMA_NUM)
//#define CDC_TX_DMA_Channel              MSTR_CAT4(DMA,CDC_TX_DMA_NUM,_Channel,CDC_TX_DMA_CH) //DMAx_Channelx
#define CDC_TX_DMA_FCG_ENABLE()         RCU_AHBEN |= MSTR_CAT3(RCU_AHBEN_DMA,CDC_TX_DMA_NUM,EN)


//DMA Interrupt
#if ( CDC_TX_DMA_NUM < 0 || CDC_TX_DMA_NUM > 1 || CDC_RX_DMA_NUM < 0 || CDC_RX_DMA_NUM > 1 ) 
#error "Devce only support DMA0, DMA1!"
#elif ((CDC_TX_DMA_CH < 0 || CDC_TX_DMA_CH > 6 ) && CDC_TX_DMA_NUM == 0 ) || ((CDC_RX_DMA_CH < 0 || CDC_RX_DMA_CH > 6 ) && CDC_RX_DMA_NUM == 0 )
#error "Devce only support DMA0_Channel0~6!"
#elif ((CDC_TX_DMA_CH < 0 || CDC_TX_DMA_CH > 4 ) && CDC_TX_DMA_NUM == 1 ) || ((CDC_RX_DMA_CH < 0 || CDC_RX_DMA_CH > 4 ) && CDC_RX_DMA_NUM == 1 )
#error "Devce only support DMA1_Channel0~4!"
#else

#if ((CDC_TX_DMA_CH == 3 || CDC_TX_DMA_CH == 4 ) && CDC_TX_DMA_NUM == 1 )

//DMA TX Interrupt
#define CDC_TX_DMA_IRQsn                DMA1_Channel3_Channel4_IRQn
#define CDC_TX_DMA_IRQn_Handler         DMA1_Channel3_4_IRQHandler

#else

//DMA TX Interrupt
#define CDC_TX_DMA_IRQsn                MSTR_CAT5(DMA,CDC_TX_DMA_NUM,_Channel,CDC_TX_DMA_CH,_IRQn)
#define CDC_TX_DMA_IRQn_Handler         MSTR_CAT5(DMA,CDC_TX_DMA_NUM,_Channel,CDC_TX_DMA_CH,_IRQHandler)

#endif

#if ((CDC_TX_DMA_CH == 3 || CDC_TX_DMA_CH == 4 ) && CDC_TX_DMA_NUM == 1 )

//DMA RX Interrupt
#define CDC_RX_DMA_IRQsn                DMA1_Channel3_Channel4_IRQn
#define CDC_RX_DMA_IRQn_Handler         DMA1_Channel3_4_IRQHandler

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
void USART_SetBaudrate(uint32_t USARTx, uint32_t u32Baudrate)
{
    uint32_t uclk=0U, intdiv=0U, fradiv=0U, udiv=0U;
    const uint8_t apb_presc[8] = {0, 0, 0, 0, 1, 2, 3, 4};

    /*-------------------------- USART BRR Configuration ---------------------*/
    if(USARTx == USART0 ) {
        /* USART0 is on APB2, Clocks Max 120MHz */
        uclk = SystemCoreClock >> apb_presc[(RCU_CFG0 & RCU_CFG0_APB2PSC) >> 11];
    } else {
        /* USART1~2, UART3~4 are on APB1, Clocks Max 60MHz */
        uclk = SystemCoreClock >> apb_presc[(RCU_CFG0 & RCU_CFG0_APB1PSC) >> 8];
    }

    /* oversampling by 16, configure the value of USART_BAUD */
    udiv = (uclk + u32Baudrate / 2U) / u32Baudrate;
    intdiv = udiv & 0xFFF0U;
    fradiv = udiv & 0x0FU;
    USART_BAUD(USARTx) = ((USART_BAUD_FRADIV | USART_BAUD_INTDIV) & (intdiv | fradiv));
}


int32_t uart_initialize(void)
{
    uint32_t u32CTRL1Value=0, u32CTRL2Value=0;

    if( uart_is_initialzed ) { return 1; }

    clear_buffers();

    /* Configure USART TX pin (PA9, AF2 = USART1_TX), input pull-up */
#if (CDC_UART_TX_PIN_Bits >= 8)
    GPIO_CTL1(CDC_UART_TX_PORT) = (GPIO_CTL1(CDC_UART_TX_PORT) & (~(0xFU<<((CDC_UART_TX_PIN_Bits&0x07) << 2)))) 
                                | (((uint32_t)(0x08|0x03))<<((CDC_UART_TX_PIN_Bits&0x07) << 2));
#else
    GPIO_CTL0(CDC_UART_TX_PORT) = (GPIO_CTL0(CDC_UART_TX_PORT) & (~(0xFU<<((CDC_UART_TX_PIN_Bits&0x07) << 2)))) 
                                | (((uint32_t)(0x08|0x03)) << ((CDC_UART_TX_PIN_Bits&0x07) << 2));
#endif
    /* Configure USART RX pin (PA10, AF2 = USART1_RX),  */
    GPIO_BOP(CDC_UART_RX_PORT) = CDC_UART_RX_PIN;
#if (CDC_UART_RX_PIN_Bits >= 8)
    GPIO_CTL1(CDC_UART_RX_PORT) = (GPIO_CTL1(CDC_UART_RX_PORT) & (~(0xFU<<((CDC_UART_RX_PIN_Bits&0x07) << 2)))) 
                                | (((uint32_t)(0x08|0x00))<<((CDC_UART_RX_PIN_Bits&0x07) << 2));
#else
    GPIO_CTL0(CDC_UART_RX_PORT) = (GPIO_CTL0(CDC_UART_RX_PORT) & (~(0xFU<<((CDC_UART_RX_PIN_Bits&0x07) << 2)))) 
                                | (((uint32_t)(0x08|0x00)) << ((CDC_UART_RX_PIN_Bits&0x07) << 2));
#endif

    /* Enable peripheral clock */
    CDC_UART_ENABLE();

    /* Initialize UART */
    // Odd, Even, None Parity
    if(configuration.Parity == UART_PARITY_ODD) {
        u32CTRL1Value |= USART_CTL0_PM | USART_CTL0_PCEN;
    } else if(configuration.Parity == UART_PARITY_EVEN) {
        u32CTRL1Value |= USART_CTL0_PCEN;
        u32CTRL1Value &= ~USART_CTL0_PM;
    } else { //UART_PARITY_NONE
        u32CTRL1Value &= ~(USART_CTL0_PM | USART_CTL0_PCEN);
    }

    //Only 8 bit support
    u32CTRL1Value &= ~USART_CTL0_WL;

    // stop bits
    u32CTRL2Value &= ~USART_CTL1_STB;
    if(configuration.StopBits == UART_STOP_BITS_2) {
        u32CTRL2Value |= USART_STB_2BIT;  //Stop_2bit
    } else if(configuration.StopBits == UART_STOP_BITS_1_5) {
        u32CTRL2Value |= USART_STB_1_5BIT;  //Stop_1.5bit        
    } else {
        u32CTRL2Value |= USART_STB_1BIT; //Stop_1bis
    }

    /* Set control register CTRL1 */
    USART_CTL0(CDC_USART) = u32CTRL1Value;
    /* Set control register CTRL2 */
    USART_CTL1(CDC_USART) = u32CTRL2Value;
    /* Set control register CTRL3 */
    USART_CTL2(CDC_USART) = 0; //Not hardware flowcontrol

    /* Set baudrate */
    USART_SetBaudrate(CDC_USART, configuration.Baudrate);

    /* USART_TX DMA FCG enable */
    CDC_TX_DMA_FCG_ENABLE();
    /* USART_TX_DMA, Initialize DMA config structure. Fill each pstcDmaInit with default value */
    /* Source and Dest Address*/
    DMA_CHCTL(CDC_TX_DMA, CDC_TX_DMA_CH) = 0;
    DMA_CHMADDR(CDC_TX_DMA, CDC_TX_DMA_CH) = (uint32_t)cdc_uart_tx_buf;
    DMA_CHPADDR(CDC_TX_DMA, CDC_TX_DMA_CH) = (uint32_t)(&USART_DATA(CDC_USART));
    /* BlockSize and TransCount */
    DMA_CHCNT(CDC_TX_DMA, CDC_TX_DMA_CH) = 0;
    /* DMA_Channel Interrupt Disable, 8Bits , Soucre Address inc, Dst Address fixed */
    DMA_CHCTL(CDC_TX_DMA, CDC_TX_DMA_CH) = DMA_CHXCTL_MNAGA | DMA_CHXCTL_DIR | DMA_CHXCTL_FTFIE;

    /* USART_RX DMA FCG enable */
    CDC_RX_DMA_FCG_ENABLE();
    /* USART_RX_DMA, Initialize DMA config structure. Fill each pstcDmaInit with default value */
    /* Source and Dest Address*/
    DMA_CHCTL(CDC_RX_DMA, CDC_RX_DMA_CH) = 0;
    DMA_CHMADDR(CDC_RX_DMA, CDC_RX_DMA_CH) = (uint32_t)cdc_uart_rx_buf;
    DMA_CHPADDR(CDC_RX_DMA, CDC_RX_DMA_CH) = (uint32_t)(&USART_DATA(CDC_USART));
    /* BlockSize and TransCount */
    DMA_CHCNT(CDC_RX_DMA, CDC_RX_DMA_CH) = UARTRX_DMA_BUFFER_SIZE;
    /* DMA_Channel Interrupt Enable, 8Bits , Soucre Address fixed, Dst Address inc , Destination Repeat */
    DMA_CHCTL(CDC_RX_DMA, CDC_RX_DMA_CH) = DMA_CHXCTL_MNAGA | DMA_CHXCTL_CMEN | DMA_CHXCTL_FTFIE | DMA_CHXCTL_HTFIE;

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
    USART_CTL0(CDC_USART) |= USART_CTL0_IDLEIE;
#endif

    /* Global setting, ENABLE DMA_Channel (preserve MINC/CIRC/IRQ config) */
    DMA_CHCTL(CDC_RX_DMA, CDC_RX_DMA_CH) |= DMA_CHXCTL_CHEN;

    /* Enable UART DMA TX/RX function */
    USART_CTL2(CDC_USART) |= USART_CTL2_DENR | USART_CTL2_DENT;
    /* Enable UART TX/RX function */
    USART_CTL0(CDC_USART) |= USART_CTL0_REN | USART_CTL0_TEN | USART_CTL0_UEN;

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
    u32CTRL1Value = USART_CTL0(CDC_USART);
    // Read USART CTRL2 register
    u32CTRL2Value = USART_CTL1(CDC_USART);

    // parity
    configuration.Parity = config->Parity;
    if(config->Parity == UART_PARITY_ODD) {
        u32CTRL1Value |= USART_CTL0_PM | USART_CTL0_PCEN;
    } else if(config->Parity == UART_PARITY_EVEN) {
        u32CTRL1Value |= USART_CTL0_PCEN;
        u32CTRL1Value &= ~USART_CTL0_PM;
    } else { //UART_PARITY_NONE
        u32CTRL1Value &= ~(USART_CTL0_PM | USART_CTL0_PCEN);
    }

    //Only 8 bit support
    configuration.DataBits = UART_DATA_BITS_8;

    // stop bits
    u32CTRL2Value &= ~USART_CTL1_STB;
    if(configuration.StopBits == UART_STOP_BITS_2) {
        u32CTRL2Value |= USART_STB_2BIT;  //Stop_2bit
    } else if(configuration.StopBits == UART_STOP_BITS_1_5) {
        u32CTRL2Value |= USART_STB_1_5BIT;  //Stop_1.5bit        
    } else {
        u32CTRL2Value |= USART_STB_1BIT; //Stop_1bis
    }

    configuration.FlowControl = UART_FLOW_CONTROL_NONE;
    
    // Disable uart and Tx/Rx functions
    USART_CTL0(CDC_USART) &= ~(USART_CTL0_REN | USART_CTL0_TEN);

    clear_buffers();

    /* Reset RX DMA to the start of its circular buffer */
    DMA_CHCTL(CDC_RX_DMA, CDC_RX_DMA_CH) &= ~DMA_CHXCTL_CHEN;
    DMA_CHCNT(CDC_RX_DMA, CDC_RX_DMA_CH) = UARTRX_DMA_BUFFER_SIZE;
    DMA_INTC(CDC_RX_DMA) = DMA_INTF(CDC_RX_DMA);
    DMA_CHCTL(CDC_RX_DMA, CDC_RX_DMA_CH) |= DMA_CHXCTL_CHEN;

    /* Set baudrate */
    configuration.Baudrate = config->Baudrate;
    USART_SetBaudrate(CDC_USART, configuration.Baudrate);  

    USART_CTL0(CDC_USART) = u32CTRL1Value;
    USART_CTL1(CDC_USART) = u32CTRL2Value;

    // Enable uart Tx/Rx functions
    USART_CTL0(CDC_USART) |= USART_CTL0_REN | USART_CTL0_TEN | USART_CTL0_UEN;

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
    if( DMA_CHCNT(CDC_TX_DMA, CDC_TX_DMA_CH) == 0 && cdc_uart_tx_wptr > 0 ) { //Channel IDLE
        /* DMA channel function Disable for DMA config */
        DMA_CHCTL(CDC_TX_DMA, CDC_TX_DMA_CH) &= ~DMA_CHXCTL_CHEN;
        /* DMA Destnation Address */
        //DMA_CHPADDR(CDC_TX_DMA_CH) = (uint32_t)(&USART_DATA(CDC_USART));
        /* DMA Source Address */
        DMA_CHMADDR(CDC_TX_DMA, CDC_TX_DMA_CH) = (uint32_t)cdc_uart_tx_buf;
        /* BlockSize and TransCount */
        DMA_CHCNT(CDC_TX_DMA, CDC_TX_DMA_CH) = cdc_uart_tx_wptr;
        cdc_uart_tx_wptr = 0;
        /* DMA channel function Enbale */
        DMA_CHCTL(CDC_TX_DMA, CDC_TX_DMA_CH) |= DMA_CHXCTL_CHEN;
        /* Triger DMA TX */
        //USART_CTL0(CDC_USART) &= ~USART_CTL0_TEN;
        //USART_CTL0(CDC_USART) |= USART_CTL0_TEN;
        //USART_CTL2(CDC_USART) |= USART_CTL2_DENT;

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
        cdc_uart_rx_wptr = UARTRX_DMA_BUFFER_SIZE - DMA_CHCNT(CDC_RX_DMA, CDC_RX_DMA_CH);
        if (cdc_uart_rx_wptr > UARTRX_DMA_BUFFER_SIZE) {
            cdc_uart_rx_wptr = 0;
        }
        if (cdc_uart_rx_wptr == cdc_uart_rx_rptr) {
            if (DMA_INTF(CDC_RX_DMA) & DMA_FLAG_ADD(DMA_INTC_FTFIFC,CDC_RX_DMA_CH)) {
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
    if((DMA_INTF(CDC_RX_DMA) & (DMA_FLAG_ADD(DMA_INTC_FTFIFC,CDC_RX_DMA_CH) | DMA_FLAG_ADD(DMA_INTC_HTFIFC,CDC_RX_DMA_CH))) != 0 ) {
        uart_rx_dma_fulsh();
    } 
    /* Clear interrupt Flag */
    DMA_INTC(CDC_RX_DMA) = DMA_INTF(CDC_RX_DMA);

}

void CDC_TX_DMA_IRQn_Handler(void)
{
    if((DMA_INTF(CDC_TX_DMA) & DMA_FLAG_ADD(DMA_INTC_FTFIFC,CDC_TX_DMA_CH)) != 0 ) {
        uart_tx_dma_fulsh();
    } 
    /* Clear interrupt Flag */
    DMA_INTC(CDC_TX_DMA) = DMA_INTF(CDC_TX_DMA);
}

void CDC_UART_IRQn_Handler(void) 
{
    if( (USART_STAT0(CDC_USART) & USART_STAT0_IDLEF ) != 0 ) {
        /* Clear IDLE interrupt Flag */
        (void)USART_DATA(CDC_USART);
        uart_rx_dma_fulsh();
    }
}

