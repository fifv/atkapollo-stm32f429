#include "dma2d.h"


typedef struct {
    uint32_t pwidth;     // LCD面板的宽度,固定参数,不随显示方向改变,如果为0,说明没有任何RGB屏接入
    uint32_t pheight;    // LCD面板的高度,固定参数,不随显示方向改变
    uint16_t hsw;        // 水平同步宽度
    uint16_t vsw;        // 垂直同步宽度
    uint16_t hbp;        // 水平后廊
    uint16_t vbp;        // 垂直后廊
    uint16_t hfp;        // 水平前廊
    uint16_t vfp;        // 垂直前廊
    uint8_t activelayer; // 当前层编号:0/1
    uint8_t dir;         // 0,竖屏;1,横屏;
    uint16_t width;      // LCD宽度
    uint16_t height;     // LCD高度
    uint32_t pixsize;    // 每个像素所占字节数
} _ltdc_dev;

// #include "ltdc_.h"
// #include "lcd.h"

// LTDC_HandleTypeDef LTDC_Handler;   // LTDC句柄
// DMA2D_HandleTypeDef DMA2D_Handler; // DMA2D句柄

uint16_t ltdc_lcd_framebuf[800 * 1280] __attribute__((section(".sdram_bss"))); // 定义最大屏分辨率时,LCD所需的帧缓存数组大小

// uint32_t *ltdc_framebuf[2]; // LTDC LCD帧缓存数组指针,必须指向对应大小的内存区域
_ltdc_dev lcdltdc; // 管理LCD LTDC的重要参数

// 打开LCD开关
// lcd_switch:1 打开,0，关闭
// void LTDC_Switch(uint8_t sw) {
//     if (sw == 1) {
//         __HAL_LTDC_ENABLE(&LTDC_Handler);
//     } else if (sw == 0) {
//         __HAL_LTDC_DISABLE(&LTDC_Handler);
//     }
// }

// 开关指定层
// layerx:层号,0,第一层; 1,第二层
// sw:1 打开;0关闭
// void LTDC_Layer_Switch(uint8_t layerx, uint8_t sw) {
//     if (sw == 1) {
//         __HAL_LTDC_LAYER_ENABLE(&LTDC_Handler, layerx);
//     } else if (sw == 0) {
//         __HAL_LTDC_LAYER_DISABLE(&LTDC_Handler, layerx);
//     }
//     __HAL_LTDC_RELOAD_CONFIG(&LTDC_Handler);
// }

// 选择层
// layerx:层号;0,第一层;1,第二层;
// void LTDC_Select_Layer(uint8_t layerx) {
//     lcdltdc.activelayer = layerx;
// }

// 设置LCD显示方向
// dir:0,竖屏；1,横屏
// void LTDC_Display_Dir(uint8_t dir) {
//     lcdltdc.dir = dir; // 显示方向
//     if (dir == 0)      // 竖屏
//     {
//         lcdltdc.width = lcdltdc.pheight;
//         lcdltdc.height = lcdltdc.pwidth;
//     } else if (dir == 1) // 横屏
//     {
//         lcdltdc.width = lcdltdc.pwidth;
//         lcdltdc.height = lcdltdc.pheight;
//     }
// }

// 画点函数
// x,y:写入坐标
// color:颜色值
void LTDC_Draw_Point(uint16_t x, uint16_t y, uint32_t color) {
    if (lcdltdc.dir) { // 横屏
        *(uint16_t *)((uint32_t)&ltdc_lcd_framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * y + x)) = color;
    } else { // 竖屏
        *(uint16_t *)((uint32_t)&ltdc_lcd_framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y)) = color;
    }
}

// 读点函数
// x,y:读取点的坐标
// 返回值:颜色值
uint32_t LTDC_Read_Point(uint16_t x, uint16_t y) {
    if (lcdltdc.dir) { // 横屏
        return *(uint16_t *)((uint32_t)&ltdc_lcd_framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * y + x));
    } else { // 竖屏
        return *(uint16_t *)((uint32_t)&ltdc_lcd_framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * (lcdltdc.pheight - x - 1) + y));
    }
}

// LTDC填充矩形,DMA2D填充
//(sx,sy),(ex,ey):填充矩形对角坐标,区域大小为:(ex-sx+1)*(ey-sy+1)
// color:要填充的颜色
// 有时候需要频繁的调用填充函数，所以为了速度，填充函数采用寄存器版本，
// 不过下面有对应的库函数版本的代码。
void LTDC_Fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color) {
    uint32_t psx, psy, pex, pey; // 以LCD面板为基准的坐标系,不随横竖屏变化而变化
    uint32_t timeout = 0;
    uint16_t offline;
    uint32_t addr;
    // 坐标系转换
    if (lcdltdc.dir) { // 横屏
        psx = sx;
        psy = sy;
        pex = ex;
        pey = ey;
    } else { // 竖屏
        psx = sy;
        psy = lcdltdc.pheight - ex - 1;
        pex = ey;
        pey = lcdltdc.pheight - sx - 1;
    }
    offline = lcdltdc.pwidth - (pex - psx + 1);
    addr = ((uint32_t)&ltdc_lcd_framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * psy + psx));
    __HAL_RCC_DMA2D_CLK_ENABLE();          // 使能DM2D时钟
    DMA2D->CR &= ~(DMA2D_CR_START);        // 先停止DMA2D
    DMA2D->CR = DMA2D_R2M;                 // 寄存器到存储器模式
    DMA2D->OPFCCR = hdma2d.Init.ColorMode; // 设置颜色格式
    DMA2D->OOR = offline;                  // 设置行偏移

    DMA2D->OMAR = addr;                                     // 输出存储器地址
    DMA2D->NLR = (pey - psy + 1) | ((pex - psx + 1) << 16); // 设定行数寄存器
    DMA2D->OCOLR = color;                                   // 设定输出颜色寄存器
    DMA2D->CR |= DMA2D_CR_START;                            // 启动DMA2D
    while ((DMA2D->ISR & (DMA2D_FLAG_TC)) == 0)             // 等待传输完成
    {
        timeout++;
        if (timeout > 0X1FFFFF) {
            break; // 超时退出
        }
    }
    DMA2D->IFCR |= DMA2D_FLAG_TC; // 清除传输完成标志
}

// 在指定区域内填充指定颜色块,DMA2D填充
// 此函数仅支持uint16_t,RGB565格式的颜色数组填充.
//(sx,sy),(ex,ey):填充矩形对角坐标,区域大小为:(ex-sx+1)*(ey-sy+1)
// 注意:sx,ex,不能大于lcddev.width-1;sy,ey,不能大于lcddev.height-1!!!
// color:要填充的颜色数组首地址
void LTDC_Color_Fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color) {
    uint32_t psx, psy, pex, pey; // 以LCD面板为基准的坐标系,不随横竖屏变化而变化
    uint32_t timeout = 0;
    uint16_t offline;
    uint32_t addr;
    // 坐标系转换
    if (lcdltdc.dir) { // 横屏
        psx = sx;
        psy = sy;
        pex = ex;
        pey = ey;
    } else { // 竖屏
        psx = sy;
        psy = lcdltdc.pheight - ex - 1;
        pex = ey;
        pey = lcdltdc.pheight - sx - 1;
    }
    offline = lcdltdc.pwidth - (pex - psx + 1);
    addr = ((uint32_t)&ltdc_lcd_framebuf + lcdltdc.pixsize * (lcdltdc.pwidth * psy + psx));
    __HAL_RCC_DMA2D_CLK_ENABLE();           // 使能DM2D时钟
    DMA2D->CR &= ~(DMA2D_CR_START);         // 先停止DMA2D
    DMA2D->CR = DMA2D_M2M;                  // 存储器到存储器模式
    DMA2D->FGPFCCR = hdma2d.Init.ColorMode; // 设置颜色格式
    DMA2D->FGOR = 0;                        // 前景层行偏移为0
    DMA2D->OOR = offline;                   // 设置行偏移

    DMA2D->FGMAR = (uint32_t)color;                         // 源地址
    DMA2D->OMAR = addr;                                     // 输出存储器地址
    DMA2D->NLR = (pey - psy + 1) | ((pex - psx + 1) << 16); // 设定行数寄存器
    DMA2D->CR |= DMA2D_CR_START;                            // 启动DMA2D
    while ((DMA2D->ISR & (DMA2D_FLAG_TC)) == 0)             // 等待传输完成
    {
        timeout++;
        if (timeout > 0X1FFFFF) {
            break; // 超时退出
        }
    }
    DMA2D->IFCR |= DMA2D_FLAG_TC; // 清除传输完成标志
}

// LCD清屏
// color:颜色值
void LTDC_Clear(uint32_t color) {
    LTDC_Fill(0, 0, lcdltdc.width - 1, lcdltdc.height - 1, color);
}

// LTDC时钟(Fdclk)设置函数
// Fvco=Fin*pllsain;
// Fdclk=Fvco/pllsair/2*2^pllsaidivr=Fin*pllsain/pllsair/2*2^pllsaidivr;

// Fvco:VCO频率
// Fin:输入时钟频率一般为1Mhz(来自系统时钟PLLM分频后的时钟,见时钟树图)
// pllsain:SAI时钟倍频系数N,取值范围:50~432.
// pllsair:SAI时钟的分频系数R,取值范围:2~7
// pllsaidivr:LCD时钟分频系数,取值范围:RCC_PLLSAIDIVR_2/4/8/16,对应分频2~16
// 假设:外部晶振为25M,pllm=25的时候,Fin=1Mhz.
// 例如:要得到20M的LTDC时钟,则可以设置:pllsain=400,pllsair=5,pllsaidivr=RCC_PLLSAIDIVR_4
// Fdclk=1*400/5/4=400/20=20Mhz
// 返回值:0,成功;1,失败。
// uint8_t LTDC_Clk_Set(uint32_t pllsain, uint32_t pllsair, uint32_t pllsaidivr) {
// }

// LTDC,层颜窗口设置,窗口以LCD面板坐标系为基准
// 注意:此函数必须在LTDC_Layer_Parameter_Config之后再设置.
// layerx:层值,0/1.
// sx,sy:起始坐标
// width,height:宽度和高度
// void LTDC_Layer_Window_Config(uint8_t layerx, uint16_t sx, uint16_t sy, uint16_t width, uint16_t height) {
//     HAL_LTDC_SetWindowPosition(&LTDC_Handler, sx, sy, layerx);    // 设置窗口的位置
//     HAL_LTDC_SetWindowSize(&LTDC_Handler, width, height, layerx); // 设置窗口大小
// }

// LTDC,基本参数设置.
// 注意:此函数,必须在LTDC_Layer_Window_Config之前设置.
// layerx:层值,0/1.
// bufaddr:层颜色帧缓存起始地址
// pixformat:颜色格式.0,ARGB8888;1,RGB888;2,RGB565;3,ARGB1555;4,ARGB4444;5,L8;6;AL44;7;AL88
// alpha:层颜色Alpha值,0,全透明;255,不透明
// alpha0:默认颜色Alpha值,0,全透明;255,不透明
// bfac1:混合系数1,4(100),恒定的Alpha;6(101),像素Alpha*恒定Alpha
// bfac2:混合系数2,5(101),恒定的Alpha;7(111),像素Alpha*恒定Alpha
// bkcolor:层默认颜色,32位,低24位有效,RGB888格式
// 返回值:无
// void LTDC_Layer_Parameter_Config(uint8_t layerx, uint32_t bufaddr, uint8_t pixformat, uint8_t alpha, uint8_t alpha0, uint8_t
// bfac1, uint8_t bfac2, uint32_t bkcolor) {
// }

// 读取面板参数
// PG6=R7(M0);PI2=G7(M1);PI7=B7(M2);
// M2:M1:M0
// 0 :0 :0	//4.3寸480*272 RGB屏,ID=0X4342
// 0 :0 :1	//7寸800*480 RGB屏,ID=0X7084
// 0 :1 :0	//7寸1024*600 RGB屏,ID=0X7016
// 0 :1 :1	//7寸1280*800 RGB屏,ID=0X7018
// 1 :0 :0	//4.3寸800*480 RGB屏,ID=0X4384
// 1 :0 :1	//10.1寸1280*800 RGB屏,ID=0X1018
// 返回值:LCD ID:0,非法;其他值,ID;
// uint16_t LTDC_PanelID_Read(void) {
// }
