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

/**
*   @file      Tspc_Port_Ip_Cfg.h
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
#include "Tspc_Port_Ip_Cfg.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define TSPC_PORT_IP_VENDOR_ID_CFG_C                       43
#define TSPC_PORT_IP_AR_RELEASE_MAJOR_VERSION_CFG_C        4
#define TSPC_PORT_IP_AR_RELEASE_MINOR_VERSION_CFG_C        7
#define TSPC_PORT_IP_AR_RELEASE_REVISION_VERSION_CFG_C     0
#define TSPC_PORT_IP_SW_MAJOR_VERSION_CFG_C                4
#define TSPC_PORT_IP_SW_MINOR_VERSION_CFG_C                0
#define TSPC_PORT_IP_SW_PATCH_VERSION_CFG_C                0

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
/* Check if Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are of the same vendor */
#if (TSPC_PORT_IP_VENDOR_ID_CFG_C != TSPC_PORT_IP_VENDOR_ID_CFG_H)
    #error "Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h have different vendor ids"
#endif
/* Check if Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are of the same Autosar version */
#if ((TSPC_PORT_IP_AR_RELEASE_MAJOR_VERSION_CFG_C    != TSPC_PORT_IP_AR_RELEASE_MAJOR_VERSION_CFG_H) || \
    (TSPC_PORT_IP_AR_RELEASE_MINOR_VERSION_CFG_C    != TSPC_PORT_IP_AR_RELEASE_MINOR_VERSION_CFG_H) || \
    (TSPC_PORT_IP_AR_RELEASE_REVISION_VERSION_CFG_C != TSPC_PORT_IP_AR_RELEASE_REVISION_VERSION_CFG_H) \
    )
    #error "AutoSar Version Numbers of Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are different"
#endif
/* Check if Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are of the same Software version */
#if ((TSPC_PORT_IP_SW_MAJOR_VERSION_CFG_C != TSPC_PORT_IP_SW_MAJOR_VERSION_CFG_H) || \
    (TSPC_PORT_IP_SW_MINOR_VERSION_CFG_C != TSPC_PORT_IP_SW_MINOR_VERSION_CFG_H) || \
    (TSPC_PORT_IP_SW_PATCH_VERSION_CFG_C != TSPC_PORT_IP_SW_PATCH_VERSION_CFG_H)    \
    )
    #error "Software Version Numbers of Tspc_Port_Ip_Cfg.c and Tspc_Port_Ip_Cfg.h are different"
#endif

/*==================================================================================================
                             LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/*==================================================================================================
                                             LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
                                            LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
                                           LOCAL VARIABLES
==================================================================================================*/

/*==================================================================================================
                                           GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
                                           GLOBAL VARIABLES
==================================================================================================*/

/* clang-format off */

/*
 * TEXT BELOW IS USED AS SETTING FOR TOOLS *************************************
PortContainer_0_BOARD_InitPeripherals:
- options: {callFromInitBoot: 'true', coreID: M7_0}
- pin_list:
  - {pin_num: E4, peripheral: SIUL2, signal: 'gpio, 20', pin_signal: PTA20, direction: OUTPUT}
  - {pin_num: D1, peripheral: SIUL2, signal: 'gpio, 21', pin_signal: PTA21, direction: OUTPUT, InitValue: state_0}
  - {pin_num: L3, peripheral: CAN4, signal: can4_rx, pin_signal: PTE14}
  - {pin_num: N1, peripheral: CAN4, signal: can4_tx, pin_signal: PTE3}
  - {pin_num: P3, peripheral: WKPU, signal: 'wkpu, 37', pin_signal: PTA30}
  - {pin_num: R2, peripheral: WKPU, signal: 'wkpu, 38', pin_signal: PTB19}
  - {pin_num: T1, peripheral: SIUL2, signal: 'gpio, 52', pin_signal: PTB20, direction: OUTPUT}
  - {pin_num: R4, peripheral: SIUL2, signal: 'gpio, 136', pin_signal: PTE8, direction: OUTPUT}
  - {pin_num: P9, peripheral: LPUART5, signal: lpuart5_tx, pin_signal: PTB27, direction: OUTPUT}
  - {pin_num: P10, peripheral: LPUART5, signal: lpuart5_rx, pin_signal: PTB28}
  - {pin_num: R15, peripheral: WKPU, signal: 'wkpu, 46', pin_signal: PTC24}
  - {pin_num: K15, peripheral: LPSPI1, signal: lpspi1_pcs2, pin_signal: PTD20, direction: OUTPUT}
  - {pin_num: K17, peripheral: LPSPI1, signal: lpspi1_sout, pin_signal: PTB16, direction: OUTPUT}
  - {pin_num: J16, peripheral: LPSPI1, signal: lpspi1_sin, pin_signal: PTB15, direction: INPUT}
  - {pin_num: J17, peripheral: LPSPI1, signal: lpspi1_sck, pin_signal: PTB14, direction: OUTPUT}
  - {pin_num: F17, peripheral: LPUART3, signal: lpuart3_rx, pin_signal: PTD3}
  - {pin_num: F16, peripheral: LPUART3, signal: lpuart3_tx, pin_signal: PTD2, direction: OUTPUT}
  - {pin_num: C15, peripheral: SIUL2, signal: 'gpio, 41', pin_signal: PTB9, direction: OUTPUT}
  - {pin_num: A15, peripheral: SIUL2, signal: 'gpio, 123', pin_signal: PTD27, direction: INPUT}
  - {pin_num: A10, peripheral: SIUL2, signal: 'gpio, 14', pin_signal: PTA14, direction: OUTPUT}
  - {pin_num: A9, peripheral: ADC1, signal: adc1_p1, pin_signal: PTA13, identifier: VIN_ADC}
  - {pin_num: D8, peripheral: SIUL2, signal: 'gpio, 151', pin_signal: PTE23, direction: OUTPUT}
  - {pin_num: A7, peripheral: ADC1, signal: adc1_p0, pin_signal: PTA12}
  - {pin_num: B7, peripheral: ADC1, signal: adc1_s10, pin_signal: PTA11}
  - {pin_num: B5, peripheral: ADC1, signal: adc1_p2, pin_signal: PTE0}
  - {pin_num: B3, peripheral: SIUL2, signal: 'gpio, 9', pin_signal: PTA9, direction: OUTPUT}
  - {pin_num: R17, peripheral: LPUART0, signal: lpuart0_tx, pin_signal: PTB1, direction: OUTPUT}
  - {pin_num: P16, peripheral: LPUART0, signal: lpuart0_rx, pin_signal: PTB0}
  - {pin_num: M4, peripheral: LPI2C0, signal: lpi2c0_scl, pin_signal: PTD14, direction: INPUT/OUTPUT}
  - {pin_num: P5, peripheral: LPI2C0, signal: lpi2c0_sda, pin_signal: PTD13, direction: INPUT/OUTPUT}
  - {pin_num: C12, peripheral: ADC1, signal: adc1_s18, pin_signal: PTC6}
  - {pin_num: G6, peripheral: SIUL2, signal: 'gpio, 132', pin_signal: PTE4, direction: OUTPUT}
  - {pin_num: R3, peripheral: EMAC, signal: emac_mii_rmii_tx_en, pin_signal: PTE9}
  - {pin_num: U5, peripheral: SIUL2, signal: 'gpio, 101', pin_signal: PTD5, identifier: '', direction: OUTPUT}
  - {pin_num: D15, peripheral: SIUL2, signal: 'gpio, 42', pin_signal: PTB10, direction: OUTPUT}
  - {pin_num: P2, peripheral: EMAC, signal: emac_mii_rmii_mdio, pin_signal: PTD16, direction: INPUT/OUTPUT}
  - {pin_num: T8, peripheral: EMAC, signal: 'emac_mii_rmii_rxd, 0', pin_signal: PTC1}
  - {pin_num: U7, peripheral: EMAC, signal: 'emac_mii_rmii_rxd, 1', pin_signal: PTC0}
  - {pin_num: P8, peripheral: SIUL2, signal: 'gpio, 57', pin_signal: PTB25, direction: OUTPUT}
  - {pin_num: R1, peripheral: SIUL2, signal: 'gpio, 50', pin_signal: PTB18, direction: OUTPUT}
  - {pin_num: R6, peripheral: EMAC, signal: emac_mii_rmii_rx_dv, pin_signal: PTC17}
  - {pin_num: T12, peripheral: SIUL2, signal: 'gpio, 83', pin_signal: PTC19, direction: INPUT}
  - {pin_num: T13, peripheral: SIUL2, signal: 'gpio, 84', pin_signal: PTC20, direction: OUTPUT}
  - {pin_num: E3, peripheral: ADC0, signal: adc0_p0, pin_signal: PTD1}
  - {pin_num: E1, peripheral: LPUART4, signal: lpuart4_tx, pin_signal: PTE11, identifier: '', direction: OUTPUT}
  - {pin_num: E2, peripheral: LPUART4, signal: lpuart4_rx, pin_signal: PTE10, pullSelect: pullUp, pullEnable: enabled}
  - {pin_num: F2, peripheral: SIUL2, signal: 'gpio, 133', pin_signal: PTE5, direction: INPUT}
  - {pin_num: M1, peripheral: SIUL2, signal: 'gpio, 140', pin_signal: PTE12, direction: OUTPUT}
  - {pin_num: N3, peripheral: EMAC, signal: emac_mii_rmii_mdc, pin_signal: PTD17}
  - {pin_num: L4, peripheral: SIUL2, signal: 'gpio, 111', pin_signal: PTD15, direction: INPUT}
  - {pin_num: P1, peripheral: SIUL2, signal: 'gpio, 31', pin_signal: PTA31, direction: OUTPUT}
  - {pin_num: U1, peripheral: SIUL2, signal: 'gpio, 53', pin_signal: PTB21, direction: OUTPUT}
  - {pin_num: T6, peripheral: QuadSPI, signal: quadspi_sckfa, pin_signal: PTD10, identifier: '', direction: INPUT}
  - {pin_num: U6, peripheral: QuadSPI, signal: quadspi_iofa0, pin_signal: PTD11, direction: INPUT}
  - {pin_num: R5, peripheral: QuadSPI, signal: quadspi_iofa2, pin_signal: PTD12, direction: INPUT}
  - {pin_num: T5, peripheral: EMAC, signal: emac_mii_rmii_tx_clk, pin_signal: PTD6}
  - {pin_num: U4, peripheral: QuadSPI, signal: quadspi_iofa1, pin_signal: PTD7, direction: INPUT}
  - {pin_num: T4, peripheral: QuadSPI, signal: quadspi_iofa3, pin_signal: PTC2, direction: INPUT}
  - {pin_num: T3, peripheral: QuadSPI, signal: quadspi_pcsfa, pin_signal: PTC3, identifier: ''}
  - {pin_num: U3, peripheral: EMAC, signal: 'emac_mii_rmii_txd, 1', pin_signal: PTB4}
  - {pin_num: U2, peripheral: EMAC, signal: 'emac_mii_rmii_txd, 0', pin_signal: PTB5}
  - {pin_num: P7, peripheral: SIUL2, signal: 'gpio, 56', pin_signal: PTB24, direction: OUTPUT}
  - {pin_num: R9, peripheral: SIUL2, signal: 'gpio, 58', pin_signal: PTB26, direction: INPUT}
  - {pin_num: T9, peripheral: SIUL2, signal: 'gpio, 78', pin_signal: PTC14, direction: OUTPUT}
  - {pin_num: T11, peripheral: SIUL2, signal: 'gpio, 34', pin_signal: PTB2, direction: INPUT}
  - {pin_num: U12, peripheral: SIUL2, signal: 'gpio, 61', pin_signal: PTB29, direction: OUTPUT}
  - {pin_num: R11, peripheral: SIUL2, signal: 'gpio, 77', pin_signal: PTC13, direction: INPUT}
  - {pin_num: U11, peripheral: SIUL2, signal: 'gpio, 82', pin_signal: PTC18, direction: INPUT}
  - {pin_num: P11, peripheral: SIUL2, signal: 'gpio, 76', pin_signal: PTC12, direction: INPUT}
  - {pin_num: R13, peripheral: SIUL2, signal: 'gpio, 85', pin_signal: PTC21, direction: OUTPUT}
  - {pin_num: U14, peripheral: SIUL2, signal: 'gpio, 87', pin_signal: PTC23, direction: INPUT}
  - {pin_num: R14, peripheral: WKPU, signal: 'wkpu, 45', pin_signal: PTC25, identifier: ''}
  - {pin_num: T15, peripheral: SIUL2, signal: 'gpio, 75', pin_signal: PTC11, direction: OUTPUT}
  - {pin_num: P15, peripheral: WKPU, signal: 'wkpu, 48', pin_signal: PTC26}
  - {pin_num: T17, peripheral: SIUL2, signal: 'gpio, 74', pin_signal: PTC10, direction: OUTPUT}
  - {pin_num: R16, peripheral: SIUL2, signal: 'gpio, 91', pin_signal: PTC27, direction: OUTPUT}
  - {pin_num: P17, peripheral: LPI2C1, signal: lpi2c1_scl, pin_signal: PTC28, direction: OUTPUT}
  - {pin_num: N16, peripheral: LPI2C1, signal: lpi2c1_sda, pin_signal: PTC29, direction: INPUT/OUTPUT}
  - {pin_num: K16, peripheral: WKPU, signal: 'wkpu, 14', pin_signal: PTB17}
  - {pin_num: H17, peripheral: SIUL2, signal: 'gpio, 44', pin_signal: PTB12, direction: INPUT}
  - {pin_num: G17, peripheral: SIUL2, signal: 'gpio, 118', pin_signal: PTD22, direction: INPUT}
  - {pin_num: G16, peripheral: SIUL2, signal: 'gpio, 100', pin_signal: PTD4, direction: OUTPUT}
  - {pin_num: E17, peripheral: SIUL2, signal: 'gpio, 119', pin_signal: PTD23, direction: INPUT}
  - {pin_num: D17, peripheral: SIUL2, signal: 'gpio, 2', pin_signal: PTA2, direction: INPUT}
  - {pin_num: C17, peripheral: SIUL2, signal: 'gpio, 43', pin_signal: PTB11, direction: INPUT}
  - {pin_num: A16, peripheral: ADC2, signal: adc2_s16, pin_signal: PTD26}
  - {pin_num: A14, peripheral: WKPU, signal: 'wkpu, 25', pin_signal: PTB8}
  - {pin_num: A13, peripheral: ADC0, signal: adc0_s8, pin_signal: PTA0}
  - {pin_num: B12, peripheral: SIUL2, signal: 'gpio, 71', pin_signal: PTC7, direction: OUTPUT}
  - {pin_num: D12, peripheral: ADC1, signal: adc1_s22, pin_signal: PTE17}
  - {pin_num: A12, peripheral: ADC1, signal: adc1_s13, pin_signal: PTA16}
  - {pin_num: B11, peripheral: SIUL2, signal: 'gpio, 134', pin_signal: PTE6, direction: INPUT}
  - {pin_num: B10, peripheral: SIUL2, signal: 'gpio, 130', pin_signal: PTE2, direction: OUTPUT}
  - {pin_num: F9, peripheral: SIUL2, signal: 'gpio, 149', pin_signal: PTE21, direction: OUTPUT}
  - {pin_num: A8, peripheral: SIUL2, signal: 'gpio, 152', pin_signal: PTE24, direction: INPUT}
  - {pin_num: B8, peripheral: ADC2, signal: adc2_p7, pin_signal: PTE25}
  - {pin_num: D5, peripheral: ADC2, signal: adc2_p6, pin_signal: PTE26}
  - {pin_num: N14, peripheral: SIUL2, signal: 'gpio, 73', pin_signal: PTC9, direction: INPUT}
  - {pin_num: N15, peripheral: SIUL2, signal: 'gpio, 72', pin_signal: PTC8, direction: INPUT}
  - {pin_num: C1, peripheral: LPUART1, signal: lpuart1_rx, pin_signal: PTA19}
  - {pin_num: B1, peripheral: LPUART1, signal: lpuart1_tx, pin_signal: PTA18, direction: OUTPUT}
  - {pin_num: C2, peripheral: LPUART1, signal: lpuart1_rts, pin_signal: PTE16, identifier: ''}
  - {pin_num: D2, peripheral: LPUART1, signal: lpuart1_cts, pin_signal: PTE15, identifier: ''}
 * BE CAREFUL MODIFYING THIS COMMENT - IT IS YAML SETTINGS FOR TOOLS ***********
 */
/* clang-format on */

/* No registers that support TSPC were configured*/

/*==================================================================================================
                                      LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

/*==================================================================================================
                                           LOCAL FUNCTIONS
==================================================================================================*/

/*==================================================================================================
                                           GLOBAL FUNCTIONS
==================================================================================================*/


#ifdef __cplusplus
}
#endif

/** @} */
