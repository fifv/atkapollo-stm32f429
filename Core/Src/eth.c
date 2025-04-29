/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    eth.c
 * @brief   This file provides code for the configuration
 *          of the ETH instances.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "eth.h"
#include "string.h"

ETH_DMADescTypeDef  DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
ETH_DMADescTypeDef  DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */

ETH_TxPacketConfig TxConfig;

/* USER CODE BEGIN 0 */

#include "i2c.h"
#include "usart.h"

uint8_t rx_buffer[2048] = {0};

/* USER CODE END 0 */

ETH_HandleTypeDef heth;

/* ETH init function */
void MX_ETH_Init(void)
{

  /* USER CODE BEGIN ETH_Init 0 */

  /* USER CODE END ETH_Init 0 */

   static uint8_t MACAddr[6];

  /* USER CODE BEGIN ETH_Init 1 */

    /* disable irq stuck this... */
    // __disable_irq();                   // 关闭所有中断，复位过程不能被打断！
    HAL_NVIC_DisableIRQ(ETH_IRQn);
    PCF8574_WriteBit(ETH_RESET_IO, 1); // 硬件复位
    HAL_Delay(100);
    PCF8574_WriteBit(ETH_RESET_IO, 0); // 复位结束
    HAL_Delay(100);
    HAL_NVIC_EnableIRQ(ETH_IRQn);

    // __enable_irq(); // 开启所有中断


  /* USER CODE END ETH_Init 1 */
  heth.Instance = ETH;
  MACAddr[0] = 0x00;
  MACAddr[1] = 0x80;
  MACAddr[2] = 0xE1;
  MACAddr[3] = 0x01;
  MACAddr[4] = 0x00;
  MACAddr[5] = 0x00;
  heth.Init.MACAddr = &MACAddr[0];
  heth.Init.MediaInterface = HAL_ETH_RMII_MODE;
  heth.Init.TxDesc = DMATxDscrTab;
  heth.Init.RxDesc = DMARxDscrTab;
  heth.Init.RxBuffLen = 1524;

  /* USER CODE BEGIN MACADDRESS */

  /* USER CODE END MACADDRESS */

  if (HAL_ETH_Init(&heth) != HAL_OK)
  {
    Error_Handler();
  }

  memset(&TxConfig, 0 , sizeof(ETH_TxPacketConfig));
  TxConfig.Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
  TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
  TxConfig.CRCPadCtrl = ETH_CRC_PAD_INSERT;
  /* USER CODE BEGIN ETH_Init 2 */

  HAL_ETH_Start(&heth);


  /* USER CODE END ETH_Init 2 */

}

void HAL_ETH_MspInit(ETH_HandleTypeDef* ethHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(ethHandle->Instance==ETH)
  {
  /* USER CODE BEGIN ETH_MspInit 0 */

  /* USER CODE END ETH_MspInit 0 */
    /* ETH clock enable */
    __HAL_RCC_ETH_CLK_ENABLE();

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    /**ETH GPIO Configuration
    PC1     ------> ETH_MDC
    PA1     ------> ETH_REF_CLK
    PA2     ------> ETH_MDIO
    PA7     ------> ETH_CRS_DV
    PC4     ------> ETH_RXD0
    PC5     ------> ETH_RXD1
    PB11     ------> ETH_TX_EN
    PG13     ------> ETH_TXD0
    PG14     ------> ETH_TXD1
    */
    GPIO_InitStruct.Pin = GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_11;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_13|GPIO_PIN_14;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /* USER CODE BEGIN ETH_MspInit 1 */

  /* USER CODE END ETH_MspInit 1 */
  }
}

void HAL_ETH_MspDeInit(ETH_HandleTypeDef* ethHandle)
{

  if(ethHandle->Instance==ETH)
  {
  /* USER CODE BEGIN ETH_MspDeInit 0 */

  /* USER CODE END ETH_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_ETH_CLK_DISABLE();

    /**ETH GPIO Configuration
    PC1     ------> ETH_MDC
    PA1     ------> ETH_REF_CLK
    PA2     ------> ETH_MDIO
    PA7     ------> ETH_CRS_DV
    PC4     ------> ETH_RXD0
    PC5     ------> ETH_RXD1
    PB11     ------> ETH_TX_EN
    PG13     ------> ETH_TXD0
    PG14     ------> ETH_TXD1
    */
    HAL_GPIO_DeInit(GPIOC, GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_5);

    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_7);

    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_11);

    HAL_GPIO_DeInit(GPIOG, GPIO_PIN_13|GPIO_PIN_14);

  /* USER CODE BEGIN ETH_MspDeInit 1 */

  /* USER CODE END ETH_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */


// bool get_eth_islinkup(void) {
//     uint32_t value;
//     HAL_ETH_ReadPHYRegister(&heth, 0x00, PHY_BSR, &value);
//     return value & PHY_LINKED_STATUS;
// }
// static void netif_status_callback(struct netif *netif) {
//     printf("netif status changed <%s> %s\n", netif_is_up(netif) ? "up" : "down", ip4addr_ntoa(netif_ip4_addr(netif)));
// }

// static err_t my_netif_output(struct netif *netif, struct pbuf *p) {
//     LINK_STATS_INC(link.xmit);

//     /* Update SNMP stats (only if you use SNMP) */
//     // MIB2_STATS_NETIF_ADD(netif, ifoutoctets, p->tot_len);
//     // int unicast = ((p->payload[0] & 0x01) == 0);
//     // if (unicast) {
//     //     MIB2_STATS_NETIF_INC(netif, ifoutucastpkts);
//     // } else {
//     //     MIB2_STATS_NETIF_INC(netif, ifoutnucastpkts);
//     // }
//     HAL_NVIC_DisableIRQ(ETH_IRQn);

//     /* TODO: Start MAC transmit here */

//     uint8_t mac_send_buffer[1500];
//     ETH_TxPacketConfigTypeDef tx_config = {0};
//     ETH_BufferTypeDef tx_buffer = {0};
//     tx_buffer.len = p->tot_len;
//     tx_buffer.buffer = mac_send_buffer;
//     // tx_config.Length = p->tot_len;
//     tx_config.TxBuffer = &tx_buffer;
//     pbuf_copy_partial(p, mac_send_buffer, p->tot_len, 0);
//     println("link output: p->len = %d, p->tot_len = %d", p->len, p->tot_len);
//     {
//         for (int i = 0; i < p->tot_len; i++) {
//             if (i > 0) {
//                 printf(" ");
//             }
//             printf("%02X", mac_send_buffer[i]);
//         }
//         printf("\n");
//     }
//     HAL_ETH_Transmit(&heth, &tx_config, 1000);
//     // mac_send_buffer[1499] = 0;
//     // println("%s", mac_send_buffer);


//     HAL_NVIC_EnableIRQ(ETH_IRQn);

//     return ERR_OK;
// }
// static err_t my_netif_init(struct netif *netif) {
//     netif->linkoutput = my_netif_output;
//     netif->output = etharp_output;
//     // netif->output_ip6 = ethip6_output;
//     netif->mtu = 1500; /* ATTENTION: Hard-coded */
//     netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_ETHERNET | NETIF_FLAG_IGMP | NETIF_FLAG_MLD6;
//     // MIB2_INIT_NETIF(netif, snmp_ifType_ethernet_csmacd, 100000000);

//     SMEMCPY(netif->hwaddr, heth.Init.MACAddr, ETH_HWADDR_LEN);
//     netif->hwaddr_len = ETH_HWADDR_LEN;

//     return ERR_OK;
// }
// void init_network(struct netif *netif) {

//     lwip_init();

//     netif_add(netif, IP4_ADDR_ANY, IP4_ADDR_ANY, IP4_ADDR_ANY, NULL, my_netif_init, netif_input);
//     netif->name[0] = 'e';
//     netif->name[1] = '0';
//     // netif_create_ip6_linklocal_address(netif, 1);
//     netif_set_status_callback(netif, netif_status_callback);
//     netif_set_default(netif);
//     netif_set_up(netif);

//     /* Start DHCP and HTTPD */
//     dhcp_start(netif);
//     httpd_init();
// }
/**
 * 1. get data from ethernet, then send to lwip
 * 2. call lwip's `sys_check_timeouts()` to
 *      a. let lwip handle its work
 *      b. let lwip send data to ethernet through callback `netif->linkoutput = my_netif_output;`
 */
// void handle_network(struct netif *netif) {
//     static bool prev_islinkup = false;
//     bool current_islinkup = get_eth_islinkup();
//     /* Check link state, e.g. via MDIO communication with PHY */
//     if (current_islinkup != prev_islinkup) {
//         if (current_islinkup) {
//             netif_set_link_up(netif);
//         } else {
//             netif_set_link_down(netif);
//         }
//         prev_islinkup = current_islinkup;
//     }

//     /* TODO: Check for received frames, feed them to lwIP */
//     HAL_NVIC_DisableIRQ(ETH_IRQn);
//     {
//         struct pbuf *p = NULL;

//         do {
//             if (RxAllocStatus == RX_ALLOC_OK) {
//                 HAL_ETH_ReadData(&heth, (void **)&p);
//             }
//             if (p != NULL) {
//                 if (netif->input(p, netif) != ERR_OK) {
//                     pbuf_free(p);
//                 }
//             }
//         } while (p != NULL);
//     }
//     // struct pbuf *p = queue_try_get(&queue);
//     HAL_NVIC_EnableIRQ(ETH_IRQn);

//     // if (p != NULL) {
//     //     LINK_STATS_INC(link.recv);

//     //     /* Update SNMP stats (only if you use SNMP) */
//     //     // MIB2_STATS_NETIF_ADD(netif, ifinoctets, p->tot_len);
//     //     // int unicast = ((p->payload[0] & 0x01) == 0);
//     //     // if (unicast) {
//     //     //     MIB2_STATS_NETIF_INC(netif, ifinucastpkts);
//     //     // } else {
//     //     //     MIB2_STATS_NETIF_INC(netif, ifinnucastpkts);
//     //     // }

//     //     if (netif->input(p, netif) != ERR_OK) {
//     //         pbuf_free(p);
//     //     }
//     // }

//     /* Cyclic lwIP timers check */
//     sys_check_timeouts();

//     /* your application goes here */
// }

void HAL_ETH_RxCpltCallback(ETH_HandleTypeDef *heth) {
    println("eth irq!");
    HAL_ETH_ReadData(heth, rx_buffer);
}

/* USER CODE END 1 */
