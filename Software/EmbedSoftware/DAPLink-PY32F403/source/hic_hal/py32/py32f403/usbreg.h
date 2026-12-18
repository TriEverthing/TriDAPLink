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
 *      Name:    usbreg.h
 *      Purpose: Hardware Layer Definitions for ST STM32F10x
 *---------------------------------------------------------------------------*/

#ifndef __USBREG_H
#define __USBREG_H


/*******************************************************************************
 * Global pre-processor symbols/macros ('#define')
 ******************************************************************************/
// clang-format off
#if   defined ( __CC_ARM )
#ifndef   __UNALIGNED_UINT32_WRITE
  #define __UNALIGNED_UINT32_WRITE(addr, val)    ((*((__packed uint32_t *)(addr))) = (val))
#endif
#ifndef   __UNALIGNED_UINT32_READ
  #define __UNALIGNED_UINT32_READ(addr)          (*((const __packed uint32_t *)(addr)))
#endif
#elif defined (__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
#ifndef   __UNALIGNED_UINT32_WRITE
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wpacked"
/*lint -esym(9058, T_UINT32_WRITE)*/ /* disable MISRA 2012 Rule 2.4 for T_UINT32_WRITE */
  __PACKED_STRUCT T_UINT32_WRITE { uint32_t v; };
  #pragma clang diagnostic pop
  #define __UNALIGNED_UINT32_WRITE(addr, val)    (void)((((struct T_UINT32_WRITE *)(void *)(addr))->v) = (val))
#endif
#ifndef   __UNALIGNED_UINT32_READ
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wpacked"
/*lint -esym(9058, T_UINT32_READ)*/ /* disable MISRA 2012 Rule 2.4 for T_UINT32_READ */
  __PACKED_STRUCT T_UINT32_READ { uint32_t v; };
  #pragma clang diagnostic pop
  #define __UNALIGNED_UINT32_READ(addr)          (((const struct T_UINT32_READ *)(const void *)(addr))->v)
#endif
#elif defined ( __GNUC__ )
#ifndef   __UNALIGNED_UINT32_WRITE
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wpacked"
  #pragma GCC diagnostic ignored "-Wattributes"
  __PACKED_STRUCT T_UINT32_WRITE { uint32_t v; };
  #pragma GCC diagnostic pop
  #define __UNALIGNED_UINT32_WRITE(addr, val)    (void)((((struct T_UINT32_WRITE *)(void *)(addr))->v) = (val))
#endif
#ifndef   __UNALIGNED_UINT32_READ
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wpacked"
  #pragma GCC diagnostic ignored "-Wattributes"
  __PACKED_STRUCT T_UINT32_READ { uint32_t v; };
  #pragma GCC diagnostic pop
  #define __UNALIGNED_UINT32_READ(addr)          (((const struct T_UINT32_READ *)(const void *)(addr))->v)
#endif
#endif
// clang-format on
/**
 * @defgroup USB_Global_Macros USB Global Macros
 * @{
 */
#define USB_MAX_TX_FIFOS                    (6U)
#define USB_MAX_CH_NUM                      (12U)
#define USB_MAX_EP_NUM                      (USB_MAX_TX_FIFOS)

/* USB Core ID define */
#define USBFS_CORE_ID                       (0U)
#define USBHS_CORE_ID                       (1U)

/* USB PHY type define for USBHS core */
#define USBHS_PHY_EMBED                     (0U)
#define USBHS_PHY_EXT                       (1U)

#define USB_MAX_EP0_SIZE                    (64U)
/* working mode of the USB core */
#define DEVICE_MODE                         (0U)
#define HOST_MODE                           (1U)

/* Macro definitions for device mode*/
#define DSTS_ENUMSPD_HS_PHY_30MHZ_OR_60MHZ  (0U << USBFS_DSTS_ENUMSPD_POS)
#define DSTS_ENUMSPD_FS_PHY_30MHZ_OR_60MHZ  (1U << USBFS_DSTS_ENUMSPD_POS)
#define DSTS_ENUMSPD_LS_PHY_6MHZ            (2U << USBFS_DSTS_ENUMSPD_POS)
#define DSTS_ENUMSPD_FS_PHY_48MHZ           (3U << USBFS_DSTS_ENUMSPD_POS)

/* EP type */
#define EP_TYPE_CTRL                        (0U)
#define EP_TYPE_ISOC                        (1U)
#define EP_TYPE_BULK                        (2U)
#define EP_TYPE_INTR                        (3U)
#define EP_TYPE_MSK                         (3U)

/* USB port speed */
#define PRTSPD_FULL_SPEED                   (1U)
#define PRTSPD_LOW_SPEED                    (2U)

#define USB_EP_TX_DIS                       (0x0000U)
#define USB_EP_TX_STALL                     (0x0010U)
#define USB_EP_TX_NAK                       (0x0020U)
#define USB_EP_TX_VALID                     (0x0030U)

#define USB_EP_RX_DIS                       (0x0000U)
#define USB_EP_RX_STALL                     (0x1000U)
#define USB_EP_RX_NAK                       (0x2000U)
#define USB_EP_RX_VALID                     (0x3000U)

#define USB_OK                              (0U)
#define USB_ERROR                           (1U)

#define SWAPBYTE(addr)                      (((uint16_t)(*((uint8_t *)(addr)))) + \
                                            (uint16_t)(((uint16_t)(*(((uint8_t *)(addr)) + 1U))) << 8U))
#define LOBYTE(x)                           ((uint8_t)((uint16_t)(x) & 0x00FFU))
#define HIBYTE(x)                           ((uint8_t)(((uint16_t)(x) & 0xFF00U) >>8U))

#ifdef USB_INTERNAL_DMA_ENABLED
#define __USB_ALIGN_END
#if defined   (__GNUC__)      /* GNU Compiler */
#define __USB_ALIGN_BEGIN       __attribute__ ((aligned (4)))
#elif defined   (__CC_ARM)    /* ARM Compiler */
#define __USB_ALIGN_BEGIN       __align(4)
#elif defined (__ICCARM__)    /* IAR Compiler */
#define __USB_ALIGN_BEGIN
#elif defined  (__TASKING__)  /* TASKING Compiler */
#define __USB_ALIGN_BEGIN       __align(4)
#endif
#else
#define __USB_ALIGN_BEGIN
#define __USB_ALIGN_END
#endif

/**
 * @}
 */
/*******************************************************************************
 * Global type definitions ('typedef')
 ******************************************************************************/
/**
  * @brief Register map for USB0 peripheral (USB0)
  */
typedef struct {
	volatile uint8_t ADDR    		;//Offset Address: 0x00
	volatile uint8_t POWER    		;//Offset Address: 0x01
	volatile uint8_t REV0[2]		;//Offset Address: 0x02~0x03
	volatile uint8_t INTRL  		;//Offset Address: 0x04
	volatile uint8_t INT_OUT1 		;//Offset Address: 0x05
	volatile uint8_t INT_IN1  		;//Offset Address: 0x06
	volatile uint8_t REV1[1]		;//Offset Address: 0x07;
	volatile uint8_t INTREL 		;//Offset Address: 0x08;
	volatile uint8_t INT_OUT1E		;//Offset Address: 0x09;
	volatile uint8_t INT_IN1E 		;//Offset Address: 0x0A;
	volatile uint8_t REV2[1]		;//Offset Address: 0x0B;
	volatile uint16_t FRAME         ;//Offset Address: 0x0C-0x0D;
	volatile uint8_t INDEX    		;//Offset Address: 0x0E;

	volatile uint8_t REV3[1]		;//Offset Address: 0x0F;
	volatile uint8_t EP0_CSR   		;//Offset Address: 0x10;//EP_CSR
	volatile uint8_t EP0_COUNT		;//Offset Address: 0x11;//EP_COUNT0
	volatile uint8_t REV4[2]		;//Offset Address: 0x12-0x13;
	volatile uint8_t IN_CSR2   		;//Offset Address: 0x14;
	volatile uint8_t IN_CSR1   		;//Offset Address: 0x15;
	volatile uint8_t MAX_PKT_IN   	;//Offset Address: 0x16;
	volatile uint8_t REV5[1]		;//Offset Address: 0x17
	volatile uint8_t OUT_CSR2  		;//Offset Address: 0x18;
	volatile uint8_t OUT_CSR1  		;//Offset Address: 0x19;
	volatile uint8_t MAX_PKT_OUT  	;//Offset Address: 0x1A;
	volatile uint8_t REV6[1]		;//Offset Address: 0x1B

	volatile uint16_t OUT_COUNT 	;//Offset Address: 0x1C-0x1D;

	volatile uint8_t REV7[2]		;//Offset Address: 0x1E~1F;
	volatile uint8_t FIFO_EP0 		;//Offset Address: 0x20;
	volatile uint8_t REV8[3]		;//Offset Address: 0x21~23;
	volatile uint8_t FIFO_EP1 		;//Offset Address: 0x24; 
	volatile uint8_t REV9[3]		;//Offset Address: 0x25~27;
	volatile uint8_t FIFO_EP2 		;//Offset Address: 0x28;
	volatile uint8_t REV10[3]		;//Offset Address: 0x29~2B;
	volatile uint8_t FIFO_EP3 		;//Offset Address: 0x2C;    
	volatile uint8_t REV11[3]		;//Offset Address: 0x2D~2F;
	volatile uint8_t FIFO_EP4 		;//Offset Address: 0x30;
	volatile uint8_t REV12[3]		;//Offset Address: 0x31~33;
	volatile uint8_t FIFO_EP5 		;//Offset Address: 0x34; 
	volatile uint8_t REV13[3]		;//Offset Address: 0x25~37;
	volatile uint8_t FIFO_EP6 		;//Offset Address: 0x38;
	volatile uint8_t REV14[3]		;//Offset Address: 0x39~3B;
	volatile uint8_t FIFO_EP7 		;//Offset Address: 0x3C;    

}USB_TypeDef;


#define USB                     ((USB_TypeDef *)0x40005C00)

/* Interrupt register bit masks */
#define USB_INTR_SUSPEND  			0x01
#define USB_INTR_RESUME   			0x02
#define USB_INTR_RESET    			0x04
#define USB_INTR_SOF    				0x08
#define USB_INTR_EP0      			0x01

/*power*/
#define USB_POWER_RESUME  			0x04
#define USB_POWER_SUSPENDENB    0x01

/* CSR0 bit masks */
#define USB_CSR0_OUTPKTRDY      0x01
#define USB_CSR0_INPKTRDY       0x02
#define USB_CSR0_SENTSTALL      0x04
#define USB_CSR0_DATAEND        0x08
#define USB_CSR0_SETUPEND       0x10
#define USB_CSR0_SENDSTALL      0x20
#define USB_CSR0_SVDOUTPKTRDY   0x40
#define USB_CSR0_SVDSETUPEND    0x80

/* Endpoint CSR register bits */
#define USB_INCSR_IPR           0x01
#define USB_INCSR_FifoNotEmpty  0x02
#define USB_INCSR_UnderRun      0x04
#define USB_INCSR_FF            0x08
#define USB_INCSR_SendStall     0x10
#define USB_INCSR_SentStall     0x20
#define USB_INCSR_CDT           0x40

#define USB_INCSR2_FrcDataTog   0x08
#define USB_INCSR2_DMAEnab 		0x10
#define USB_INCSR2_MODE    		0x20
#define USB_INCSR2_ISO     		0x40
#define USB_INCSR2_AUTOSET 		0x80

#define USB_OUTCSR_OPR          0x01
#define USB_OUTCSR_FifoFull     0x02
#define USB_OUTCSR_OverRun      0x04
#define USB_OUTCSR_DataError    0x08
#define USB_OUTCSR_FF           0x10
#define USB_OUTCSR_SendStall    0x20
#define USB_OUTCSR_SentStall    0x40
#define USB_OUTCSR_CDT          0x80
		
#define USB_OUTCSR2_DMAMode     0x10
#define USB_OUTCSR2_DMAEnab     0x20
#define USB_OUTCSR2_ISO         0x40
#define USB_OUTCSR2_AutoClear   0x80



/* Register read/write macros */
//#define READ_REG(reg) 		(reg)
//#define WRITE_REG(reg,data) 	((reg) = (data))

/* Define endpoint call status values */
#define USB_EP_NORMAL           0
#define USB_EP_RESET            1

/* Define device states */
#define DEVSTATE_DEFAULT        0
#define DEVSTATE_ADDRESS        1
#define DEVSTATE_CONFIG         2

#define	USB_INT_OUT_EP1		      (0x2)
#define	USB_INT_OUT_EP2		      (0x4)
#define	USB_INT_OUT_EP3		      (0x8)
#define	USB_INT_OUT_EP4		      (0x10)
#define	USB_INT_OUT_EP5		      (0x20)
#define	USB_INT_OUT_EP6		      (0x40)
#define	USB_INT_OUT_EP7		      (0x80)

#define	USB_INT_IN_EP1		      (USB_INT_OUT_EP1 << (8))
#define	USB_INT_IN_EP2		      (USB_INT_OUT_EP2 << (8))
#define	USB_INT_IN_EP3		      (USB_INT_OUT_EP3 << (8))
#define	USB_INT_IN_EP4		      (USB_INT_OUT_EP4 << (8))
#define	USB_INT_IN_EP5		      (USB_INT_OUT_EP5 << (8))
#define	USB_INT_IN_EP6		      (USB_INT_OUT_EP6 << (0))
#define	USB_INT_IN_EP7		      (USB_INT_OUT_EP7 << (8))


#define DATA_NEED				        (0)
#define DATA_NONEED				      (1)

#define CTRL_BUF_SIZE				    (64)
#define INT_BUF_SIZE				    (64)
#define BULK_BUF_SIZE				    (64)
#define ISO_BUF_SIZE				    (64)


//*****************************************************************************
//
// The following are defines for the bit fields in the USB_O_TXFIFOSZ register.
//
//*****************************************************************************
#define USB_TXFIFOSZ_DPB        0x00000010  // Double Packet Buffer Support
#define USB_TXFIFOSZ_SIZE_M     0x0000000F  // Max Packet Size
#define USB_TXFIFOSZ_SIZE_8     0x00000001  // 8
#define USB_TXFIFOSZ_SIZE_16    0x00000002  // 16
#define USB_TXFIFOSZ_SIZE_24    0x00000003  // 24
#define USB_TXFIFOSZ_SIZE_32    0x00000004  // 32
#define USB_TXFIFOSZ_SIZE_40    0x00000005  // 40
#define USB_TXFIFOSZ_SIZE_48    0x00000006  // 48
#define USB_TXFIFOSZ_SIZE_56    0x00000007  // 56
#define USB_TXFIFOSZ_SIZE_64    0x00000008  // 64


//*****************************************************************************
//
// The following are values that can be passed to USBHostEndpointConfig() and
// USBDevEndpointConfigSet() as the ui32Flags parameter.
//
//*****************************************************************************
#define USB_EP_AUTO_SET         0x00000001  // Auto set feature enabled
#define USB_EP_AUTO_CLEAR       0x00000002  // Auto clear feature enabled
#define USB_EP_DMA_MODE_0       0x00000004  // Enable DMA access using mode 0
#define USB_EP_DMA_MODE_1       0x00000008  // Enable DMA access using mode 1
#define USB_EP_MODE_ISOC        0x00000010  // Isochronous endpoint
#define USB_EP_MODE_BULK        0x00000020  // Bulk endpoint
#define USB_EP_MODE_INT         0x00000040  // Interrupt endpoint

#define USB_EP_MODE_MASK        0x00000070  // Mode Mask

/* Endpoint state */
typedef struct ep_state {
  U16 ep_mps;    /* Endpoint max packet size */
  //U8 ep_type;    /* Endpoint type */
  //U8 ep_stalled; /* Endpoint stall flag */
  U16 xfer_count;
  U8 *xfer_buf;
  U16 xfer_len;
}ep_state_t;


#endif  /* __USBREG_H */
