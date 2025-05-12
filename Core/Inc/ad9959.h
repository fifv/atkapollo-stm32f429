#ifndef __AD9959_H
#define __AD9959_H

#include "main.h"

#define CSR_ADD    0x00 // CSR  Channel Select Register(通道选择寄存器)                   1 Bytes
#define FR1_ADD    0x01 // FR1  Function Register 1(功能寄存器1)                         3 Bytes
#define FR2_ADD    0x02 // FR2  Function Register 2(功能寄存器2)                         2 Bytes
#define CFR_ADD    0x03 // CFR  Channel Function Register(通道功能寄存器)                3 Bytes
#define CFTW0_ADD  0x04 // CFTW0 Channel Frequency Tuning Word 0(通道频率转换字寄存器)    4 Bytes
#define CPOW0_ADD  0x05 // CPW0 Channel Phase Offset Word 0(通道相位转换字寄存器)         2 Bytes
#define ACR_ADD    0x06 // ACR  Amplitude Control Register(幅度控制寄存器)               3 Bytes
#define LSRR_ADD   0x07 // LSR  Linear Sweep Ramp Rate(通道线性扫描寄存器)                2 Bytes
#define RDW_ADD    0x08 // RDW  LSR Rising Delta Word(通道线性向上扫描寄存器)             4 Bytes
#define FDW_ADD    0x09 // FDW  LSR Falling Delta Word(通道线性向下扫描寄存器)            4 Bytes
#define CW1        0x0A // CW1  Channel Word 1(通道字寄存器1)                            4 Bytes
#define CW2        0x0B // CW2  Channel Word 2(通道字寄存器2)                            4 Bytes
#define CW3        0x0C // CW3  Channel Word 3(通道字寄存器3)                            4 Bytes
#define CW4        0x0D // CW4  Channel Word 4(通道字寄存器4)                            4 Bytes

#define FR1_SIZE   3U
#define CFTW0_SIZE 4U
#define CSR_SIZE   1U
#define ACR_SIZE   3U

typedef struct {
    GPIO_TypeDef *GPIOx;
    uint32_t Pin;
} driverIO;

extern driverIO SDIO0;
// extern driverIO SDIO1;
// extern driverIO SDIO2;
// extern driverIO SDIO3;
// extern driverIO PDC;
extern driverIO RST;
extern driverIO SCLK;
extern driverIO CS;
extern driverIO UPDATE;
// extern driverIO PS0;
// extern driverIO PS1;
// extern driverIO PS2;
// extern driverIO PS3;

// AD9959 IO Operation
// IO must be a driverIO struct, VAL must be 0 or 1
#define WRT(IO, VAL) HAL_GPIO_WritePin(IO.GPIOx, IO.Pin, (VAL) ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define GET(IO)      HAL_GPIO_ReadPin(IO.GPIOx, IO.Pin)

void AD9959_Init(void);
void AD9959_Delay(uint32_t length);
void AD9959_InitIo(void);
void AD9959_Reset(void);
void AD9959_IoUpdate(void);
void AD9959_WriteData(uint8_t registerAddress, uint8_t size, uint8_t *registerData);
void AD9959_ReadData(uint8_t registerAddress, uint8_t size, uint8_t *registerData);
void AD9959_SetFrequency(uint8_t Channel, uint32_t Freq);
void AD9959_SetAmplitude(uint8_t Channel, uint16_t Ampli);
void AD9959_SetPhase(uint8_t Channel, uint16_t Phase);

uint32_t AD9959_GetFreq(void);
uint8_t AD9959_GetAmp(void);
void AD9959_SweepFrequency(
    uint8_t Channel, uint32_t Start_Freq, uint32_t Stop_Freq, uint32_t Step, uint32_t time, uint8_t NO_DWELL
);
void AD9959_SelectChannel(uint8_t Channel);
void AD9959_Stop(void);
void AD9959_ErrorHandler(void);
void AD9959_Set2FSK(uint8_t Channel, double f_start, double f_stop);
void AD9959_Set2ASK(uint8_t Channel, double f, uint16_t A_start, uint16_t A_stop);
void AD9959_Freq2Word(double f, uint8_t *fWord);
void AD9959_Amp2Word(uint16_t A, uint8_t *AWord);
void AD9959_Phase2Word(uint16_t Phase, uint8_t *PWord);
#endif
