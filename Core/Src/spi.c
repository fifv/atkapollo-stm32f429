/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    spi.c
 * @brief   This file provides code for the configuration
 *          of the SPI instances.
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
#include "spi.h"

/* USER CODE BEGIN 0 */
void println(const char *format, ...);
enum W25X_COMMAND {
    W25X_WriteEnable = 0x06,
    W25X_WriteDisable = 0x04,
    W25X_ReadStatusReg1 = 0x05,
    W25X_ReadStatusReg2 = 0x35,
    W25X_ReadStatusReg3 = 0x15,
    W25X_WriteStatusReg1 = 0x01,
    W25X_WriteStatusReg2 = 0x31,
    W25X_WriteStatusReg3 = 0x11,
    W25X_ReadData = 0x03,
    W25X_FastReadData = 0x0B,
    W25X_FastReadDual = 0x3B,
    W25X_PageProgram = 0x02,
    W25X_BlockErase = 0xD8,
    W25X_SectorErase = 0x20,
    W25X_ChipErase = 0xC7,
    W25X_PowerDown = 0xB9,
    W25X_ReleasePowerDown = 0xAB,
    W25X_DeviceID = 0xAB,
    W25X_ManufactDeviceID = 0x90,
    W25X_JedecDeviceID = 0x9F,
    W25X_Enable4ByteAddr = 0xB7,
    W25X_Exit4ByteAddr = 0xE9,
};

static uint8_t FLASH_ReadWriteByte(uint8_t tx_data) {
    uint8_t rx_data;
    HAL_SPI_TransmitReceive(&hspi5, &tx_data, &rx_data, 1, 1000);
    return rx_data; // 返回收到的数据
}
static void FLASH_SendAddress(uint32_t address) {
    uint8_t address_data[] = {
        address >> 24,
        address >> 16,
        address >> 8,
        address >> 0,
    };
    HAL_SPI_Transmit(&hspi5, address_data, 4, 1000);
}

// 读取W25Q256的状态寄存器，W25Q256一共有3个状态寄存器
// 状态寄存器1：
// BIT7  6   5   4   3   2   1   0
// SPR   RV  TB BP2 BP1 BP0 WEL BUSY
// SPR:默认0,状态寄存器保护位,配合WP使用
// TB,BP2,BP1,BP0:FLASH区域写保护设置
// WEL:写使能锁定
// BUSY:忙标记位(1,忙;0,空闲)
// 默认:0x00
// 状态寄存器2：
// BIT7  6   5   4   3   2   1   0
// SUS   CMP LB3 LB2 LB1 (R) QE  SRP1
// 状态寄存器3：
// BIT7      6    5    4   3   2   1   0
// HOLD/RST  DRV1 DRV0 (R) (R) WPS ADP ADS
// regno:状态寄存器号，范:1~3
// 返回值:状态寄存器值
uint8_t W25Q256_ReadSR(uint8_t regno) {
    uint8_t byte = 0, command = 0;
    switch (regno) {
        case 1:
            command = W25X_ReadStatusReg1; // 读状态寄存器1指令
            break;
        case 2:
            command = W25X_ReadStatusReg2; // 读状态寄存器2指令
            break;
        case 3:
            command = W25X_ReadStatusReg3; // 读状态寄存器3指令
            break;
        default:
            command = W25X_ReadStatusReg1;
            break;
    }
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET); // 使能器件
    FLASH_ReadWriteByte(command);                         // 发送读取状态寄存器命令
    byte = FLASH_ReadWriteByte(0Xff);                     // 读取一个字节
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);   // 取消片选
    return byte;
}
// 等待空闲
void W25Q256_Wait_Busy(void) {
    while ((W25Q256_ReadSR(1) & 0x01) == 0x01) {} // 等待BUSY位清空
}
// W25Q256写使能
// 将WEL置位
void W25Q256_Write_Enable(void) {
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET); // 使能器件
    FLASH_ReadWriteByte(W25X_WriteEnable);                // 发送写使能
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);   // 取消片选
}
// SPI在一页(0~65535)内写入少于256个字节的数据
// 在指定地址开始写入最大256字节的数据
// pBuffer:数据存储区
// WriteAddr:开始写入的地址(24bit)
// NumByteToWrite:要写入的字节数(最大256),该数不应该超过该页的剩余字节数!!!
void W25Q256_Write_Page(uint8_t *pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite) {
    uint16_t i;
    /**
     * erase 和 page 前都要enable write
     */
    W25Q256_Write_Enable();                               // SET WEL
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET); // 使能器件
    FLASH_ReadWriteByte(W25X_PageProgram);                // 发送写页命令
    FLASH_SendAddress(WriteAddr);
    for (i = 0; i < NumByteToWrite; i++) {
        FLASH_ReadWriteByte(pBuffer[i]); // 循环写数
    }
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET); // 取消片选
    /* 这里不等会失败 */
    W25Q256_Wait_Busy(); // 等待写入结束
}
// 无检验写SPI FLASH
// 必须确保所写的地址范围内的数据全部为0XFF,否则在非0XFF处写入的数据将失败!
// 具有自动换页功能
// 在指定地址开始写入指定长度的数据,但是要确保地址不越界!
// pBuffer:数据存储区
// WriteAddr:开始写入的地址(24bit)
// NumByteToWrite:要写入的字节数(最大65535)
// CHECK OK
void W25Q256_Write_NoCheck(uint8_t *pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite) {
    uint16_t pageremain;
    pageremain = 256 - WriteAddr % 256; // 单页剩余的字节数
    if (NumByteToWrite <= pageremain) {
        pageremain = NumByteToWrite; // 不大于256个字节
    }
    while (1) {
        W25Q256_Write_Page(pBuffer, WriteAddr, pageremain);
        if (NumByteToWrite == pageremain) {
            break; // 写入结束了
        } else     // NumByteToWrite>pageremain
        {
            pBuffer += pageremain;
            WriteAddr += pageremain;

            NumByteToWrite -= pageremain; // 减去已经写入了的字节数
            if (NumByteToWrite > 256) {
                pageremain = 256; // 一次可以写入256个字节
            } else {
                pageremain = NumByteToWrite; // 不够256个字节了
            }
        }
    };
}

/**
 * 这里两个wait不等好像不要紧
 */
// 擦除一个扇区
// Dst_Addr:扇区地址 根据实际容量设置
// 擦除一个扇区的最少时间:150ms
void W25Q256_Erase_Sector(uint32_t sector_index) {
    // 监视falsh擦除情况,测试用
    // printf("fe:%x\r\n",Dst_Addr);
    W25Q256_Write_Enable();                               // SET WEL
    W25Q256_Wait_Busy();                                  /* 好像不wait不要紧 */
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET); // 使能器件
    FLASH_ReadWriteByte(W25X_SectorErase);                // 发送扇区擦除指令
    FLASH_SendAddress(sector_index * 4096);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET); // 取消片选
    W25Q256_Wait_Busy();                                // 等待擦除完成
}

// 读取SPI FLASH
// 在指定地址开始读取指定长度的数据
// pBuffer:数据存储区
// ReadAddr:开始读取的地址(24bit)
// NumByteToRead:要读取的字节数(最大65535)
void W25Q256_Read(uint8_t *pBuffer, uint32_t ReadAddr, uint16_t NumByteToRead) {
    // uint16_t i;
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET); // 使能器件
    FLASH_ReadWriteByte(W25X_ReadData);                   // 发送读取命令
    FLASH_SendAddress(ReadAddr);
    // for (i = 0; i < NumByteToRead; i++) {
    //     pBuffer[i] = FLASH_ReadWriteByte(0XFF); // 循环读数
    // }
    HAL_SPI_Receive(&hspi5, pBuffer, NumByteToRead, 1000);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);
}
// 写SPI FLASH
// 在指定地址开始写入指定长度的数据
// 该函数带擦除操作!
// pBuffer:数据存储区
// WriteAddr:开始写入的地址(24bit)
// NumByteToWrite:要写入的字节数(最大65535)
uint8_t W25Q256_BUFFER[4096];
void W25Q256_Write(uint8_t *pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite) {
    uint16_t remain_bytes_in_sector;
    uint8_t *W25Q256_BUF = W25Q256_BUFFER;
    uint32_t sector_index = WriteAddr / 4096;     // 扇区地址
    uint16_t offset_in_sector = WriteAddr % 4096; // 在扇区内的偏移
    remain_bytes_in_sector = 4096 - offset_in_sector;          // 扇区剩余空间大小
    // printf("ad:%X,nb:%X\r\n",WriteAddr,NumByteToWrite);//测试用
    if (NumByteToWrite <= remain_bytes_in_sector) {
        remain_bytes_in_sector = NumByteToWrite; // 不大于4096个字节
    }
    while (1) {
        W25Q256_Read(W25Q256_BUF, sector_index * 4096, 4096); // 读出整个扇区的内容
        uint16_t i;
        for (i = 0; i < remain_bytes_in_sector; i++) // 校验数据
        {
            if (W25Q256_BUF[offset_in_sector + i] != 0XFF) {
                break; // 需要擦除
            }
        }
        if (i < remain_bytes_in_sector) { // 需要擦除
            println("erase sector %d", sector_index);
            W25Q256_Erase_Sector(sector_index); // 擦除这个扇区
            for (i = 0; i < remain_bytes_in_sector; i++) {    // 复制
                W25Q256_BUF[i + offset_in_sector] = pBuffer[i];
            }
            W25Q256_Write_NoCheck(W25Q256_BUF, sector_index * 4096, 4096); // 写入整个扇区

        } else {
            println("no need to erase sector %d", sector_index);

            W25Q256_Write_NoCheck(pBuffer, WriteAddr, remain_bytes_in_sector); // 写已经擦除了的,直接写入扇区剩余区间.
        }
        if (NumByteToWrite == remain_bytes_in_sector) {
            break; // 写入结束了
        } else     // 写入未结束
        {
            sector_index++;       // 扇区地址增1
            offset_in_sector = 0; // 偏移位置为0

            pBuffer += remain_bytes_in_sector;        // 指针偏移
            WriteAddr += remain_bytes_in_sector;      // 写地址偏移
            NumByteToWrite -= remain_bytes_in_sector; // 字节数递减
            if (NumByteToWrite > 4096) {
                remain_bytes_in_sector = 4096; // 下一个扇区还是写不完
            } else {
                remain_bytes_in_sector = NumByteToWrite; // 下一个扇区可以写完了
            }
        }
    };
}

/* USER CODE END 0 */

SPI_HandleTypeDef hspi5;

/* SPI5 init function */
void MX_SPI5_Init(void)
{

  /* USER CODE BEGIN SPI5_Init 0 */

  /* USER CODE END SPI5_Init 0 */

  /* USER CODE BEGIN SPI5_Init 1 */

  /* USER CODE END SPI5_Init 1 */
  hspi5.Instance = SPI5;
  hspi5.Init.Mode = SPI_MODE_MASTER;
  hspi5.Init.Direction = SPI_DIRECTION_2LINES;
  hspi5.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi5.Init.CLKPolarity = SPI_POLARITY_HIGH;
  hspi5.Init.CLKPhase = SPI_PHASE_2EDGE;
  hspi5.Init.NSS = SPI_NSS_SOFT;
  hspi5.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi5.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi5.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi5.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi5.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi5) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI5_Init 2 */
    // HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);
    /**
     * 为什么这里要读一byte才能让后续正常用..??
     * 我改了啥为什么又行了?是不是Doc里说的CS要High to Low
     */
    // FLASH_ReadWriteByte(0Xff);
    // if ((W25Q256_ReadSR(3) & 0X01) == 0) { // 读取状态寄存器3，判断地址模式 如果不是4字节地址模式,则进入4字节地址模式
    //     println("switch to 4 bytes mode");
    //     HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET); // 选中
    //     FLASH_ReadWriteByte(W25X_Enable4ByteAddr);            // 发送进入4字节地址模式指令
    //     HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);   // 取消片选
    // }

  /* USER CODE END SPI5_Init 2 */

}

void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(spiHandle->Instance==SPI5)
  {
  /* USER CODE BEGIN SPI5_MspInit 0 */

  /* USER CODE END SPI5_MspInit 0 */
    /* SPI5 clock enable */
    __HAL_RCC_SPI5_CLK_ENABLE();

    __HAL_RCC_GPIOF_CLK_ENABLE();
    /**SPI5 GPIO Configuration
    PF7     ------> SPI5_SCK
    PF8     ------> SPI5_MISO
    PF9     ------> SPI5_MOSI
    */
    GPIO_InitStruct.Pin = GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI5;
    HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /* USER CODE BEGIN SPI5_MspInit 1 */

  /* USER CODE END SPI5_MspInit 1 */
  }
}

void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle)
{

  if(spiHandle->Instance==SPI5)
  {
  /* USER CODE BEGIN SPI5_MspDeInit 0 */

  /* USER CODE END SPI5_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_SPI5_CLK_DISABLE();

    /**SPI5 GPIO Configuration
    PF7     ------> SPI5_SCK
    PF8     ------> SPI5_MISO
    PF9     ------> SPI5_MOSI
    */
    HAL_GPIO_DeInit(GPIOF, GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9);

  /* USER CODE BEGIN SPI5_MspDeInit 1 */

  /* USER CODE END SPI5_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
