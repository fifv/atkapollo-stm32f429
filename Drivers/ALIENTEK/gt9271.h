#ifndef __GT9271_H
#define __GT9271_H
#include "sys.h"
#include <stdbool.h>
//////////////////////////////////////////////////////////////////////////////////
// 本程序只供学习使用，未经作者许可，不得用于其它任何用途
// ALIENTEK STM32开发板
// 10.1寸电容触摸屏-GT9271 驱动代码
// 正点原子@ALIENTEK
// 技术论坛:www.openedv.com
// 创建日期:2017/6/7
// 版本：V1.0
// 版权所有，盗版必究。
// Copyright(C) 广州市星翼电子科技有限公司 2014-2024
// All rights reserved
//////////////////////////////////////////////////////////////////////////////////

struct TouchStatus {
    bool pressed;
    uint16_t x;
    uint16_t y;
};
HAL_StatusTypeDef GT9271_GetStatus(struct TouchStatus *touchstatus);


// IO操作函数
#define GT9271_RST(n)                                                                                                            \
    (n ? HAL_GPIO_WritePin(GPIOI, GPIO_PIN_8, GPIO_PIN_SET) : HAL_GPIO_WritePin(GPIOI, GPIO_PIN_8, GPIO_PIN_RESET)               \
    )                                                        // GT9147复位引脚
#define GT9271_INT       HAL_GPIO_ReadPin(GPIOH, GPIO_PIN_7) // GT9147中断引脚

// I2C读写命令
#define GT9271_CMD_WR    0X28 // 写命令
#define GT9271_CMD_RD    0X29 // 读命令

// GT9271 部分寄存器定义
#define GT9271_CTRL_REG  0X8040 // GT9271控制寄存器
#define GT9271_CFGS_REG  0X8047 // GT9271配置起始地址寄存器
#define GT9271_CHECK_REG 0X80FF // GT9271校验和寄存器
#define GT9271_PID_REG   0X8140 // GT9271产品ID寄存器

#define GT9271_GSTID_REG 0X814E // GT9271当前检测到的触摸情况
#define GT9271_TP1_REG   0X8150 // 第一个触摸点数据地址
#define GT9271_TP2_REG   0X8158 // 第二个触摸点数据地址
#define GT9271_TP3_REG   0X8160 // 第三个触摸点数据地址
#define GT9271_TP4_REG   0X8168 // 第四个触摸点数据地址
#define GT9271_TP5_REG   0X8170 // 第五个触摸点数据地址
#define GT9271_TP6_REG   0X8178 // 第五个触摸点数据地址
#define GT9271_TP7_REG   0X8180 // 第五个触摸点数据地址
#define GT9271_TP8_REG   0X8188 // 第五个触摸点数据地址
#define GT9271_TP9_REG   0X8190 // 第五个触摸点数据地址
#define GT9271_TP10_REG  0X8198 // 第五个触摸点数据地址


u8 GT9271_Send_Cfg(u8 mode);
u8 GT9271_WR_Reg(u16 reg, u8 *buf, u8 len);
void GT9271_RD_Reg(u16 reg, u8 *buf, u8 len);
u8 GT9271_Init(void);
u8 GT9271_Scan(u8 mode);









#define TP_PRES_DOWN 0x80 // 触屏被按下
#define TP_CATH_PRES 0x40 // 有按键按下了
#define CT_MAX_TOUCH 10   // 电容屏支持的点数,固定为5点

// 触摸屏控制器
typedef struct {
    u16 x[CT_MAX_TOUCH]; // 当前坐标
    u16 y[CT_MAX_TOUCH]; // 电容屏有最多10组坐标,电阻屏则用x[0],y[0]代表:此次扫描时,触屏的坐标,用
                         // x[9],y[9]存储第一次按下时的坐标.
    u16 sta;             // 笔的状态
                         // b15:按下1/松开0;
    // b14:0,没有按键按下;1,有按键按下.
    // b13~b10:保留
    // b9~b0:电容触摸屏按下的点数(0,表示未按下,1表示按下)
    /////////////////////触摸屏校准参数(电容屏不需要校准)//////////////////////
    float xfac;
    float yfac;
    short xoff;
    short yoff;
    // 新增的参数,当触摸屏的左右上下完全颠倒时需要用到.
    // b0:0,竖屏(适合左右为X坐标,上下为Y坐标的TP)
    //    1,横屏(适合左右为Y坐标,上下为X坐标的TP)
    // b1~6:保留.
    // b7:0,电阻屏
    //    1,电容屏
    u8 touchtype;
} _m_tp_dev;

extern _m_tp_dev tp_dev; // 触屏控制器在touch.c里面定义





#endif
