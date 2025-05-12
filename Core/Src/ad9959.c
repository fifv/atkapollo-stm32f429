#include "ad9959.h"
#include "spi.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
// Forced IO definitions
driverIO SDIO0 = {AD9959_SDIO0_GPIO_Port, AD9959_SDIO0_Pin};
// driverIO SDIO1 = {SDIO1_GPIO_Port, SDIO1_Pin};
// driverIO SDIO2 = {SDIO2_GPIO_Port, SDIO2_Pin};
// driverIO SDIO3 = {SDIO3_GPIO_Port, SDIO3_Pin};
// driverIO PDC = {PDC_GPIO_Port, PDC_Pin};
driverIO RST = {AD9959_RST_GPIO_Port, AD9959_RST_Pin};
driverIO SCLK = {AD9959_SCLK_GPIO_Port, AD9959_SCLK_Pin};
driverIO CS = {AD9959_CS_GPIO_Port, AD9959_CS_Pin};
driverIO UPDATE = {AD9959_UPDATE_GPIO_Port, AD9959_UPDATE_Pin};
// driverIO PS0 = {PS0_GPIO_Port, PS0_Pin};
// driverIO PS1 = {PS1_GPIO_Port, PS1_Pin};
// driverIO PS2 = {PS2_GPIO_Port, PS2_Pin};
// driverIO PS3 = {PS3_GPIO_Port, PS3_Pin};

uint8_t CSR_DATA0[1] = {0x10}; // Enable CH0
uint8_t CSR_DATA1[1] = {0x20}; // Enable CH1
uint8_t CSR_DATA2[1] = {0x40}; // Enable CH2
uint8_t CSR_DATA3[1] = {0x80}; // Enable CH3

uint8_t CSR_DATA[4] = {0x10, 0x20, 0x40, 0x80}; // Enable CH0,CH1,CH2,CH3

uint8_t FR2_DATA[2] = {0x00, 0x00}; // default Value = 0x0000

/*
uint8_t LSRR_DATA[2] = {0x00, 0x00};            // default Value = 0x----
uint8_t RDW_DATA[4] = {0x00, 0x00, 0x00, 0x00}; // default Value = 0x--------
uint8_t FDW_DATA[4] = {0x00, 0x00, 0x00, 0x00}; // default Value = 0x--------
*/

// uint32_t SinFre[4] = {10000000, 10000000, 200000000, 40000};
uint32_t SinFre[4] = {100, 100, 100, 100};
uint32_t SinAmp[4] = {1023, 1023, 1023, 1023};
// uint32_t SinPhr[4] = {0, 4095, 4095 * 3, 4095 * 2};
uint32_t SinPhr[4] = {0, 0, 0, 0};

/**
 * @brief Initializes the AD9959 module.
 *
 * GPIO need to be initialized before calling this function
 */
void AD9959_Init(void) {
    AD9959_InitIo();
    AD9959_Reset();


    uint8_t FR1_DATA[3] = {0x03, 0x00, 0x00};
    // uint8_t FR1_DATA[3] = {0xD3, 0x00, 0x00}; // 20 frequency doubling
    // uint8_t FR1_DATA[3] = {0x00, 0x00, 0x00};
    AD9959_WriteData(FR1_ADD, FR1_SIZE, FR1_DATA);

    // uint8_t CFR_DATA[3] = {0x00, 0x03, 0x00}; // default Value = 0x000302

    // uint8_t csr_data[] = {0xF0};
    // AD9959_WriteData(CSR_ADD, 1, csr_data); /* select all channels */
    uint8_t CFTW0_DATA[4] = {0};
    AD9959_Freq2Word(400, CFTW0_DATA);
    // AD9959_Freq2Word(1000, CFTW0_DATA);
    // AD9959_Freq2Word(8000, CFTW0_DATA);
    /**
     * 400Hz的情况下PLLx20会严重影响频率准确度
     * 把Charge pump改成11 (150uA) 好像会让频率准一点
     */
    AD9959_WriteData(CFTW0_ADD, CFTW0_SIZE, CFTW0_DATA);
    // uint8_t ACR_DATA[] = {};
    // AD9959_WriteData(ACR_ADD, 3, ACR_DATA);
    // uint8_t CPOW0_DATA[] = {};
    // AD9959_WriteData(CPOW0_ADD, 2, CPOW0_DATA);

    /**
     * 之前用不了好像是这个的问题
     * Amp设1023会直接没反应, 00或者不设就没问题
     * 好像实际问题是上面size给错了
     */
    // uint8_t ACR_DATA[3] = {0x00, 0x10, 0x02}; // default Value = 0x--0000 Rest = 18.91/Iout
    // AD9959_Amp2Word(1023, ACR_DATA);
    // AD9959_WriteData(ACR_ADD, ACR_SIZE, ACR_DATA);


    AD9959_IoUpdate();
}

/**
 * @brief Delays the execution for a specified amount of time.
 *
 * @param length The length of the delay in loop.
 *
 * STM32F429 (180MHz) 上, 实测delay(1)大概是0.6us (1.6MHz)
 */
void AD9959_Delay(volatile uint32_t length) {
    length = length * 12;
    while (length--) {
        (void)length;
    }
}

/**
 * @brief Initializes the IO for AD9959.
 */
void AD9959_InitIo(void) {

    // WRT(PDC, 0);
    WRT(CS, 1);
    WRT(SCLK, 0);
    WRT(UPDATE, 0);
    // WRT(PS0, 0);
    // WRT(PS1, 0);
    // WRT(PS2, 0);
    // WRT(PS3, 0);
    WRT(SDIO0, 0);
    // WRT(SDIO1, 0);
    // WRT(SDIO2, 0);
    // WRT(SDIO3, 0);
}

/**
 * AD9959's RST is pulled-up, so we use open-drain to pull it down
 * if RST is not connected (i.e. pulled-up), AD9959 got reset
 */
void AD9959_Reset(void) {
    WRT(RST, 0);
    AD9959_Delay(1);
    WRT(RST, 1);
    AD9959_Delay(30);
    // HAL_Delay(5);
    WRT(RST, 0);
}

/**
 * @brief Updates the IO state of the AD9959 device.
 *
 * This function is responsible for updating the IO state of the AD9959 device.
 * It triggers the IO update operation to ensure that any pending changes in the
 * control registers are applied to the device.
 */
void AD9959_IoUpdate(void) {
    WRT(UPDATE, 1);
    AD9959_Delay(1);
    WRT(UPDATE, 0);
}

/**
 * @brief Writes data to the AD9959 device.
 *
 * This function writes data to the specified register address of the AD9959 device.
 *
 * By default, it transfer most significant byte and bit first,
 * e.g. 01 0C 6F, 01 is first, 6F is last, with 01[7] first and 6F[0] last
 *
 * @param registerAddress The address of the register to write data to.
 * @param size The number of bytes to write data to.
 * @param registerData Pointer to the data to be written to the registers.
 * @param update Flag indicating whether to update the device after writing data.
 *               Set to 1 to update the device, or 0 to skip the update.
 */
void AD9959_WriteData(uint8_t registerAddress, uint8_t size, uint8_t *registerData) {
    if (false) {
        printf("AD9959_WriteData[%d] = ", size);
        for (int i = 0; i < size; i++) {
            printf("0x%X ", registerData[i]);
        }
        printf("\n");
    }

    // WRT(CS, 0);
    // HAL_SPI_Transmit(&hspi1, registerData, size, 1000);
    // WRT(CS, 1);
    // return;


    /**
     * Write instruction byte (R/W[7] + register address[4:0])
     *
     * See <Figure 43. Single-Bit Serial Mode Write Timing—Clock Stall Low> in datasheet
     * data writing happens on rising edge
     */
    WRT(SCLK, 0);
    WRT(CS, 0);
    uint8_t instructionByte = registerAddress;
    for (uint8_t i = 0; i < 8; i++) {
        WRT(SCLK, 0);
        if (0x80 == (instructionByte & 0x80)) {
            WRT(SDIO0, 1);
        } else {
            WRT(SDIO0, 0);
        }
        WRT(SCLK, 1);
        instructionByte <<= 1;
        // AD9959_Delay(2);
    }

    // WRT(SCLK, 0);
    // Write data
    // 每个字节的数据都是从高位开始传输
    // 第一个传输的字节是最高位的字节
    for (uint8_t dataIndex = 0; dataIndex < size; dataIndex++) {
        uint8_t valueToWrite = registerData[dataIndex];
        for (uint8_t i = 0; i < 8; i++) {
            WRT(SCLK, 0);
            if (0x80 == (valueToWrite & 0x80)) {
                WRT(SDIO0, 1);
            } else {
                WRT(SDIO0, 0);
            }
            WRT(SCLK, 1);
            valueToWrite <<= 1;
            // AD9959_Delay(2);
        }
        WRT(SCLK, 0);
    }
    WRT(CS, 1);
}

/**
 * @brief Writes the frequency value to the specified channel.
 *
 * @param channel The channel number to write the frequency to.(0 to 3)
 * @param freq The frequency value to be written.(1 to 500000000)
 */
void AD9959_SetFrequency(uint8_t channel, uint32_t freq) {
    if (freq > 500000000 || freq < 1) {
        freq = 114514;
        AD9959_ErrorHandler();
    }

    uint8_t CFTW0_DATA[4] = {0x00, 0x00, 0x00, 0x00};
    AD9959_Freq2Word(freq, CFTW0_DATA);
    AD9959_SelectChannel(channel);
    AD9959_WriteData(CFTW0_ADD, 4, CFTW0_DATA); // CTW0 address 0x04.Output CH0 setting frequency
}

/**
 * @brief Writes the amplitude value for a specific channel.
 *
 * @param channel The channel number.(0 to 3)
 * @param Ampli The amplitude value to be written.(0 to 1023)
 */
void AD9959_SetAmplitude(uint8_t channel, uint16_t amplitude) {
    // Ampli的取值在0到1023之间
    if (amplitude > 1023) {
        amplitude = 114;
        AD9959_ErrorHandler();
    }
    uint8_t ACR_DATA[3] = {0x00, 0x00, 0x00}; // default Value = 0x--0000 Rest = 18.91/Iout
    AD9959_Amp2Word(amplitude, ACR_DATA);
    AD9959_SelectChannel(channel);
    AD9959_WriteData(ACR_ADD, 3, ACR_DATA);
}

/**
 * @brief Writes the phase value for a specific channel.
 *
 * @param channel The channel number.(0 to 3)
 * @param phase The phase value(degree) to be written.(0 to 359)
 */
void AD9959_SetPhase(uint8_t channel, uint16_t phase) {
    // Phase_max = 16383
    if (phase > 359) {
        phase = 0;
        AD9959_ErrorHandler();
    }
    uint8_t CPOW0_DATA[2] = {0x00, 0x00};
    AD9959_Phase2Word(phase, CPOW0_DATA);
    AD9959_SelectChannel(channel);
    AD9959_WriteData(CPOW0_ADD, 2, CPOW0_DATA);
}

/**
 * @brief  Select the channel
 * @name  Channel_Select
 * @param  channel
 * @retval None
 */
void AD9959_SelectChannel(uint8_t channel) {
    if (channel > 3) {
        AD9959_ErrorHandler();
    } else {
        AD9959_WriteData(CSR_ADD, 1, CSR_DATA + channel);
    }
}

/**
 * @brief  AD9959 Error handler
 * CAN BE MODIFIED
 * @note
 * @name  AD9959_error
 * @param  None
 * @retval None
 */
void AD9959_ErrorHandler(void) {}

/**
 * @brief Performs a frequency sweep on the AD9959 device.
 *
 * @param channel The channel number to perform the sweep on.
 * @param Start_Freq The starting frequency of the sweep.
 * @param Stop_Freq The ending frequency of the sweep.
 * @param Step The frequency step size for each iteration of the sweep.
 * @param time The duration of each frequency step in microsecond.(1-2048)j
 * @param NO_DWELL
 */
void AD9959_SweepFrequency(
    uint8_t channel, uint32_t Start_Freq, uint32_t Stop_Freq, uint32_t Step, uint32_t time, uint8_t NO_DWELL
) {
    AD9959_SelectChannel(channel);
    // switch (channel) {
    //     case 0:
    //         WRT(PS0, 0);
    //     case 1:
    //         WRT(PS1, 0);
    //     case 2:
    //         WRT(PS2, 0);
    //     case 3:
    //         WRT(PS3, 0);
    // }

    uint8_t CFR_GET[3] = {0x00, 0x00, 0x00};
    AD9959_ReadData(CFR_ADD, 3, CFR_GET);
    uint8_t CFR_DATA_Freq[3] = {CFR_GET[0] | 0x80, CFR_GET[1] | 0x40, CFR_GET[2] | 0x00};
    // Disable no-dwell bit by writing 0 to CFR[13]
    if (NO_DWELL) {
        CFR_DATA_Freq[1] = CFR_DATA_Freq[1] | 0x80;
    }

    uint8_t FR1_DATA_sweep[3] = {0xD3, 0x00, 0x00};
    AD9959_WriteData(CFR_ADD, 3, CFR_DATA_Freq);
    AD9959_WriteData(FR1_ADD, 3, FR1_DATA_sweep);

    uint32_t Start_Freq_word, Stop_Freq_Word, Step_Word;
    uint8_t Time_word;
    Start_Freq_word = (uint32_t)Start_Freq * 8.589934592;
    Stop_Freq_Word = (uint32_t)Stop_Freq * 8.589934592;
    Step_Word = (uint32_t)Step * 8.589934592;
    Time_word = (uint8_t)time / 8.0; // ns

    uint8_t CFTW0_DATA_START[4] = {0x00, 0x00, 0x00, 0x00};
    uint8_t CFTW0_DATA_STOP[4] = {0x00, 0x00, 0x00, 0x00};
    uint8_t RDW_DATA[4] = {0x00, 0x00, 0x00, 0x00};

    CFTW0_DATA_START[3] = (uint8_t)Start_Freq_word;
    CFTW0_DATA_START[2] = (uint8_t)(Start_Freq_word >> 8);
    CFTW0_DATA_START[1] = (uint8_t)(Start_Freq_word >> 16);
    CFTW0_DATA_START[0] = (uint8_t)(Start_Freq_word >> 24);
    AD9959_WriteData(CFTW0_ADD, 4, CFTW0_DATA_START);

    CFTW0_DATA_STOP[3] = (uint8_t)Stop_Freq_Word;
    CFTW0_DATA_STOP[2] = (uint8_t)(Stop_Freq_Word >> 8);
    CFTW0_DATA_STOP[1] = (uint8_t)(Stop_Freq_Word >> 16);
    CFTW0_DATA_STOP[0] = (uint8_t)(Stop_Freq_Word >> 24);
    AD9959_WriteData(CW1, 4, CFTW0_DATA_STOP);

    RDW_DATA[3] = (uint8_t)Step_Word;
    RDW_DATA[2] = (uint8_t)(Step_Word >> 8);
    RDW_DATA[1] = (uint8_t)(Step_Word >> 16);
    RDW_DATA[0] = (uint8_t)(Step_Word >> 24);
    AD9959_WriteData(RDW_ADD, 4, RDW_DATA);

    uint8_t FDW_DATA[4] = {0x00, 0x00, 0x00, 0x00};
    FDW_DATA[3] = (uint8_t)Step_Word;
    FDW_DATA[2] = (uint8_t)(Step_Word >> 8);
    FDW_DATA[1] = (uint8_t)(Step_Word >> 16);
    FDW_DATA[0] = (uint8_t)(Step_Word >> 24);
    AD9959_WriteData(FDW_ADD, 4, FDW_DATA);

    uint8_t LSRR_DATA[2] = {0x00, 0x00};
    LSRR_DATA[1] = (uint8_t)Time_word;
    LSRR_DATA[0] = (uint8_t)Time_word;
    AD9959_WriteData(LSRR_ADD, 2, LSRR_DATA); // UPDATE

    // switch (channel) {
    //     case 0:
    //         WRT(PS0, 1);
    //     case 1:
    //         WRT(PS1, 1);
    //     case 2:
    //         WRT(PS2, 1);
    //     case 3:
    //         WRT(PS3, 1);
    // }
}

uint32_t AD9959_GetFreq(void) {
    uint8_t data[4] = {0};
    AD9959_ReadData(CFTW0_ADD, 4, data);
    int freq = (data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3]) / 8.589934592;
    return freq;
}

uint8_t AD9959_GetAmp(void) {
    uint8_t data[3] = {0};
    AD9959_ReadData(ACR_ADD, 3, data);
    return data[2];
}

/**
 * @param registerAddress only address, the write bit[7] is modifiled for you
 */
void AD9959_ReadData(uint8_t registerAddress, uint8_t size, uint8_t *registerData) {
    // Write address
    WRT(SCLK, 1);
    WRT(CS, 0);
    WRT(SCLK, 0);
    // AD9959_Delay(0x20);
    uint8_t instructionByte = registerAddress | 0x80;
    for (uint8_t i = 0; i < 8; i++) {
        WRT(SCLK, 0);
        if (0x80 == (instructionByte & 0x80)) {
            WRT(SDIO0, 1);
        } else {
            WRT(SDIO0, 0);
        }
        WRT(SCLK, 1);
        instructionByte <<= 1;
        // AD9959_Delay(2);
    }

    // HAL_Delay(100);

    // WRT(SCLK, 1);

    // printf("GET(SDIO0) %d\n", GET(SDIO0));
    // WRT(SCLK, 0);
    // printf("GET(SDIO0) %d\n", GET(SDIO0));
    // Input mode
    GPIO_InitTypeDef GPIO_InitStruct_input = {0};
    GPIO_InitStruct_input.Pin = SDIO0.Pin;
    GPIO_InitStruct_input.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct_input.Pull = GPIO_NOPULL;
    GPIO_InitStruct_input.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(SDIO0.GPIOx, &GPIO_InitStruct_input);
    // printf("GET(SDIO0) %d\n", GET(SDIO0));

    /**
     * this is different from <Figure 46. Single-Bit Serial Mode (2-Wire) Read Timing—Clock Stall High>,
     * which keep SCLK high between INSTRUCTION CYCLE and DATA TRANSFER CYCLE
     * but set this to low here make read works, otherwise read doesn't work properly
     *
     * ???? why, i moved this below HAL_GPIO_Init and it works???
     * seems that the SCLK falling edge here will cause AD9959 write a HIGH on SDIO0
     * if SDIO0 keep push-pull low output, AD9959 failed to pullup SDIO0 cause some error???
     */
    // AD9959_Delay(0x20);
    WRT(SCLK, 0);
    // printf("GET(SDIO0) %d\n", GET(SDIO0));

    // HAL_Delay(100);

    // Read data
    // MSB first
    for (uint8_t registerIndex = 0; registerIndex < size; registerIndex++) {
        uint8_t readValue = 0;
        for (uint8_t i = 0; i < 8; i++) {
            readValue <<= 1;
            /**
             * TODO: seem both rising edge and falling edge read works for CFTW0?
             * both neither works for FR1?
             */
            WRT(SCLK, 1);
            // AD9959_Delay(0x20);
            if (GET(SDIO0) == 1) {
                readValue |= 0x01;
            } else {
                readValue &= 0xFE;
            }
            WRT(SCLK, 0);
            // AD9959_Delay(2);
        }
        // WRT(SCLK, 1); /* cause error */
        // WRT(SCLK, 0);
        registerData[registerIndex] = readValue;
    }
    // WRT(SCLK, 1);
    // AD9959_Delay(0x20);
    WRT(CS, 1);

    GPIO_InitTypeDef GPIO_InitStruct_output = {0};
    GPIO_InitStruct_output.Pin = SDIO0.Pin;
    GPIO_InitStruct_output.Pull = GPIO_PULLDOWN;
    GPIO_InitStruct_output.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct_output.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(SDIO0.GPIOx, &GPIO_InitStruct_output);
}

void AD9959_Stop(void) {
    uint8_t CFR_data[3] = {0};
    AD9959_ReadData(CFTW0_ADD, 3, CFR_data);
    CFR_data[0] = CFR_data[0] | 0x02;
    AD9959_WriteData(CFR_ADD, 3, CFR_data);
}

/**
 * @brief Set the 2fsk object
 *
 * @param channel The channel number to write the frequency to.(0 to 3)
 * @param f_start The start frequency value(Hz) to be written when profile pin is reset.
 * @param f_stop The stop frequency value(Hz) to be written when profile pin is set.
 * @return * void
 */
void AD9959_Set2FSK(uint8_t channel, double f_start, double f_stop) {
    uint8_t f_startWord[4];
    uint8_t f_stopWord[4];
    uint8_t CFR_data[3] = {0x80, 0x23, 0x30}; // none RU/RD
    uint8_t FR_data[3] = {0xD0, 0x00, 0x00};

    AD9959_SelectChannel(channel);

    AD9959_WriteData(FR1_ADD, 3, FR_data);
    AD9959_WriteData(CFR_ADD, 3, CFR_data);

    AD9959_Freq2Word(f_start, f_startWord);
    AD9959_Freq2Word(f_stop, f_stopWord);

    AD9959_WriteData(CFTW0_ADD, 4, f_startWord);
    AD9959_WriteData(CW1, 4, f_stopWord);
}

/**
 * @brief Set the 2ask object
 *
 * @param channel The channel number to write the frequency to.(0 to 3)
 * @param f The frequency value(Hz) to be written.(1 to 500000000)
 * @param A_start The start amplitude value to be written when profile pin is reset.(0 to 1023)
 * @param A_stop The stop amplitude value to be written when profile pin is set.(0 to 1023)
 * @return * void
 */
void AD9959_Set2ASK(uint8_t channel, double f, uint16_t A_start, uint16_t A_stop) {
    uint8_t fWord[4];
    uint8_t A_startWord[3] = {0x00, 0x00, 0x00};
    uint8_t A_stopWord[4] = {0x00, 0x00, 0x00, 0x00};
    uint8_t A_stopWord_temp[3] = {0x00, 0x00, 0x00};

    uint8_t CFR_data[3] = {0x40, 0x03, 0x30};
    uint8_t FR_data[3] = {0xD0, 0x00, 0x00};

    AD9959_Amp2Word(A_start, A_startWord);
    AD9959_Amp2Word(A_stop, A_stopWord_temp);

    // A_stopWord_teep[9:0]->A_stopWord[31:22]
    uint32_t temp = ((uint32_t)(A_stopWord_temp[1] | 0x03)) << 8 | (uint32_t)(A_stopWord_temp[2]);
    temp = temp << 22;
    A_stopWord[0] = (uint8_t)(temp >> 24);
    A_stopWord[1] = (uint8_t)(temp >> 22);

    AD9959_SelectChannel(channel);

    AD9959_WriteData(FR1_ADD, 3, FR_data);
    AD9959_WriteData(CFR_ADD, 3, CFR_data);

    AD9959_WriteData(ACR_ADD, 3, A_startWord);
    AD9959_WriteData(CW1, 4, A_stopWord);

    AD9959_Freq2Word(f, fWord);
    AD9959_WriteData(CFTW0_ADD, 4, fWord);
}

void AD9959_Freq2Word(double f, uint8_t *fWord) {
    // fWord 4 bytes
    uint32_t temp;
    // temp = (uint32_t)f * 8.589934592; // The input frequency factor is divided into four bytes.  8.589934592=(2^32)/500000000
    temp = (uint32_t)f * (pow(2, 32)) / (25000000 /* * 20 */); /* the 20 is from PLL, setting in FR1 */
    fWord[3] = (uint8_t)temp;
    fWord[2] = (uint8_t)(temp >> 8);
    fWord[1] = (uint8_t)(temp >> 16);
    fWord[0] = (uint8_t)(temp >> 24);
}

void AD9959_Amp2Word(uint16_t amp, uint8_t *ampWord) {
    // AWord 3 bytes
    uint16_t temp = (uint16_t)amp | 0x1000; // Enable amplitude multiplier
    ampWord[2] = (uint8_t)temp;
    ampWord[1] = (uint8_t)(temp >> 8);
    ampWord[0] = 0x00;
}

void AD9959_Phase2Word(uint16_t phase, uint8_t *pWord) {
    // PWord 2 bytes
    uint16_t temp = (uint16_t)(45.511111111 * phase); // 360/2^16 = 45.511111111
    pWord[1] = (uint8_t)temp;
    pWord[0] = (uint8_t)(temp >> 8);
}
