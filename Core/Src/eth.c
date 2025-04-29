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

ETH_DMADescTypeDef DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
ETH_DMADescTypeDef DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */

ETH_TxPacketConfig TxConfig;

/* USER CODE BEGIN 0 */

#include "i2c.h"
#include "usart.h"

#include <stdbool.h>
#include <lwip/init.h>
#include <lwip/netif.h>
#include <lwip/dhcp.h>
#include <lwip/pbuf.h>
#include <lwip/memp.h>
#include <lwip/etharp.h>
#include <lwip/timeouts.h>
#include <lwip/apps/httpd.h>

uint8_t rx_buffer[2048] = {0};
struct netif netif;

/* lwip specific */
static uint8_t RxAllocStatus;
struct MyCustomPbuf {
    struct pbuf_custom pbuf_custom;
    uint8_t buff[(ETH_RX_BUF_SIZE + 31) & ~31] __ALIGNED(32);
};
enum RxAllocStatusTypeDef {
    RX_ALLOC_OK = 0x00,
    RX_ALLOC_ERROR = 0x01,
};
#define ETH_RX_BUFFER_CNT 12U
LWIP_MEMPOOL_DECLARE(RX_POOL, ETH_RX_BUFFER_CNT, sizeof(struct MyCustomPbuf), "Zero-copy RX PBUF pool");

/* USER CODE END 0 */

ETH_HandleTypeDef heth;

/* ETH init function */
void MX_ETH_Init(void) {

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

    if (HAL_ETH_Init(&heth) != HAL_OK) {
        Error_Handler();
    }

    memset(&TxConfig, 0, sizeof(ETH_TxPacketConfig));
    TxConfig.Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
    TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
    TxConfig.CRCPadCtrl = ETH_CRC_PAD_INSERT;
    /* USER CODE BEGIN ETH_Init 2 */

    /**
     * lwip's pool must be inited before HAL_ETH_Start
     * as soon as HAL_ETH_Start is called, HAL will call HAL_ETH_RxAllocateCallback,
     * which try to malloc the pool, which cause error
     */
    LWIP_MEMPOOL_INIT(RX_POOL);
    HAL_ETH_Start(&heth);

    init_network(&netif);

    /* USER CODE END ETH_Init 2 */
}

void HAL_ETH_MspInit(ETH_HandleTypeDef *ethHandle) {

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    if (ethHandle->Instance == ETH) {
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
        GPIO_InitStruct.Pin = GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

        GPIO_InitStruct.Pin = GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_7;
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

        GPIO_InitStruct.Pin = GPIO_PIN_13 | GPIO_PIN_14;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
        HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

        /* USER CODE BEGIN ETH_MspInit 1 */

        /* USER CODE END ETH_MspInit 1 */
    }
}

void HAL_ETH_MspDeInit(ETH_HandleTypeDef *ethHandle) {

    if (ethHandle->Instance == ETH) {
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
        HAL_GPIO_DeInit(GPIOC, GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5);

        HAL_GPIO_DeInit(GPIOA, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_7);

        HAL_GPIO_DeInit(GPIOB, GPIO_PIN_11);

        HAL_GPIO_DeInit(GPIOG, GPIO_PIN_13 | GPIO_PIN_14);

        /* USER CODE BEGIN ETH_MspDeInit 1 */

        /* USER CODE END ETH_MspDeInit 1 */
    }
}

/* USER CODE BEGIN 1 */


bool get_eth_islinkup(void) {
    uint32_t value;
    HAL_ETH_ReadPHYRegister(&heth, 0x00, PHY_BSR, &value);
    return value & PHY_LINKED_STATUS;
}
static void netif_status_callback(struct netif *netif) {
    printf("netif status changed <%s> %s\n", netif_is_up(netif) ? "up" : "down", ip4addr_ntoa(netif_ip4_addr(netif)));
}

static err_t my_netif_output(struct netif *netif, struct pbuf *p) {
    (void)netif;

    LINK_STATS_INC(link.xmit);



    /* Start MAC transmit here */
    ETH_BufferTypeDef tx_buffers[ETH_TX_DESC_CNT] = {0};

    ETH_TxPacketConfigTypeDef tx_config = {
        .Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD,
        .ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC,
        .CRCPadCtrl = ETH_CRC_PAD_INSERT,
        .Length = p->tot_len,
        .TxBuffer = &tx_buffers[0],
    };

    uint32_t pbuf_count = 0;
    for (struct pbuf *current_pbuf = p; current_pbuf != NULL; current_pbuf = current_pbuf->next) {
        if (pbuf_count >= ETH_TX_DESC_CNT) {
            return ERR_IF;
        }
        // println("link output: p->len = %d, p->tot_len = %d", current_pbuf->len, p->tot_len);

        tx_buffers[pbuf_count].len = current_pbuf->len;
        // tx_buffer.buffer = mac_send_buffer;
        tx_buffers[pbuf_count].buffer = current_pbuf->payload;

        if (pbuf_count > 0) {
            tx_buffers[pbuf_count - 1].next = &tx_buffers[pbuf_count];
        }
        if (current_pbuf->next == NULL) {
            tx_buffers[pbuf_count].next = NULL;
        }
        pbuf_count++;
    }


    // pbuf_copy_partial(p, mac_send_buffer, p->tot_len, 0);
    {
        println("link output: p->len = %d, p->tot_len = %d", p->len, p->tot_len);
        // for (int i = 0; i < p->tot_len; i++) {
        //     if (i > 0) {
        //         printf(" ");
        //     }
        //     printf("%02X", ((uint8_t *)p->payload)[i]);
        // }
        // printf("\n");
    }
    HAL_ETH_Transmit(&heth, &tx_config, 1000);
    // mac_send_buffer[1499] = 0;
    // println("%s", mac_send_buffer);


    // HAL_NVIC_EnableIRQ(ETH_IRQn);

    return ERR_OK;
}
static err_t my_netif_init(struct netif *netif) {


    netif->linkoutput = my_netif_output;
    netif->output = etharp_output;
    // netif->output_ip6 = ethip6_output;
    netif->mtu = 1500; /* ATTENTION: Hard-coded */
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_ETHERNET | NETIF_FLAG_IGMP | NETIF_FLAG_MLD6;
    // MIB2_INIT_NETIF(netif, snmp_ifType_ethernet_csmacd, 100000000);

    SMEMCPY(netif->hwaddr, heth.Init.MACAddr, ETH_HWADDR_LEN);
    netif->hwaddr_len = ETH_HWADDR_LEN;



    return ERR_OK;
}
void init_network(struct netif *netif) {

    lwip_init();

    ip4_addr_t ipaddr;
    ip4_addr_t netmask;
    ip4_addr_t gw;
    IP4_ADDR(&ipaddr, 192, 168, 1, 32);
    IP4_ADDR(&netmask, 255, 255, 255, 0);
    IP4_ADDR(&gw, 192, 168, 1, 1);

    netif_add(netif, &ipaddr, &netmask, &gw, NULL, my_netif_init, netif_input);
    netif->name[0] = 'e';
    netif->name[1] = '0';
    // netif_create_ip6_linklocal_address(netif, 1);
    netif_set_status_callback(netif, netif_status_callback);
    netif_set_default(netif);
    netif_set_up(netif);

    /* Start DHCP and HTTPD */
    // dhcp_start(netif);
    httpd_init();
}
/**
 * 1. get data from ethernet, then send to lwip
 * 2. call lwip's `sys_check_timeouts()` to
 *      a. let lwip handle its work
 *      b. let lwip send data to ethernet through callback `netif->linkoutput = my_netif_output;`
 */
void handle_network(struct netif *netif) {
    static bool prev_islinkup = false;
    bool current_islinkup = get_eth_islinkup();
    /* Check link state, e.g. via MDIO communication with PHY */
    if (current_islinkup != prev_islinkup) {
        if (current_islinkup) {
            netif_set_link_up(netif);
        } else {
            netif_set_link_down(netif);
        }
        prev_islinkup = current_islinkup;
    }

    /*  Check for received frames, feed them to lwIP */
    // HAL_NVIC_DisableIRQ(ETH_IRQn);

    // int p;
    // HAL_ETH_ReadData(&heth, (void **)&p);
    // if (p != NULL) {
    //     if (netif->input(p, netif) != ERR_OK) {
    //         pbuf_free(p);
    //     }
    // }
    {


        struct pbuf *p = NULL;
        do {
            p = NULL;
            if (RxAllocStatus == RX_ALLOC_OK) {
                HAL_ETH_ReadData(&heth, (void **)&p);
            }


            if (p != NULL) {

                // {
                //     println("netif->input: p->len = %d, p->tot_len = %d", p->len, p->tot_len);
                //     for (int i = 0; i < p->tot_len; i++) {
                //         if (i > 0) {
                //             printf(" ");
                //         }
                //         printf("%02X", ((uint8_t *)p->payload)[i]);
                //     }
                //     printf("\n");
                // }

                if (netif->input(p, netif) != ERR_OK) {
                    pbuf_free(p);
                }
            }
        } while (p != NULL);
    }


    // struct pbuf *p = queue_try_get(&queue);
    // HAL_NVIC_EnableIRQ(ETH_IRQn);

    // if (p != NULL) {
    //     LINK_STATS_INC(link.recv);

    //     /* Update SNMP stats (only if you use SNMP) */
    //     // MIB2_STATS_NETIF_ADD(netif, ifinoctets, p->tot_len);
    //     // int unicast = ((p->payload[0] & 0x01) == 0);
    //     // if (unicast) {
    //     //     MIB2_STATS_NETIF_INC(netif, ifinucastpkts);
    //     // } else {
    //     //     MIB2_STATS_NETIF_INC(netif, ifinnucastpkts);
    //     // }

    //     if (netif->input(p, netif) != ERR_OK) {
    //         pbuf_free(p);
    //     }
    // }

    /* Cyclic lwIP timers check */
    sys_check_timeouts();

    /* your application goes here */
}

void HAL_ETH_RxCpltCallback(ETH_HandleTypeDef *heth) {
    println("eth irq!");
    // HAL_ETH_ReadData(heth, rx_buffer);
}





/* TODO: these input related are copied from CubeMX, rewrite to understand them  */
/**
 * @brief  Custom Rx pbuf free callback
 * @param  pbuf: pbuf to be freed
 * @retval None
 */
void pbuf_free_custom(struct pbuf *p) {
    struct pbuf_custom *custom_pbuf = (struct pbuf_custom *)p;
    LWIP_MEMPOOL_FREE(RX_POOL, custom_pbuf);

    /* If the Rx Buffer Pool was exhausted, signal the ethernetif_input task to
     * call HAL_ETH_GetRxDataBuffer to rebuild the Rx descriptors. */

    if (RxAllocStatus == RX_ALLOC_ERROR) {
        RxAllocStatus = RX_ALLOC_OK;
    }
}
void HAL_ETH_RxAllocateCallback(uint8_t **buff) {
    // pbuf_alloc(pbuf_layer l, u16_t length, pbuf_type type)
    struct pbuf_custom *p = LWIP_MEMPOOL_ALLOC(RX_POOL);
    if (p) {
        /* Get the buff from the struct pbuf address. */
        *buff = (uint8_t *)p + offsetof(struct MyCustomPbuf, buff);
        p->custom_free_function = pbuf_free_custom;
        /* Initialize the struct pbuf.
         * This must be performed whenever a buffer's allocated because it may be
         * changed by lwIP or the app, e.g., pbuf_free decrements ref. */
        pbuf_alloced_custom(PBUF_RAW, 0, PBUF_REF, p, *buff, ETH_RX_BUF_SIZE);
        // println("LWIP_MEMPOOL_ALLOC success");
        RxAllocStatus = RX_ALLOC_OK;
    } else {
        // LWIP_ASSERT("LWIP_ASSERT", false);
        println("LWIP_MEMPOOL_ALLOC error");
        RxAllocStatus = RX_ALLOC_ERROR;
        *buff = NULL;
    }
}
void HAL_ETH_RxLinkCallback(void **pStart, void **pEnd, uint8_t *buff, uint16_t Length) {
    // if (*pStart == NULL) {
    //     pbuf_alloc(PBUF_RAW)
    // }

    // println(">>>>>>>>>>>> HAL_ETH_RxLinkCallback");

    struct pbuf **ppStart = (struct pbuf **)pStart;
    struct pbuf **ppEnd = (struct pbuf **)pEnd;
    struct pbuf *p = NULL;

    /* Get the struct pbuf from the buff address. */
    p = (struct pbuf *)(buff - offsetof(struct MyCustomPbuf, buff));
    p->next = NULL;
    p->tot_len = 0;
    p->len = Length;

    /* Chain the buffer. */
    if (!*ppStart) {
        /* The first buffer of the packet. */
        *ppStart = p;
    } else {
        /* Chain the buffer to the end of the packet. */
        (*ppEnd)->next = p;
    }
    *ppEnd = p;

    /* Update the total length of all the buffers of the chain. Each pbuf in the chain should have its tot_len
     * set to its own length, plus the length of all the following pbufs in the chain. */
    for (p = *ppStart; p != NULL; p = p->next) {
        p->tot_len += Length;
    }
}







/* move from sys_arch.c */
unsigned int lwip_port_rand(void) {
    return rand();
}

uint32_t sys_now(void) {
    return HAL_GetTick();
}


/* USER CODE END 1 */
