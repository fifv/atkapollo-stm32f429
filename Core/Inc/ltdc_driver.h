#ifndef _LTCD_DRIVER_H_
#define _LTCD_DRIVER_H_

#include <stdint.h>
extern uint16_t ltdc_lcd_framebuf[800 * 1280]; // 定义最大屏分辨率时,LCD所需的帧缓存数组大小
extern uint16_t ltdc_lcd_framebuf2[800 * 1280]; // 定义最大屏分辨率时,LCD所需的帧缓存数组大小
void LTDC_Fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color, uint16_t *framebuffer);
void LTDC_Clear(uint32_t color, uint16_t *framebuffer);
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

extern _ltdc_dev lcdltdc;

#endif /* _LTCD_DRIVER_H_ */
