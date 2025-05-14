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

#include <math.h>
#include <stdbool.h>

#include "i2c.h"
#include "usart.h"

#include <lwip/init.h>
#include <lwip/netif.h>
#include <lwip/dhcp.h>
#include <lwip/pbuf.h>
#include <lwip/memp.h>
#include <lwip/etharp.h>
#include <lwip/timeouts.h>
#include <lwip/apps/httpd.h>
#include "lwip/tcp.h"

// uint8_t rx_buffer[2048] = {0};
struct netif netif;

/* lwip specific */
static uint8_t g_rx_alloc_status;
struct MyCustomPbuf {
    struct pbuf_custom pbuf_custom;
    /* this syntax is used to round up to a multiple of 32bytes, then also aligned to 32bytes */
    uint8_t buff[(ETH_RX_BUF_SIZE + 31) & ~31] __ALIGNED(32);
};
enum RxAllocStatusTypeDef {
    RX_ALLOC_OK = 0x00,
    RX_ALLOC_ERROR = 0x01,
};
/**
 * large memory consume: 1.5x16 KB
 */
#define ETH_RX_BUFFER_CNT 16U
LWIP_MEMPOOL_DECLARE(RX_POOL, ETH_RX_BUFFER_CNT, sizeof(struct MyCustomPbuf), "Zero-copy RX PBUF pool")

/**
 * For: 反无人机559
 */
enum DroneFrameHeaderCommand : uint32_t {
    DroneFrameHeaderCommand_DetectConfig = 0x11,
    DroneFrameHeaderCommand_DetectResponse = 0x12,
};
struct DroneFrameHeader {
    uint8_t header[4];
    enum DroneFrameHeaderCommand command;
    uint32_t site_id;
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint16_t ms;
    uint32_t data_length;
} __attribute__((packed));

enum EquipmentType : uint8_t {
    EquipmentType_AnWscanS = 1,
    EquipmentType_AnWscanY,
    EquipmentType_AnWscanSV20,
};
struct DroneResponseFrame {
    enum EquipmentType equipment_type;
    char unique_code[36];
    uint8_t data_type;
    double drone_longitude;
    double drone_latitude;
    float drone_height;
    float drone_altitude;
    uint16_t drone_angles;
    uint16_t drone_yaw_angle;
    float drone_speed;
    float drone_frequency;
    float drone_levels;
    uint64_t drone_discovery_time;
    char drone_model[32];
    char drone_sn_code[32];
    char drone_brands[32];
    float drone_bandwidth;
    double flyer_longitude;
    double flyer_latitude;
    uint16_t flyer_angles;
    uint8_t reserved_byte[50];
} __attribute__((packed)); /* avoid padding */

enum DroneConfigRequestFrameEquipmentType : uint8_t {
    DroneConfigRequestFrameEquipmentType_AnWscanS = 0,
    DroneConfigRequestFrameEquipmentType_AnWscanY = 1,
    DroneConfigRequestFrameEquipmentType_AnWscanDV20 = 2,
    DroneConfigRequestFrameEquipmentType_AnWscanDV10 = 3,
    DroneConfigRequestFrameEquipmentType_ANWscanSV20 = 4,
};
struct DroneConfigRequestFrame {
    enum DroneConfigRequestFrameEquipmentType equipment_type;
    uint8_t monitoring_model;
    uint8_t gain;
    bool enable;
    uint8_t reserved[10];
} __attribute__((packed));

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
    // HAL_NVIC_DisableIRQ(ETH_IRQn);
    PCF8574_WriteBit(ETH_RESET_IO, 1); // 硬件复位
    HAL_Delay(15);
    PCF8574_WriteBit(ETH_RESET_IO, 0); // 复位结束
                                       // HAL_Delay(15);
                                       // HAL_NVIC_EnableIRQ(ETH_IRQn);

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


    // init_network(&netif);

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

static err_t my_netif_output(struct netif *netif, struct pbuf *pbuf_to_send) {
    (void)netif;

    LINK_STATS_INC(link.xmit);



    /* Start MAC transmit here */

    /**
     * we need send ETH_TxPacketConfigTypeDef to HAL,
     * which contains a ETH_BufferTypeDef,
     * which is a link list.
     *
     * we also got a link list pbuf from lwip,
     * all what we need to do is construct ETH_BufferTypeDef from pbuf
     */
    ETH_BufferTypeDef tx_buffers[ETH_TX_DESC_CNT] = {0};

    ETH_TxPacketConfigTypeDef tx_config = {
        .Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD,
        .ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC,
        .CRCPadCtrl = ETH_CRC_PAD_INSERT,
        .Length = pbuf_to_send->tot_len,
        .TxBuffer = &tx_buffers[0],
    };

    uint32_t pbuf_count = 0;
    for (struct pbuf *current_pbuf = pbuf_to_send; current_pbuf != NULL; current_pbuf = current_pbuf->next) {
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
        // println("link output: p->len = %d, p->tot_len = %d", p->len, p->tot_len);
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
    /**
     * lwip's pool must be inited before HAL_ETH_Start
     * as soon as HAL_ETH_Start is called, HAL will call HAL_ETH_RxAllocateCallback,
     * which try to malloc the pool, which cause error
     */
    LWIP_MEMPOOL_INIT(RX_POOL);
    HAL_ETH_Start(&heth);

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
    /* check link status */
    static bool prev_islinkup = false;
    static uint32_t prev_check_tick = 0;
    if (HAL_GetTick() - prev_check_tick > 300 || (int32_t)(HAL_GetTick() - prev_check_tick) < 0) {
        prev_check_tick = HAL_GetTick();
        /* slow */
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
    }


    /*  Check for received frames, feed them to lwIP */
    /**
     * here we try to got data from HAL,
     * then send to lwip via netif->input()
     *
     * the main work is done in HAL_ETH_RxLinkCallback()
     * which:
     *      1. prepare a buffer
     *      2. then the caller HAL_ETH_ReadData will start DMA to fill the buffer
     * then after some ugly void ** casting, we got the pbuf
     * now send it to lwip
     *
     * Here the `received_pbuf` from HAL_ETH_ReadData() is assigned in `HAL_ETH_RxLinkCallback`,
     * and a pbuf corresponding to the raw buffer is given,
     * or NULL is ETH didn't get any new data
     * The pbuf is wrapped in `struct MyCustomPbuf`, so theoretically I can use some offset
     * to get the raw buffer. But I don't need to, netif->input only expect a pbuf.
     *
     * In a nutshell, netif->input expect a pbuf, we provide it in `HAL_ETH_RxLinkCallback`
     */
    struct pbuf *received_pbuf = NULL;
    do {
        received_pbuf = NULL;
        if (g_rx_alloc_status == RX_ALLOC_OK) {
            HAL_ETH_ReadData(&heth, (void **)&received_pbuf);
        }
        if (received_pbuf != NULL) {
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

            if (netif->input(received_pbuf, netif) != ERR_OK) {
                pbuf_free(received_pbuf);
            }
        }
    } while (received_pbuf != NULL);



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

/* not used, using polling */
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
void my_custom_pbuf_free(struct pbuf *p) {
    struct pbuf_custom *custom_pbuf = (struct pbuf_custom *)p;
    LWIP_MEMPOOL_FREE(RX_POOL, custom_pbuf);

    /* If the Rx Buffer Pool was exhausted, signal the ethernetif_input task to
     * call HAL_ETH_GetRxDataBuffer to rebuild the Rx descriptors. */

    if (g_rx_alloc_status == RX_ALLOC_ERROR) {
        g_rx_alloc_status = RX_ALLOC_OK;
    }
}
/**
 * this is called as soon as HAL_ETH_Start
 * this seems being called only once
 *
 * here the custom lwip pool RX_POOL is `struct MyCustomPbuf` x12 (declared by LWIP_MEMPOOL_DECLARE at the top of this file)
 * `struct MyCustomPbuf` contains:
 *      1. `struct pbuf_custom`
 *      2. the actual buffer, in size of 1536bytes
 *          - referred by `pbuf_custom.pbuf.payload`
 * STM32's ETH use DMA, and it need some buffer to transfer data from and to,
 * the buffer is allocated by us!
 * Here we don't manually malloc it but let lwip use its mempool to alloc
 * (however I use MEM_LIBC_MALLOC==1 and MEMP_MEM_MALLOC==1 so it use malloc internally)
 *
 *
 */
void HAL_ETH_RxAllocateCallback(uint8_t **output_buffer) {
    // pbuf_alloc(pbuf_layer l, u16_t length, pbuf_type type)
    struct MyCustomPbuf *new_custom_pbuf = LWIP_MEMPOOL_ALLOC(RX_POOL);
    if (new_custom_pbuf) {
        /* Get the buff from the struct pbuf address. */
        // *output_buffer = (uint8_t *)new_custom_pbuf + offsetof(struct MyCustomPbuf, buff);
        *output_buffer = new_custom_pbuf->buff;
        new_custom_pbuf->pbuf_custom.custom_free_function = my_custom_pbuf_free;
        /* Initialize the struct pbuf.
         * This must be performed whenever a buffer's allocated because it may be
         * changed by lwIP or the app, e.g., pbuf_free decrements ref. */
        pbuf_alloced_custom(PBUF_RAW, 0, PBUF_REF, &new_custom_pbuf->pbuf_custom, *output_buffer, ETH_RX_BUF_SIZE);
        // println("LWIP_MEMPOOL_ALLOC success");
        g_rx_alloc_status = RX_ALLOC_OK;
    } else {
        // LWIP_ASSERT("LWIP_ASSERT", false);
        println("LWIP_MEMPOOL_ALLOC error");
        g_rx_alloc_status = RX_ALLOC_ERROR;
        *output_buffer = NULL;
    }
}
/**
 * this is called in HAL_ETH_ReadData()
 * this is required to make HAL_ETH_ReadData() can actually got data,
 * but there is NO documentation AT ALL :(
 *
 * HAL_ETH_ReadData() pass buff and length as input, we need output pStart and pEnd
 * it's still a mystery how these void ** shit work
 *
 * here the *buff is what we gave in HAL_ETH_RxAllocateCallback()
 * so its a raw buffer in size of 1536bytes, allocated by lwip,
 * which is wrapped in `struct MyCustomPbuf`, which contains a pbuf
 */
void HAL_ETH_RxLinkCallback(void **pStart, void **pEnd, uint8_t *buff, uint16_t length) {
    // if (*pStart == NULL) {
    //     pbuf_alloc(PBUF_RAW)
    // }

    // println(">>>>>>>>>>>> HAL_ETH_RxLinkCallback");

    struct pbuf **ppStart = (struct pbuf **)pStart;
    struct pbuf **ppEnd = (struct pbuf **)pEnd;

    /* Get the struct pbuf from the buff address. */
    /**
     * here the buff is address of MyCustomPbuf.buff, subtract some offset to got the wrapper struct MyCustomPbuf
     */
    struct pbuf *pbuf_of_buff = &((struct MyCustomPbuf *)(buff - offsetof(struct MyCustomPbuf, buff)))->pbuf_custom.pbuf;
    pbuf_of_buff->next = NULL;
    pbuf_of_buff->tot_len = 0;
    pbuf_of_buff->len = length;

    /* Chain the buffer. */
    if (!*ppStart) {
        /* The first buffer of the packet. */
        *ppStart = pbuf_of_buff;
    } else {
        /* Chain the buffer to the end of the packet. */
        (*ppEnd)->next = pbuf_of_buff;
    }
    *ppEnd = pbuf_of_buff;

    /* Update the total length of all the buffers of the chain. Each pbuf in the chain should have its tot_len
     * set to its own length, plus the length of all the following pbufs in the chain. */
    for (pbuf_of_buff = *ppStart; pbuf_of_buff != NULL; pbuf_of_buff = pbuf_of_buff->next) {
        pbuf_of_buff->tot_len += length;
    }
}






// static struct tcp_pcb *pcb;
// static bool is_connected = false;
// static bool is_bound = false;

/* move from sys_arch.c, needed by lwip */
unsigned int lwip_port_rand(void) {
    return rand();
}

uint32_t sys_now(void) {
    return HAL_GetTick();
}
enum TcpStatus {
    TCP_NONE = 0,
    TCP_ACCEPTED,
    TCP_RECEIVED,
    TCP_CLOSING,
};
struct TcpContext {
    struct pbuf *tx_pbuf;
    uint32_t tx_written_length;
    uint32_t tx_acked_length;
    uint32_t tx_memerr_count;
    uint32_t retries;
    enum TcpStatus status;
    struct tcp_pcb *pcb;
    bool is_connected;
};

/**
 * to reset a context:
 *      1. clean callbacks
 *      2. close pcb (and it will be freed by lwip)
 *      3. free tx_pbuf
 *      4. set context->is_connected = false; so we need to redo all these when try to use tcp
 */
static void reset_context(struct TcpContext *context) {
    println(">>>>>> `%s()`", __func__);

    if (context != NULL) {
        context->is_connected = false;

        tcp_arg(context->pcb, NULL);
        tcp_sent(context->pcb, NULL);
        tcp_recv(context->pcb, NULL);
        tcp_err(context->pcb, NULL);
        tcp_poll(context->pcb, NULL, 0);

        tcp_close(context->pcb);

        /**
         * BUG NOTES: MEM BUG! set `context->pcb` to NULL then do something!!! lwip error says "double free"
         * seems lwip still try to access `context->pcb` even after i do destory
         */
        // context->pcb = NULL;

        if (context->tx_pbuf) {
            /* free the buffer chain if present */
            pbuf_free(context->tx_pbuf);
        }
        // mem_free(context);
    }
}
/**
 * try to send context.pbuf
 * if succeed, assign pbuf.next to pbuf
 */
static void try_output_data(struct TcpContext *context) {

    /**
     * loop the chain via `current_tx_pbuf`
     */
    err_t prev_write_result = ERR_OK;
    while ((prev_write_result == ERR_OK) &&
           (context->tx_pbuf != NULL) /* && (context->tx_pbuf->len <= tcp_sndbuf(context->pcb)) */) {
        struct pbuf *current_tx_pbuf = context->tx_pbuf;

        const uint32_t writeable_length = tcp_sndbuf(context->pcb) /* / powl(2, context->tx_memerr_count) */;
        for (uint32_t i = 0; i < context->tx_memerr_count; i++) {
            /* just want / 2^x , but math.h increase 7KB... */
            *((uint32_t *)&writeable_length) /= 2;
        }
        if (context->tx_pbuf->len - context->tx_written_length > writeable_length) {
            prev_write_result = tcp_write(
                context->pcb, (uint8_t *)current_tx_pbuf->payload + context->tx_written_length, writeable_length,
                TCP_WRITE_FLAG_COPY
            );
            if (prev_write_result == ERR_OK) {
                println(">>>>>> tcp_write! %d bytes successfully, sndbuf: %d", writeable_length, tcp_sndbuf(context->pcb));
                context->tx_written_length += writeable_length;
                context->tx_memerr_count = 0;
                break;
            } else if (prev_write_result == ERR_MEM) {
                /* we are low on memory, try later / harder, defer to poll */
                context->tx_memerr_count++;
                println("tx_memerr_count %d", context->tx_memerr_count);
                break;
            } else {
                /* other problem ?? */
                println("???????");
                break;
            }
        } else {
        }

        println("context->tx_written_length %d", context->tx_written_length);

        /* enqueue data for transmission */
        prev_write_result = tcp_write(
            context->pcb, (uint8_t *)current_tx_pbuf->payload + context->tx_written_length,
            current_tx_pbuf->len - context->tx_written_length, TCP_WRITE_FLAG_COPY
        );
        println(">>>>>> after tcp_write(), snd_queuelen: %d", context->pcb->snd_queuelen);
        if (prev_write_result == ERR_OK) {
            println(
                ">>>>>> tcp_write %d bytes successfully, sndbuf: %d", current_tx_pbuf->len - context->tx_written_length,
                tcp_sndbuf(context->pcb)
            );

            // u16_t plen = current_tx_pbuf->len;
            /* continue with next pbuf in chain (if any) */
            context->tx_pbuf = current_tx_pbuf->next;
            if (context->tx_pbuf != NULL) {
                /* new reference! */
                pbuf_ref(context->tx_pbuf);
            }
            /* chop first pbuf from chain */
            pbuf_free(current_tx_pbuf);

            context->tx_written_length = 0;
            /* we can read more data now */
        } else if (prev_write_result == ERR_MEM) {
            /* we are low on memory, try later / harder, defer to poll */
            // context->tx_pbuf = current_tx_pbuf;
            context->tx_memerr_count++;
        } else {
            /* other problem ?? */
        }
    }
    /**
     * theoretically
     */
    if (prev_write_result == ERR_OK && (context->pcb->state == ESTABLISHED /* || context->pcb->state == SYN_SENT */)) {
        tcp_output(context->pcb);
    }
    if (context->tx_pbuf != NULL) {
        println(
            ">>>>>> `%s()` stopped, tcp_write(): %s, tx_pbuf->len: %d, tcp_sndbuf: %d", __func__,
            prev_write_result == ERR_OK    ? "OK"
            : prev_write_result == ERR_MEM ? "ERR_MEM"
                                           : "<other err?>",
            context->tx_pbuf->len, tcp_sndbuf(context->pcb)
        );
    }
}

static err_t handle_tcp_connected(void *arg, struct tcp_pcb *tpcb, err_t err) {
    println(">>>>>> `%s()`", __func__);
    struct TcpContext *context = (struct TcpContext *)arg;
    context->status = TCP_ACCEPTED;

    return ERR_OK;
}

static err_t handle_sent(void *arg, struct tcp_pcb *tpcb, u16_t len) {
    if (false) {
        /* output speed test */
        static u8_t data[1460] = {0};
        if (data[0] == 0x00) {
            memset(data, 0x55, sizeof(data));
        }
        while (1) {
            err_t err = tcp_write(tpcb, data, sizeof(data), TCP_WRITE_FLAG_COPY);
            if (err == ERR_OK) {
                // println("sent: %d", sizeof(data));
                // state->bytes_sent += sizeof(data);
            } else if (err == ERR_MEM) {
                // println("Wait for more space (tcp_sent will be called again) %d", tpcb->snd_queuelen);
                break; // Wait for more space (tcp_sent will be called again)
            } else {
                println("???");
                return err;
            }
        }
        tcp_output(tpcb);
        return ERR_OK;
    }

    struct TcpContext *context = (struct TcpContext *)arg;
    println(">>>>>> `%s()` len: %d", __func__, len);

    context->retries = 0;
    if (context->tx_pbuf != NULL) {
        /* still got pbufs to send */
        tcp_sent(tpcb, handle_sent);
        try_output_data(context);
        //   tcpecho_raw_send(tpcb, context);
    } else {
        /* no more pbufs to send */
        if (context->status == TCP_CLOSING) {
            // tcpecho_raw_close(tpcb, context);
        }
    }



    return ERR_OK;
}

static err_t handle_poll(void *arg, struct tcp_pcb *tpcb) {
    struct TcpContext *context = (struct TcpContext *)arg;

    err_t ret_err;
    if (context != NULL) {
        if (context->tx_pbuf != NULL) {
            /* there is a remaining pbuf (chain)  */
            try_output_data(context);
            // tcpecho_raw_send(tpcb, context);
            println(">>>>>> `%s()` OUTPUT", __func__);
        } else {
            /* no remaining pbuf (chain)  */
            /* close tcp connection after sent */
            // context->status = TCP_CLOSING;
            if (context->status == TCP_CLOSING) {
                // some_close(tpcb, context);
                println(">>>>>> `%s()` CLOSING", __func__);

                /**
                 * BUG NOTES: we should delete callback while closing, or lwip may still call poll
                 * and free again
                 */
                reset_context(context);
            }
        }
        ret_err = ERR_OK;
    } else {
        /* nothing to be done */
        tcp_abort(tpcb);
        ret_err = ERR_ABRT;
        println(">>>>>> `%s()` ABORT because context == NULL", __func__);
    }
    return ret_err;
}

/**
 * this is still required on client mode, to receive FIN and close the connection
 */
static err_t handle_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *pbuf, err_t err) {
    println(">>>>>> `%s()` pbuf: %p[%d] %s", __func__, pbuf, pbuf ? pbuf->tot_len : -1, pbuf ? "" : "FIN");
    struct TcpContext *context = (struct TcpContext *)arg;

    /**
     * copied from default handler tcp_recv_null()
     */
    if (pbuf != NULL) {

        if (false) {
            /* print what received */
            for (int i = 0; i < pbuf->tot_len; i++) {
                printf("%c", pbuf_get_at(pbuf, i));
            }
            printf("\n");
        }

        if (false) {
            /* 反无人机559 */
            /* FIXME: big endian or little endian? */
            if (pbuf_get_at(pbuf, 0) == 0xAA && /*  */
                pbuf_get_at(pbuf, 1) == 0xBB && /*  */
                pbuf_get_at(pbuf, 2) == 0xCC && /*  */
                pbuf_get_at(pbuf, 3) == 0xDD) {
                struct DroneFrameHeader header;
                pbuf_copy_partial(pbuf, &header, sizeof(struct DroneFrameHeader), 0);
                if (header.command == DroneFrameHeaderCommand_DetectResponse) {
                    struct DroneResponseFrame response;
                    pbuf_copy_partial(pbuf, &response, sizeof(struct DroneResponseFrame), sizeof(struct DroneFrameHeader));

                    /* TODO: do something according to the response data */
                }
            }
        }

        tcp_recved(context->pcb, pbuf->tot_len);
        pbuf_free(pbuf);
    } else if (pbuf == NULL && err == ERR_OK) {
        /**
         * remote host closed connection (FIN)
         * seems we must close here
         */
        context->status = TCP_CLOSING;
    }
    return ERR_OK;


    err_t ret_err;
    LWIP_ASSERT("arg != NULL", arg != NULL);
    if (pbuf == NULL) {
        /* remote host closed connection */
        context->status = TCP_CLOSING;
        if (context->tx_pbuf == NULL) {
            /* we're done sending, close it */
            // some_close(tpcb, context);
            tcp_close(context->pcb);
            context->pcb = NULL;
            context->is_connected = false;

        } else {
            /* we're not done yet */
            // tcpecho_raw_send(tpcb, context);
        }
        ret_err = ERR_OK;
    } else if (err != ERR_OK) {
        /* cleanup, for unknown reason */
        LWIP_ASSERT("no pbuf expected here", pbuf == NULL);
        ret_err = err;
    } else if (context->status == TCP_ACCEPTED) {
        /* first data chunk in p->payload */
        context->status = TCP_RECEIVED;
        /* store reference to incoming pbuf (chain) */
        context->tx_pbuf = pbuf;
        // tcpecho_raw_send(tpcb, context);
        ret_err = ERR_OK;
    } else if (context->status == TCP_RECEIVED) {
        /* read some more data */
        if (context->tx_pbuf == NULL) {
            context->tx_pbuf = pbuf;
            // tcpecho_raw_send(tpcb, context);
        } else {
            struct pbuf *ptr;

            /* chain pbufs to the end of what we recv'ed previously  */
            ptr = context->tx_pbuf;
            pbuf_cat(ptr, pbuf);
        }
        ret_err = ERR_OK;
    } else {
        /* unknown es->status, trash data  */
        tcp_recved(tpcb, pbuf->tot_len);
        pbuf_free(pbuf);
        ret_err = ERR_OK;
    }
    return ret_err;
}

static void handle_err(void *arg, err_t err) {
    struct TcpContext *context = (struct TcpContext *)arg;
    println(">>>>>> `%s()` : %d %s state: %d ", __func__, err, err == ERR_RST ? "RST" : "", context->pcb->state);

    /**
     * seems ALIENTEK and tcpecho_raw don't do tcp_close pcb here, only free there custom structure
     */


    if (err == ERR_RST) {
        reset_context(context);
        /**
         * close or not seems both work
         * if a pcb is RST'd, seems we can't use that again, lwip will auto deallocate it
         */
    }
    return;


    // some_free(context);
}

/**
 * A big problem:
 * When I send data to target, ip available but port inavailable
 * so got TCP RST. But lwip still consider it connected...
 *
 * Error Handling:
 *      - if remote FIN normally, lwip will call handle_recv with pbuf == NULL
 *      - if remote RST (e.g. port not open), lwip will call handle_err with err == ERR_RST
 *      - if can't connect to remote (e.g. ip address not available), lwip will let tcp_connect return ERR_RTE
 *      -
 *      -
 *
 *
 * Goal (plan A):
 * if connected to target, re-use the pcb to send data
 * if remote closed, set the pcb to NULL so next time we can create a new pcb
 *      i tried re-use a closed pcb with no luck...
 *
 * sending too fast cause stuck:
 *      try to fix:
 *          - increase MEMP_NUM_TCP_SEG TCP_SND_BUF TCP_SND_QUEUELEN
 *          - use SRAM instead of SDRAM
 *      the TCP_SND_QUEUELEN is important. call tcp_write() will increase that.
 *      it may be a bug, when the **queuelen** limit is reached, lwip stuck immediately,
 *      any method is useless unless close the connection
 *      seems that we should manually manage the queue
 *
 *      the tcpecho demo check these before try to tcp_write():
 *          - last tcp_write() didn't return error
 *          - context->tx_pbuf->len <= tcp_sndbuf(context->pcb)
 *              - former is length of data to sent, latter is available space in TCP_SND_BUF
 *              - it's normal that latter one is triggered
 *                  - if not checked, tcp_write() will return ERR_MEM, but won't cause stuck
 *                    as soon as queuelen is healthy
 *
 * design:
 * we use a static context, which live across all app's life
 * so don't free it
 * if server send FIN or RST, we use destory_context() in poll to:
 *      1. close tcp (which invalidate context->pcb)
 *      2. free pbuf
 *      3. clean callback
 *      4. context->is_connected = false (important)
 * if we found `context->is_connected == false` in try_handle_tcp_client()
 * we assign the context->pcb to NULL so that following logic try to create a new pcb
 *
 * Goal (plan B):
 *
 *
 */
static struct TcpContext *context = NULL;
void try_handle_tcp_client(void) {

    static uint32_t count = 0;

    // if (count % 5 == 0) {
    //     is_connected = false;
    //     // is_bound = 0;
    //     if (pcb != NULL) {
    //         tcp_close(pcb);
    //         pcb = NULL;
    //     }
    // }


    /**
     * to use tcp to connect to others as a client
     * 1. tcp_new() then [tcp_bind()] (optional)
     *      - make sure port is not in use, or bind failed
     *      - keep the pcb in static memory, so we can reuse it
     *      - you need to create multiple pcb only if you want to use multiple local ports
     * 2.
     *
     * To disconnect from server and reconnect
     * 1. tcp_close()
     * 2. seems pcb can't be reused after close, and I didn't find a way to release port
     *      so I have to create a new pcb with tcp_new() and tcp_bind() with a different port (use 0 to automatically choose)
     *
     */
    // struct TcpContext *context = NULL;
    // struct TcpContext *context = mem_malloc(sizeof(struct TcpContext));
    /* Initialize context */
    if (context == NULL) {
        context = mem_malloc(sizeof(struct TcpContext));
        if (context == NULL) {
            println("why mem_malloc(context) failed???");
            exit(-1);
        }
        context->is_connected = false;
    }
    // *(int*)0 = 0;/* simple segfault */
    /* Initialize context, part 2, also clean pcb if lost connection */
    if (context->is_connected == false) {
        context->retries = 0;
        context->tx_written_length = 0;
        context->tx_acked_length = 0;
        context->tx_pbuf = NULL;
        context->status = TCP_NONE;

        context->pcb = tcp_new();
        if (context->pcb != NULL) {
            /**
             * bind is optional in client
             */
            // err_t bind_result = tcp_bind(pcb, IP_ADDR_ANY, 0);
            // if (bind_result == ERR_OK) {
            //     println("bind succeeded");
            //     is_bound = true;

            // } else {
            //     // tcp_close(pcb);
            //     // tcp_free(pcb);
            //     println("why bind failed? %d", bind_result);
            //     /* TODO: error handle if bind failed */
            // }



            // struct TcpContext *context = (struct TcpContext *)mem_malloc(sizeof(struct TcpContext));
            tcp_arg(context->pcb, context);
            tcp_recv(context->pcb, handle_recv);
            tcp_err(context->pcb, handle_err);
            tcp_poll(context->pcb, handle_poll, 0);
            tcp_sent(context->pcb, handle_sent);

            /**
             * BUG NOTES: check your cable connected!
             */
            ip4_addr_t ipaddr;
            IP4_ADDR(&ipaddr, 192, 168, 1, 123);
            err_t connect_result = tcp_connect(context->pcb, &ipaddr, 8088, handle_tcp_connected);


            if (connect_result == ERR_OK) {
                println("tcp_connect succeeded");
                context->is_connected = true;
                // tcp_sent(pcb, handle_sent);
            } else {
                println("tcp_connect failed %d", connect_result);
                /**
                 * BUG NOTES: may failed with ip routing error (ERR_RTE), don't forget to free
                 */

                reset_context(context);
                // return;
                // tcp_close(pcb);
            }
        } else {
            println("why tcp_new failed with NULL");

            reset_context(context);

            // tcp_close(context->pcb);
            // mem_free(context);
            // return;
        }
    }

    /* here guaranteed `pcb != NULL` */




    /**
     * after first tcp_connect, state is SYN_SENT
     * followed by two states:
     *      - ESTABLISHED if server respond with ACK SYN
     *      - CLOSED if server respond with RST and we do tcp_close() in handle_error()
     *
     * if server respond with ACK SYN, lwip should become SYN_RCVD, send SYN ACK to server and immediately become ESTABLISHED,
     *
     *
     */
    /**
     * send something if tcp connected successfully
     */
    if (context->is_connected &&
        (context->pcb->state == ESTABLISHED || context->pcb->state == SYN_SENT) /* && context->pcb->snd_queuelen < 4 */) {
        println(">>>>>> pcb state: %d, before tcp_write, pcb->snd_queuelen: %d", context->pcb->state, context->pcb->snd_queuelen);

        // static uint8_t tx_data[1024] = {0};
        // if (tx_data[0] == 0) {
        //     memset(tx_data, '3', 1024);
        // }
        // struct pbuf *p = ;
        /**
         * construct new pbuf which contains data to send
         */
        struct pbuf *new_pbuf = pbuf_alloc(PBUF_TRANSPORT, 18000, PBUF_RAM);
        // new_pbuf->next = NULL;
        memset(new_pbuf->payload, /* rand() */ 0x55, new_pbuf->len);
        if (false) {
            /**
             * stress test, cat as much as possible many pbuf to new_pbuf
             *
             * if memory is full, pbuf_alloc() will return NULL,
             */
            // struct pbuf *p = new_pbuf;
            for (int i = 0; i < 99999; i++) {
                if (new_pbuf->tot_len + 1000 > 7000) {
                    println(">>>>>>>>>>>>>>>>>>>>>>>>>> tot_len too long! prev pbuf len: %d", new_pbuf->tot_len);
                    break;
                }
                /**
                 * PBUF_POOL cause allocate in PBUF_POOL (PBUF_POOL_BUFSIZE)
                 * PBUF_RAM  cause allocate in heap      (MEM_SIZE)
                 *
                 * the doc discouraged using of PBUF_POOL for TX
                 */
                struct pbuf *p = pbuf_alloc(PBUF_TRANSPORT, 1000, PBUF_RAM);
                if (p == NULL) {
                    println(">>>>>>>>>>>>>>>>>>>>>>>>>> pbuf_alloc failed! prev pbuf len: %d", new_pbuf->tot_len);
                    break;
                }
                memset(p->payload, /* rand() */ 0x55, p->len);
                pbuf_cat(new_pbuf, p);
            }
        }
        // struct pbuf *p = context->tx_pbuf;
        // uint32_t current_pbuf_count = 0;
        // while (1) {
        //     if (context->tx_pbuf == NULL) {
        //         context->tx_pbuf = new_pbuf;
        //         break;
        //     }
        //     current_pbuf_count++;
        //     // println(">>>>>> try once");
        //     if (p->next == NULL) {
        //         p->next = new_pbuf;
        //         break;
        //     }
        //     p = p->next;
        // }
        /**
         * concat new pbuf to current chain
         */
        if (context->tx_pbuf == NULL) {
            context->tx_pbuf = new_pbuf;
        } else {
            pbuf_cat(context->tx_pbuf, new_pbuf);
        }

        // {
        //     uint32_t current_pbuf_count = 0;
        //     for (struct pbuf *p = context->tx_pbuf; p != NULL; p = p->next) {
        //         current_pbuf_count++;
        //     }
        //     println(">>>>>> current_pbuf_count: %d snd_queuelen: %d", current_pbuf_count, context->pcb->snd_queuelen);
        // }
        println(">>>>>> current_pbuf_count: %d snd_queuelen: %d", pbuf_clen(context->tx_pbuf), context->pcb->snd_queuelen);


        try_output_data(context);


        // err_t write_result = tcp_write(context.pcb, tx_data, 1024, 0);
        // if (write_result == ERR_OK) {
        //     err_t output_result = tcp_output(context.pcb);
        //     if (output_result == ERR_OK) {
        //         println("output secceeded");
        //         // tcp_close(pcb);
        //     } else {
        //         println("why tcp_output failed? %d", output_result);
        //     }
        // } else {
        //     println("why tcp_write failed? %d", write_result);
        // }
    }
    count++;
}


/* USER CODE END 1 */
