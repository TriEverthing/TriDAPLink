/*
 * Copyright (c) 2004-2016 ARM Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*----------------------------------------------------------------------------
*      RL-ARM - USB
*----------------------------------------------------------------------------
*      Name:    usbd_STM32F103.c
*      Purpose: Hardware Layer module for ST STM32F103
*      Rev.:    V4.70
*---------------------------------------------------------------------------*/

/* Double Buffering is not supported                                         */

#include <rl_usb.h>
#include "py32f4xx.h"
#include "usbreg.h"
#include "IO_Config.h"
#include "cortex_m.h"
#include "string.h"

#include "usb_lib.h"

#define __NO_USB_LIB_C
#include "usb_config.c"


#define DAP_RCC_USB_CLK_ENABLE()    do { \
                                        __IO uint32_t tmpreg; \
                                        SET_BIT(RCC->APB1ENR, RCC_APB1ENR_USBEN);\
                                        /* Delay after an RCC peripheral clock enabling */\
                                        tmpreg = READ_BIT(RCC->APB1ENR, RCC_APB1ENR_USBEN);\
                                        (void)(tmpreg); \
                                      } while(0U)

#define DAP_RCC_USB_CLK_DISABLE()   CLEAR_BIT(RCC->APB1ENR, RCC_APB1ENR_USBEN)

#define USBFS_IRQn                  USB_IRQn
#define USBFS_IRQn_Handler          USB_IRQHandler
#define USBFS_DMAEN                 0


typedef enum {
    USB_EP0_STATE_SETUP = 0x0,      /**< SETUP DATA */
    USB_EP0_STATE_IN_DATA = 0x1,    /**< IN DATA */
    USB_EP0_STATE_OUT_DATA = 0x3,   /**< OUT DATA */
    USB_EP0_STATE_IN_STATUS = 0x4,  /**< IN status */
    USB_EP0_STATE_OUT_STATUS = 0x5, /**< OUT status */
    USB_EP0_STATE_STALL = 0x6,      /**< STALL status */
} ep0_state_t;

// Puya FIFO total sizes is 512B, Endopint's size is fixed: EP0=64B, EP1..7=64B, shared between IN and OUT.
static volatile uint8_t usb_ep0_state = USB_EP0_STATE_SETUP;

/* Software copies of the configured non-control endpoint packet sizes.
 * The MAX_PKT_IN register is not reliable to read back on this controller,
 * so USBD_WriteEP() must use the value programmed by USBD_ConfigEP(). */
static U16 usb_ep_in_mps[8] = {64, 64, 64, 64, 64, 64, 64, 64};
static U16 usb_ep_out_mps[8] = {64, 64, 64, 64, 64, 64, 64, 64};


void usb_ep0_isr(void);


static void pyusb_write_packet(uint8_t ep_idx, uint8_t *buffer, uint16_t len)
{
    uint8_t  *nAddr;
    uint8_t  *tmp = (uint8_t *)buffer;
    uint16_t count = len;

    nAddr = &((uint8_t *)&USB->FIFO_EP0)[ep_idx<<2];

    if(count)
    {
        while (count)
        {
            *nAddr = *tmp++;
            count--;
        }
    }
}

static void pyusb_read_packet(uint8_t ep_idx, uint8_t *buffer, uint16_t len)
{
    uint8_t *tmp = (uint8_t *)buffer;
    uint8_t *nAddr;
    uint16_t count = len;

    nAddr = &((uint8_t *)&USB->FIFO_EP0)[ep_idx<<2];

    if(count)
    {
        while (count)
        {
            *tmp++ = *nAddr;
            count--;
        }
    }
}

/*
 *  USB Device Initialize Function
 *   Called by the User to initialize USB
 *    Return Value:    None
 */

void USBD_Init(void)
{
    /* Enable USBFS peripheral Function Clocks */
    DAP_RCC_GPIOA_CLK_ENABLE();
    DAP_RCC_USB_CLK_ENABLE();

    /* 2.Enable and config USBFS Interrupts vector */
    /* Clear USBFS_IRQn Pending */
    NVIC_ClearPendingIRQ(USBFS_IRQn);
    /* Set USBFS_IRQn priority, Group Priority[3:0], SubPriority None */
    NVIC_SetPriority(USBFS_IRQn, 2U);
    /* Enable USBFS_IRQn */
    NVIC_EnableIRQ(USBFS_IRQn);

    /* Soft disconnect */
    USB->POWER |= 0x40;

    USB->INDEX = 0;
    USB->ADDR = 0;

    //Enable the interrupt setting when in device mode.
    USB->INTREL = USB_INTR_RESET | USB_INTR_SUSPEND | USB_INTR_RESUME | USB_INTR_SOF;
    USB->INT_IN1E = USB_INTR_EP0;
    USB->INT_OUT1E = 0;
}

/*
 *  USB Device Connect Function
 *   Called by the User to Connect/Disconnect USB Device
 *    Parameters:      con:   1->Connect/0->Disconnect
 *    Return Value:    None
 */

void USBD_Connect(BOOL con)
{
    if (con) {
        /* Soft connect */
        USB->POWER &= 0xBF;
        GPIOA->PUPDR = (GPIOA->PUPDR & (~(0x03U<< ( 12 << 1 )))) | (GPIO_PUPDR_PUPD0_0 << ( 12 << 1 ));
    } else {
        /* Soft disconnect */
        USB->POWER |= 0x40;
        GPIOA->PUPDR = (GPIOA->PUPDR & (~(0x03U<< ( 12 << 1 )))) | (GPIO_PUPDR_PUPD0_1 << ( 12 << 1 ));
    }
}


/*
 *  USB Device Reset Function
 *   Called automatically on USB Device Reset
 *    Return Value:    None
 */

void USBD_Reset(void)
{
    // 1.Enable USB Suspend 
    USB->POWER |= USB_POWER_SUSPENDENB;

    // 1. Reset device address
    USB->INDEX = 0;
    USB->ADDR = 0;

    // 3. Set up interrupt mask for EP0 and disable others's endpoint interrupt
    USB->INTREL = USB_INTR_RESET | USB_INTR_SUSPEND | USB_INTR_RESUME | USB_INTR_SOF;
    USB->INT_IN1E = USB_INTR_EP0;
    USB->INT_OUT1E = 0;
    /* EP0 start receive Setup data */
    USB->EP0_CSR = USB_CSR0_SVDOUTPKTRDY | USB_CSR0_SVDSETUPEND;
    USBD_ZLP = 0;
    usb_ep0_state = USB_EP0_STATE_SETUP;

    // Maximum packet fixed 64Byte for EP0

}

void USBD_WakeUp(void)
{
    /* Not needed  */
}


void USBD_Suspend(void)
{
    /* Not needed  */
}

void USBD_Resume(void)
{
    /* Not needed  */
}


void USBD_ClearEPBuf(U32 EPNum)
{
    /* Not needed  */
}


/*
 *  USB Device Set Address Function
 *    Parameters:      adr:   USB Device Address
 *                     setup: Called in setup stage (!=0), else after status stage
 *    Return Value:    None
 */
void USBD_SetAddress(U32 adr, U32 setup)
{
    if (setup) {
        return;
    }
    USB->ADDR = adr;
}


/*
 *  USB Device Configure Function
 *    Parameters:      cfg:   Device Configure/Deconfigure
 *    Return Value:    None
 */

void USBD_Configure(BOOL cfg)
{
    if (cfg == __FALSE) {
    }
}

/*
 *  USB Device Remote Wakeup Configuration Function
 *    Parameters:      cfg:   Device Enable/Disable
 *    Return Value:    None
 */

void USBD_WakeUpCfg(BOOL cfg)
{
    /* Not needed  */
}

/*
 *  Configure USB Device Endpoint according to Descriptor
 *    Parameters:      pEPD:  Pointer to Device Endpoint Descriptor
 *    Return Value:    None
 */
void USBD_ConfigEP(USB_ENDPOINT_DESCRIPTOR *pEPD)
{
    U8 epidx, ep_type;
    U16 mps;

    epidx = pEPD->bEndpointAddress & 0x0F;
    mps = pEPD->wMaxPacketSize;
    ep_type = pEPD->bmAttributes & USB_ENDPOINT_TYPE_MASK;

    /* Select setting endpoint */
    USB->INDEX = epidx;

    if (mps > 64) {
        mps = 64;
    }

    /* Enable an EP to be active */
    if ( pEPD->bEndpointAddress & USB_ENDPOINT_DIRECTION_MASK ) { //IN Endpoint
        if( ep_type == USB_EP_MODE_ISOC ) {
            /* ISO Intterrupt type, [5]=1->TX, [5]=0->RX. only relevant for SHARED FIFO */
            USB->IN_CSR2 = USB_INCSR2_ISO | USB_INCSR2_MODE;
        } else {
            /* Default Bulk and Interrupt type */
            USB->IN_CSR2 = USB_INCSR2_MODE;
        }
        /* Clear Data toggle and FIFO */
        USB->IN_CSR1 = USB_INCSR_FF | USB_INCSR_CDT;
        /* Set MaxPacket, unit is 8 bytes */
        usb_ep_in_mps[epidx] = mps;
        USB->MAX_PKT_IN = (U8)((mps + 7) >> 3);
    } else { //OUT Endpoint
        if( ep_type == USB_EP_MODE_ISOC ) {
            /* ISO Intterrupt type */
            USB->OUT_CSR2 = USB_OUTCSR2_ISO;
        } else {
            /* Default Bulk and Interrupt type */
            USB->OUT_CSR2 = 0;
        }
        /* Clear Data toggle and FIFO */
        USB->OUT_CSR1 = USB_OUTCSR_FF | USB_OUTCSR_CDT;
        /* Set MaxPacket, unit is 8 bytes */
        usb_ep_out_mps[epidx] = mps;
        USB->MAX_PKT_OUT = (U8)((mps + 7) >> 3);
    }
}


/*
 *  Set Direction for USB Device Control Endpoint
 *    Parameters:      dir:   Out (dir == 0), In (dir <> 0)
 *    Return Value:    None
 */

void USBD_DirCtrlEP(U32 dir)
{
    /* Not needed */
}


/*
 *  Enable USB Device Endpoint
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_EnableEP(U32 EPNum)
{
    U8 epidx;

    epidx = EPNum & 0x0F;
    /* Select setting endpoint */
    USB->INDEX = epidx;

    if ( EPNum & USB_ENDPOINT_DIRECTION_MASK ) { //IN Endpoint, TX_NAK
        //Enbale Endpoint interrupt
        USB->INT_IN1E |= 1 << epidx;
    } else { //OUT Endpoint, RX_VAILD
        /* Enable ep receive interrupt before clear OutPktRdy */
        USB->INT_OUT1E |= 1 << epidx;
    }
}


/*
 *  Disable USB Endpoint
 *    Parameters:      EPNum: Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_DisableEP(U32 EPNum)
{
    U8 epidx;

    epidx = EPNum & 0x0F;
    /* Select setting endpoint */
    USB->INDEX = epidx;

    if ( EPNum & USB_ENDPOINT_DIRECTION_MASK ) { //IN Endpoint, USB_EP_TX_DIS
        //Disbale Endpoint interrupt
        USB->INT_IN1E &= ~(1 << epidx);
    } else { //OUT Endpoint, USB_EP_RX_DIS
        //Disbale Endpoint interrupt
        USB->INT_OUT1E &= ~(1 << epidx);
    }    
}


/*
 *  Reset USB Device Endpoint
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_ResetEP(U32 EPNum)
{
    U8 epidx;
    epidx = EPNum & 0x0F;

    /* Select setting endpoint */
    USB->INDEX = epidx;

    if ( EPNum & USB_ENDPOINT_DIRECTION_MASK ) { //IN Endpoint
        /* Clear Data toggle */
        USB->IN_CSR1 |= USB_INCSR_CDT;
    } else { //OUT Endpoint
        /* Clear Data toggle */
        USB->OUT_CSR1 |= USB_OUTCSR_CDT;
    }
}


/*
 *  Set Stall for USB Device Endpoint
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_SetStallEP(U32 EPNum)
{
    U8 epidx = EPNum&0x0F;

    /* Select setting endpoint */
    USB->INDEX = epidx;

    if (epidx == 0x00)
    {
        usb_ep0_state = USB_EP0_STATE_STALL;
        USB->EP0_CSR |= (USB_CSR0_SENDSTALL | USB_CSR0_SVDOUTPKTRDY);
    } else if (EPNum & USB_ENDPOINT_DIRECTION_MASK) {  /* IN Endpoint  */
        //Set STALL
        USB->IN_CSR1 |= USB_INCSR_SendStall;
    } else {            /* OUT Endpoint */
        //Set STALL
        USB->OUT_CSR1 |= USB_OUTCSR_SendStall;
    }
}


/*
 *  Clear Stall for USB Device Endpoint
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_ClrStallEP(U32 EPNum)
{
    U8 epidx = EPNum&0x0F;

    /* Select setting endpoint */
    USB->INDEX = epidx;

    if (epidx == 0x00) {  /* Endpoint0  */
        USB->EP0_CSR &= ~USB_CSR0_SENTSTALL;
    } else if (EPNum & USB_ENDPOINT_DIRECTION_MASK) {  /* IN Endpoint  */
        /* Clear the stall on an IN endpoint. */
        USB->IN_CSR1 &= ~(USB_INCSR_SendStall | USB_INCSR_SentStall);
        /* Reset the data toggle. */
        USB->IN_CSR1 |= USB_INCSR_CDT;
    } else {            /* OUT Endpoint */
        /* Clear the stall on an OUT endpoint. */
        USB->OUT_CSR1 &= ~(USB_OUTCSR_SendStall | USB_OUTCSR_SentStall);
        /* Reset the data toggle. */
        USB->OUT_CSR1 |= USB_OUTCSR_CDT;
        /* Enable ep receive interrupt before clear OutPktRdy */
        USB->INT_OUT1E |= (1 << epidx);
        /* Clear OutPktRdy to receive data */
        USB->OUT_CSR1 &= ~USB_OUTCSR_OPR;
    }
}



/*
 *  Read USB Device Endpoint Data
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *                     pData: Pointer to Data Buffer
 *    Return Value:    Number of bytes read
 */

U32 USBD_ReadEP(U32 EPNum, U8 *pData, U32 bufsz)
{
    U8 epidx=EPNum&0x0F;
    U16 cnt;

    /* Select setting endpoint */
    USB->INDEX = epidx;

    if (epidx == 0x00) {  /* Endpoint0  */
        cnt = USB->EP0_COUNT;
        cnt = bufsz > cnt ? cnt : bufsz;
        /* Read FIFO */
        pyusb_read_packet(epidx, pData, cnt);
        if( pData == (U8 *)&USBD_SetupPacket ) {
            USBD_ZLP = 0;
            if( USBD_SetupPacket.wLength > 0 ) {
                if (USBD_SetupPacket.bmRequestType.Dir == REQUEST_HOST_TO_DEVICE ) {
                    usb_ep0_state = USB_EP0_STATE_OUT_DATA;
                } else {
                    usb_ep0_state = USB_EP0_STATE_IN_DATA;
                }  
            } else {
                usb_ep0_state = USB_EP0_STATE_IN_STATUS;
            }         
        } else if (usb_ep0_state == USB_EP0_STATE_OUT_STATUS) { //Data stage
            usb_ep0_state = USB_EP0_STATE_SETUP;
        }
        /* Enter data stage, start receive data */
        USB->EP0_CSR |= USB_CSR0_SVDOUTPKTRDY;
    } else {
        cnt = USB->OUT_COUNT;
        cnt = bufsz > cnt ? cnt : bufsz;
        /* Read FIFO */
        pyusb_read_packet(epidx, pData, cnt);
        /* Enable ep receive interrupt before clear OutPktRdy */
        USB->INT_OUT1E |= (1 << epidx);
        /* Clear OutPktRdy to receive data */
        USB->OUT_CSR1 &= ~USB_OUTCSR_OPR;
    }

    return (cnt);
}


/*
 *  Write USB Device Endpoint Data
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *                     pData: Pointer to Data Buffer
 *                     cnt:   Number of bytes to write
 *    Return Value:    Number of bytes written
 */

U32 USBD_WriteEP(U32 EPNum, U8 *pData, U32 cnt)
{
    U8 epidx = EPNum & 0x0F;

    /* Select setting endpoint */
    USB->INDEX = epidx;

    if (epidx == 0x00) {  /* Endpoint0  */

        if( pData == NULL ) { //Statu In
            usb_ep0_state = USB_EP0_STATE_IN_STATUS;
        } else { //Data In
            usb_ep0_state = USB_EP0_STATE_IN_DATA;
        }

        if ((cnt < USBD_MAX_PACKET0) ||
            ((pData != NULL) && (cnt == USBD_MAX_PACKET0) &&
             (USBD_ZLP == 0) && (USBD_EP0Data.Count <= USBD_MAX_PACKET0))) {
            /* Write FIFO */
            pyusb_write_packet(epidx, pData, cnt);
            if( usb_ep0_state == USB_EP0_STATE_IN_DATA ) {
                if (cnt != 0) {
                    USBD_ZLP = 0;
                }
                USB->EP0_CSR = USB_CSR0_INPKTRDY | USB_CSR0_DATAEND;
            } else {
                USBD_ZLP = 0;
                USB->EP0_CSR = USB_CSR0_SVDOUTPKTRDY | USB_CSR0_DATAEND;
            }
        } else {
            cnt = USBD_MAX_PACKET0;
            /* Write FIFO */
            pyusb_write_packet(epidx, pData, cnt);
            /* Set InPktRdy to Write data */
            USB->EP0_CSR = USB_CSR0_INPKTRDY;
        }
    } else {
        U16 ep_mps;
        if((USB->IN_CSR1 & USB_INCSR_SendStall) != 0 ) {
            /* Don't make EP valid and tansmit if stalled */
            return (0);
        }

        ep_mps = usb_ep_in_mps[epidx] == 0 ? 64 : usb_ep_in_mps[epidx];
        cnt = cnt > ep_mps ? ep_mps : cnt;
        /* Write FIFO */
        pyusb_write_packet(epidx, pData, cnt);
        /* Set InPktRdy to Write data */
        USB->IN_CSR1 = USB_INCSR_IPR;
    }

    return (cnt);
}


/*
 *  Get USB Device Last Frame Number
 *    Parameters:      None
 *    Return Value:    Frame Number
 */

U32 USBD_GetFrame(void)
{
    return (USB->FRAME & 0x7FF);
}


#ifdef __RTX
U32 LastError; /* Last Error */
/*
 *  Get USB Last Error Code
 *    Parameters:      None
 *    Return Value:    Error Code
 */

U32 USBD_GetError(void)
{
    return (LastError);
}
#endif

/*
 *  USB Device Interrupt Service Routine
 */
void USBFS_IRQn_Handler(void)
{
    //USBFS_GAHBCFG &= ~USBFS_GAHBCFG_GINTMSK;
    NVIC_DisableIRQ(USBFS_IRQn);
    USBD_SignalHandler();
}

void USBD_Handler(void)
{
    U8 u8intstsl, u8insts, u8outsts, ep_idx;

    /* Get USB interrupt status */
    u8intstsl = USB->INTRL;
    u8insts = USB->INT_IN1;
    u8outsts = USB->INT_OUT1;

    /* Clear disabled interrupts */
    u8intstsl &= USB->INTREL;

    /* Receive a reset signal from the USB bus */
    if (u8intstsl & USB_INTR_RESET) {
        USBD_Reset();
        usbd_reset_core();
#ifdef __RTX
        if (USBD_RTX_DevTask) {
            isr_evt_set(USBD_EVT_RESET, USBD_RTX_DevTask);
        }
#else
        if (USBD_P_Reset_Event) {
            USBD_P_Reset_Event();
        }
#endif
    }

    /* Start of Frame */
    if (u8intstsl & USB_INTR_SOF) {
#ifdef __RTX
        if (USBD_RTX_DevTask) {
            isr_evt_set(USBD_EVT_SOF, USBD_RTX_DevTask);
        }
#else
        if (USBD_P_SOF_Event) {
            USBD_P_SOF_Event();
#if 0 //Test SOF
            /* Toggle without depending on USBD_P_SOF_Event (NULL in BL build) */
            CONNECTED_LED_PORT->ODR ^= CONNECTED_LED_PIN;
#endif
        }
#endif
    }

    /* USB Wakeup */
    if (u8intstsl & USB_INTR_RESUME) {
#ifdef __RTX
        if (USBD_RTX_DevTask) {
            isr_evt_set(USBD_EVT_RESUME,  USBD_RTX_DevTask);
        }
#else
        if (USBD_P_Resume_Event) {
            USBD_P_Resume_Event();
        }
#endif
    }

    /* USB Suspend Request */
    if (u8intstsl & USB_INTR_SUSPEND) {
#ifdef __RTX
        if (USBD_RTX_DevTask) {
            isr_evt_set(USBD_EVT_SUSPEND, USBD_RTX_DevTask);
        }
#else
        if (USBD_P_Suspend_Event) {
            USBD_P_Suspend_Event();
        }
#endif
    }

    /* Clear disabled interrupts */
    u8insts &= USB->INT_IN1E;
    /* Handle EP0 interrupt */
    if (u8insts & USB_INTR_EP0)
    {
        usb_ep0_isr();
        u8insts &= ~USB_INTR_EP0;
    }

    /* Endpoint IN Interrupts */
    ep_idx = 1;
    u8insts = u8insts >> ep_idx; 
    while ((0U != u8insts) && (ep_idx <= USBD_EP_IN_NUM)) {

        USB->INDEX = ep_idx;

        if (USB->IN_CSR1 & USB_INCSR_UnderRun) {
            USB->IN_CSR1 &= ~USB_INCSR_UnderRun;
        }

        if ((u8insts & 0x1) != 0) {
#ifdef __RTX
            if (USBD_RTX_EPTask[ep_idx]) {
                isr_evt_set(USBD_EVT_IN, USBD_RTX_EPTask[ep_idx]);
            }
#else
            if (USBD_P_EP[ep_idx]) {
                USBD_P_EP[ep_idx](USBD_EVT_IN);
            }
#endif
        }
        ep_idx++;
        u8insts >>= 1U;
    }
    
    /* Clear disabled interrupts */
    u8outsts &= USB->INT_OUT1E;
    /* Endpoint OUT Interrupts */
    ep_idx = 1;
    u8outsts = u8outsts >> ep_idx; 
    while ((u8outsts != 0) && (ep_idx <= USBD_EP_OUT_NUM)) {
        if ((u8outsts & 0x1) != 0) {
            USB->INDEX = ep_idx;
            if (USB->OUT_CSR1 & USB_OUTCSR_OPR)
            {
                /* USBD_ReadEP() called by the endpoint handler re-enables
                 * this endpoint interrupt and clears OutPktRdy. Do not
                 * disable it here, otherwise only the first OUT packet is
                 * ever received. */
#ifdef __RTX
                if (USBD_RTX_EPTask[ep_idx]) {
                    isr_evt_set(USBD_EVT_OUT, USBD_RTX_EPTask[ep_idx]);
                }
#else
                if (USBD_P_EP[ep_idx]) {
                    USBD_P_EP[ep_idx](USBD_EVT_OUT);
                }
#endif
            }
        }
        ep_idx++;
        u8outsts >>= 1;
    }

    /* Enable USB Global interrupt */
    NVIC_EnableIRQ(USBFS_IRQn);
}

static void usb_ep0_send_event(U32 event)
{
#ifdef __RTX
    if (USBD_RTX_EPTask[0]) {
        isr_evt_set(event, USBD_RTX_EPTask[0]);
    }
#else
    if (USBD_P_EP[0]) {
        USBD_P_EP[0](event);
    }
#endif
}

void usb_ep0_isr(void)
{
    U8 ep0_status;
    U8 ep0_count;

    USB->INDEX = 0;

    ep0_status = USB->EP0_CSR;

    //SentStall and SetupEnd must be checked before anything.
    if (ep0_status & USB_CSR0_SENTSTALL)
    {
        USB->EP0_CSR &= ~USB_CSR0_SENTSTALL;
        usb_ep0_state = USB_EP0_STATE_SETUP;
        if (!(ep0_status & USB_CSR0_OUTPKTRDY)) {
            return;
        }
    }

    if (ep0_status & USB_CSR0_SETUPEND)
    {
        USB->EP0_CSR = USB_CSR0_SVDSETUPEND;
        usb_ep0_state = USB_EP0_STATE_SETUP;
        if (!(ep0_status & USB_CSR0_OUTPKTRDY)) {
            return; /* no SETUP waiting behind it */
        }
    }

    ep0_count = USB->EP0_COUNT;

    switch (usb_ep0_state) {
        case USB_EP0_STATE_SETUP:
            if (ep0_status & USB_CSR0_OUTPKTRDY) {
                if (ep0_count == 8) {
                    usb_ep0_send_event(USBD_EVT_SETUP);
                } else {
                    /* Ignore a zero-length OUT status packet */
                    USB->EP0_CSR |= USB_CSR0_SVDOUTPKTRDY;
                }
            }
            break;

        case USB_EP0_STATE_IN_DATA:
            /* A new SETUP can already be pending if the final IN packet,
             * the status stage and the next SETUP were coalesced into one
             * deferred handler invocation. */
            if ((ep0_status & USB_CSR0_OUTPKTRDY) && (ep0_count == 8) &&
                (USBD_EP0Data.Count == 0) && (USBD_ZLP == 0)) {
                usb_ep0_state = USB_EP0_STATE_SETUP;
                usb_ep0_send_event(USBD_EVT_SETUP);
            } else {
                usb_ep0_send_event(USBD_EVT_IN);
                if ((USBD_EP0Data.Count == 0) && (USBD_ZLP == 0)) {
                    usb_ep0_state = USB_EP0_STATE_OUT_STATUS;
                }
            }
            break;

        case USB_EP0_STATE_OUT_DATA:
            if (ep0_status & USB_CSR0_OUTPKTRDY) {
                usb_ep0_send_event(USBD_EVT_OUT);
            }
            break;

        case USB_EP0_STATE_IN_STATUS:
            usb_ep0_send_event(USBD_EVT_IN);
            if ((ep0_status & USB_CSR0_OUTPKTRDY) && (ep0_count == 8)) {
                /* Status phase completed and the next SETUP is already here */
                usb_ep0_state = USB_EP0_STATE_SETUP;
                usb_ep0_send_event(USBD_EVT_SETUP);
            } else {
                usb_ep0_state = USB_EP0_STATE_SETUP;
            }
            break;

        case USB_EP0_STATE_OUT_STATUS:
            if ((ep0_status & USB_CSR0_OUTPKTRDY) && (ep0_count == 8)) {
                /* Status phase completed and the next SETUP is already here */
                usb_ep0_state = USB_EP0_STATE_SETUP;
                usb_ep0_send_event(USBD_EVT_SETUP);
            } else {
                if (ep0_status & USB_CSR0_OUTPKTRDY) {
                    USB->EP0_CSR |= USB_CSR0_SVDOUTPKTRDY;
                }
                usb_ep0_state = USB_EP0_STATE_SETUP;
            }
            break;

        default:
            usb_ep0_state = USB_EP0_STATE_SETUP;
            break;
    }
}

