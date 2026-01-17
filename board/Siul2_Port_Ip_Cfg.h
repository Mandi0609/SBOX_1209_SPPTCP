/*==================================================================================================
*   Project              : RTD AUTOSAR 4.7 
*   Platform             : CORTEXM
*   Peripheral           : SIUL2
*   Dependencies         : none
*
*   Autosar Version      : 4.7.0
*   Autosar Revision     : ASR_REL_4_7_REV_0000
*   Autosar Conf.Variant :
*   SW Version           : 4.0.0
*   Build Version        : S32K3_S32M27x_AUTOSAR_R21-11_RTD_4_0_0_HF02_D2407_ASR_REL_4_7_REV_0000_20240725
*
*   Copyright 2020 - 2024 NXP
*
*   NXP Confidential. This software is owned or controlled by NXP and may only be
*   used strictly in accordance with the applicable license terms. By expressly
*   accepting such terms or by downloading, installing, activating and/or otherwise
*   using the software, you are agreeing that you have read, and that you agree to
*   comply with and are bound by, such license terms. If you do not agree to be
*   bound by the applicable license terms, then you may not retain, install,
*   activate or otherwise use the software.
==================================================================================================*/

#ifndef SIUL2_PORT_IP_CFG_H
#define SIUL2_PORT_IP_CFG_H

/**
*   @file      Siul2_Port_Ip_Cfg.h
*
*   @addtogroup Port_CFG
*   @{
*/

#ifdef __cplusplus
extern "C"{
#endif


/*==================================================================================================
                                         INCLUDE FILES
 1) system and project includes
 2) needed interfaces from external units
 3) internal and external interfaces from this unit
==================================================================================================*/
#include "S32K314_SIUL2.h"
#include "Siul2_Port_Ip_Types.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define SIUL2_PORT_IP_VENDOR_ID_CFG_H                       43
#define SIUL2_PORT_IP_AR_RELEASE_MAJOR_VERSION_CFG_H        4
#define SIUL2_PORT_IP_AR_RELEASE_MINOR_VERSION_CFG_H        7
#define SIUL2_PORT_IP_AR_RELEASE_REVISION_VERSION_CFG_H     0
#define SIUL2_PORT_IP_SW_MAJOR_VERSION_CFG_H                4
#define SIUL2_PORT_IP_SW_MINOR_VERSION_CFG_H                0
#define SIUL2_PORT_IP_SW_PATCH_VERSION_CFG_H                0

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
/* Check if the files Siul2_Port_Ip_Cfg.h and Siul2_Port_Ip_Types.h are of the same version */
#if (SIUL2_PORT_IP_VENDOR_ID_CFG_H != SIUL2_PORT_IP_TYPES_VENDOR_ID_H)
    #error "Siul2_Port_Ip_Cfg.h and Siul2_Port_Ip_Types.h have different vendor ids"
#endif
/* Check if Siul2_Port_Ip_Cfg.h and Siul2_Port_Ip_Types.h are of the same Autosar version */
#if ((SIUL2_PORT_IP_AR_RELEASE_MAJOR_VERSION_CFG_H    != SIUL2_PORT_IP_TYPES_AR_RELEASE_MAJOR_VERSION_H) || \
     (SIUL2_PORT_IP_AR_RELEASE_MINOR_VERSION_CFG_H    != SIUL2_PORT_IP_TYPES_AR_RELEASE_MINOR_VERSION_H) || \
     (SIUL2_PORT_IP_AR_RELEASE_REVISION_VERSION_CFG_H != SIUL2_PORT_IP_TYPES_AR_RELEASE_REVISION_VERSION_H) \
    )
    #error "AutoSar Version Numbers of Siul2_Port_Ip_Cfg.h and Siul2_Port_Ip_Types.h are different"
#endif
/* Check if Siul2_Port_Ip_Cfg.h and Siul2_Port_Ip_Types.h are of the same Software version */
#if ((SIUL2_PORT_IP_SW_MAJOR_VERSION_CFG_H != SIUL2_PORT_IP_TYPES_SW_MAJOR_VERSION_H) || \
     (SIUL2_PORT_IP_SW_MINOR_VERSION_CFG_H != SIUL2_PORT_IP_TYPES_SW_MINOR_VERSION_H) || \
     (SIUL2_PORT_IP_SW_PATCH_VERSION_CFG_H != SIUL2_PORT_IP_TYPES_SW_PATCH_VERSION_H)    \
    )
    #error "Software Version Numbers of Siul2_Port_Ip_Cfg.h and Siul2_Port_Ip_Types.h are different"
#endif
/*==================================================================================================
                                           CONSTANTS
==================================================================================================*/

/*==================================================================================================
                                      DEFINES AND MACROS
==================================================================================================*/
#define SIUL2_MSCR_SSS_MASK                      (0xFU)
#define SIUL2_MSCR_SSS_SHIFT                     (0U)
#define SIUL2_MSCR_SSS_WIDTH                     (4U)
#define SIUL2_MSCR_SSS(x)                        (((uint32)(((uint32)(x)) << SIUL2_MSCR_SSS_SHIFT)) & SIUL2_MSCR_SSS_MASK)

#define SIUL2_MSCR_SRE_MASK                      (0x4000U)
#define SIUL2_MSCR_SRE_SHIFT                     (14U)
#define SIUL2_MSCR_SRE_WIDTH                     (1U)
#define SIUL2_MSCR_SRE(x)                        (((uint32)(((uint32)(x)) << SIUL2_MSCR_SRE_SHIFT)) & SIUL2_MSCR_SRE_MASK)


/*! @brief Definitions for PortContainer_0_BOARD_InitPeripherals Functional Group */

/*! @brief User number of configured pins */
#define NUM_OF_CONFIGURED_PINS_PortContainer_0_BOARD_InitPeripherals 103

#define PORT_START_SEC_CONFIG_DATA_UNSPECIFIED
#include "Port_MemMap.h"

/*! @brief User configuration structure */
extern const Siul2_Port_Ip_PinSettingsConfig g_pin_mux_InitConfigArr_PortContainer_0_BOARD_InitPeripherals[NUM_OF_CONFIGURED_PINS_PortContainer_0_BOARD_InitPeripherals];

#define PORT_STOP_SEC_CONFIG_DATA_UNSPECIFIED
#include "Port_MemMap.h"

/*! @brief Defines for user pin and port configurations */
#define HM1310_UART_EN_PIN      4u
#define HM1310_UART_EN_PORT     PTA_H_HALF
#define AP_SLEEP_BB_PIN         5u
#define AP_SLEEP_BB_PORT        PTA_H_HALF
#define ACC_WKUP_PIN            14u
#define ACC_WKUP_PORT           PTA_H_HALF
#define CAN_EN_1043_PIN         4u
#define CAN_EN_1043_PORT        PTB_H_HALF
#define PHY_RST_PIN             8u
#define PHY_RST_PORT            PTE_L_HALF
#define UART_TX_DBG_PIN         11u
#define UART_TX_DBG_PORT        PTB_H_HALF
#define UART_RX_DBG_PIN         12u
#define UART_RX_DBG_PORT        PTB_H_HALF
#define WIFI_SPI_CS_PIN         4u
#define WIFI_SPI_CS_PORT        PTD_H_HALF
#define WIFI_SPI_MOSI_PIN       0u
#define WIFI_SPI_MOSI_PORT      PTB_H_HALF
#define WIFI_SPI_MISO_PIN       15u
#define WIFI_SPI_MISO_PORT      PTB_L_HALF
#define WIFI_SPI_CLK_PIN        14u
#define WIFI_SPI_CLK_PORT       PTB_L_HALF
#define TXD_GPS_PIN             3u
#define TXD_GPS_PORT            PTD_L_HALF
#define RXD_GPS_PIN             2u
#define RXD_GPS_PORT            PTD_L_HALF
#define VLTE_EN_PIN             9u
#define VLTE_EN_PORT            PTB_L_HALF
#define BB_SLEEP_AP_PIN         11u
#define BB_SLEEP_AP_PORT        PTD_H_HALF
#define WDI_EN_PIN              14u
#define WDI_EN_PORT             PTA_L_HALF
#define VIN_ADC_PIN             13u
#define VIN_ADC_PORT            PTA_L_HALF
#define RESET_GPS_PIN           7u
#define RESET_GPS_PORT          PTE_H_HALF
#define ADC_TEMP_PIN            12u
#define ADC_TEMP_PORT           PTA_L_HALF
#define GPS_PWR_EN_PIN          11u
#define GPS_PWR_EN_PORT         PTA_L_HALF
#define BAT_ADC_PIN             0u
#define BAT_ADC_PORT            PTE_L_HALF
#define GPS_ANT_PWR_EN_PIN      9u
#define GPS_ANT_PWR_EN_PORT     PTA_L_HALF
#define TX_UART0_MCU_PIN        1u
#define TX_UART0_MCU_PORT       PTB_L_HALF
#define RX_UART0_MCU_PIN        0u
#define RX_UART0_MCU_PORT       PTB_L_HALF
#define I2C_SCL_PCF85_PIN       14u
#define I2C_SCL_PCF85_PORT      PTD_L_HALF
#define I2C_SDA_PCF85_PIN       13u
#define I2C_SDA_PCF85_PORT      PTD_L_HALF
#define WAKEUP_PHY_PIN          4u
#define WAKEUP_PHY_PORT         PTE_L_HALF
#define MCU_RESET_PIN           10u
#define MCU_RESET_PORT          PTB_L_HALF
#define OFFSET_EN_PIN           9u
#define OFFSET_EN_PORT          PTB_H_HALF
#define MCU_hold_PIN            2u
#define MCU_hold_PORT           PTB_H_HALF
#define LS_TEST_EN2_PIN         3u
#define LS_TEST_EN2_PORT        PTC_H_HALF
#define PWRKEY_BT_PIN           4u
#define PWRKEY_BT_PORT          PTC_H_HALF
#define ADC_MIC_PIN             1u
#define ADC_MIC_PORT            PTD_L_HALF
#define BB_RX_PIN               10u
#define BB_RX_PORT              PTE_L_HALF
#define PHY1_INH_PIN            5u
#define PHY1_INH_PORT           PTE_L_HALF
#define CAN_STB_PIN             12u
#define CAN_STB_PORT            PTE_L_HALF
#define PHY_MDC_PIN             1u
#define PHY_MDC_PORT            PTD_H_HALF
#define RGMII_TXEN_PIN          15u
#define RGMII_TXEN_PORT         PTD_L_HALF
#define TT_ANT_PWR_EN_PIN       15u
#define TT_ANT_PWR_EN_PORT      PTA_H_HALF
#define V1V8_EN_PIN             5u
#define V1V8_EN_PORT            PTB_H_HALF
#define QSPI_IO2_PIN            12u
#define QSPI_IO2_PORT           PTD_L_HALF
#define CHARGE_EN_PIN           8u
#define CHARGE_EN_PORT          PTB_H_HALF
#define PHY_PWR_EN_PIN          14u
#define PHY_PWR_EN_PORT         PTC_L_HALF
#define LS_TEST_EN1_PIN         2u
#define LS_TEST_EN1_PORT        PTC_H_HALF
#define V3V3_EN_PIN             5u
#define V3V3_EN_PORT            PTC_H_HALF
#define CAN_WAKE_PIN            11u
#define CAN_WAKE_PORT           PTC_L_HALF
#define CODE_IIC_EN_PIN         10u
#define CODE_IIC_EN_PORT        PTC_L_HALF
#define BT_PWR_EN_PIN           11u
#define BT_PWR_EN_PORT          PTC_H_HALF
#define I2C_SCL_PIN             12u
#define I2C_SCL_PORT            PTC_H_HALF
#define I2C_SDA_PIN             13u
#define I2C_SDA_PORT            PTC_H_HALF
#define RTC_WKUP_PIN            1u
#define RTC_WKUP_PORT           PTB_H_HALF
#define BT_STATUS_PIN           12u
#define BT_STATUS_PORT          PTB_L_HALF
#define WIFI_STATUS_PIN         6u
#define WIFI_STATUS_PORT        PTD_H_HALF
#define AP_USB_BOOT_PIN         4u
#define AP_USB_BOOT_PORT        PTD_L_HALF
#define HW_ADD0_PIN             7u
#define HW_ADD0_PORT            PTD_H_HALF
#define HW_ADD1_PIN             2u
#define HW_ADD1_PORT            PTA_L_HALF
#define HW_ADD2_PIN             11u
#define HW_ADD2_PORT            PTB_L_HALF
#define VLTE_ADC_PIN            10u
#define VLTE_ADC_PORT           PTD_H_HALF
#define TT_PWR_KEY_PIN          7u
#define TT_PWR_KEY_PORT         PTC_L_HALF
#define PA_EN_PIN               6u
#define PA_EN_PORT              PTE_L_HALF
#define AP_WAKEUP_BB_PIN        2u
#define AP_WAKEUP_BB_PORT       PTE_L_HALF
#define WDI_PIN                 5u
#define WDI_PORT                PTE_H_HALF
#define GPS_BOOT_PIN            8u
#define GPS_BOOT_PORT           PTE_H_HALF
#define V12V_ADC_PIN            10u
#define V12V_ADC_PORT           PTE_H_HALF
#define RTS_UART0_MCU_PIN       9u
#define RTS_UART0_MCU_PORT      PTC_L_HALF
#define CTS_UART0_MCU_PIN       8u
#define CTS_UART0_MCU_PORT      PTC_L_HALF
#define BT_UART_TX_PIN          3u
#define BT_UART_TX_PORT         PTA_H_HALF
#define BT_UART_RX_PIN          2u
#define BT_UART_RX_PORT         PTA_H_HALF

/*==================================================================================================
                                           ENUMS
==================================================================================================*/

/*==================================================================================================
                               STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/*==================================================================================================
                               GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
                               FUNCTION PROTOTYPES
==================================================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* SIUL2_PORT_IP_CFG_H */

