/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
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
#include "main.h"
#include "dma2d.h"
#include "eth.h"
#include "i2c.h"
#include "ltdc.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <lcd.h>
// #include "ltdc_.h"
#include "ltdc_driver.h"
// #include "sdram.h"
#include <lvgl/lvgl.h>
#include <lvgl/demos/lv_demos.h>
#include <stdio.h>
#include <string.h>
#include "gt9271.h"
#include "gui.h"
#include "ad9959.h"
#include "lwip/apps/lwiperf.h"
// #include "apps/tcpecho_raw/tcpecho_raw.h"


/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */






volatile uint8_t timer_callback_flag = 0;

u8 wttttt[1024] __attribute__((section(".sdram_data")));
struct TheColorRect {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};
void draw_rect(struct TheColorRect *rect, uint16_t *framebuffer) {
    LTDC_Fill(
        rect->x, rect->y, rect->x + rect->width, rect->y + rect->height,
        ((uint16_t)rect->r >> 3 << 11) + ((uint16_t)rect->g >> 2 << 5) + ((uint16_t)rect->b >> 3 << 0), framebuffer
    );
}



void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
    timer_callback_flag = 1;
    if (htim == &htim1) {
        // println("TIM1 tick: %d", HAL_GetTick());
    }
    if (htim == &htim3) {
        // println("rand: %d", rand());
        // println("TIM3 tick: %d", HAL_GetTick());
        // {
        //     uint32_t value;
        //     HAL_ETH_ReadPHYRegister(&heth, 0x00, 31, &value);
        //     println("eth Special 0x%X", (value) );
        //     HAL_ETH_ReadPHYRegister(&heth, 0x00, 0, &value);
        //     println("eth BCR 0x%X", (value) );
        //     HAL_ETH_ReadPHYRegister(&heth, 0x00, 1, &value);
        //     println("eth BSR 0x%X", (value) );
        // }
    }

    // LCD_Clear(WHITE);
}
#define DISPLAY_WIDTH   1280
#define DISPLAY_HEIGHT  800
// #define DISPLAY_WIDTH   800
// #define DISPLAY_HEIGHT  1280
#define BYTES_PER_PIXEL (LV_COLOR_FORMAT_GET_SIZE(LV_COLOR_FORMAT_RGB565)) /* will be 2 for RGB565 */
#define BUFF_SIZE       (DISPLAY_WIDTH * 10 * BYTES_PER_PIXEL)
/* put in RAM is faster than SDRAM, 900ms -> 600ms */
static uint8_t lvgl_buf_1[BUFF_SIZE] /* __attribute__((section(".sdram_bss"))) */;
static uint8_t lvgl_buf_2[BUFF_SIZE] /* __attribute__((section(".sdram_bss"))) */;

/* __WARPGATE__LVGL__ */
static void my_flush_cb_direct(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
    // println("flush, area->x1: %d area->x2: %d area->y1: %d area->y1: %d", area->x1, area->x2, area->y1, area->y1);

    if (lv_display_is_double_buffered(disp) && lv_display_flush_is_last(disp)) {
        println("HAL_LTDC_Reload %p", px_map);
        // HAL_LTDC_SetAddress(&hltdc, (uint32_t)px_map, 0);
        HAL_LTDC_SetAddress_NoReload(&hltdc, (uint32_t)px_map, 0);
        HAL_LTDC_Reload(&hltdc, LTDC_RELOAD_VERTICAL_BLANKING);
    }

    lv_display_flush_ready(disp);
}
static void my_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
    // print("flush, area->x1: %d area->x2: %d area->y1: %d area->y1: %d\n", area->x1, area->x2, area->y1, area->y1);
    // lv_color_t *color_p = (lv_color_t *)px_map;

    uint32_t area_height = area->y2 - area->y1 + 1;
    uint32_t area_width = area->x2 - area->x1 + 1;



    uint16_t *buf16 = (uint16_t *)px_map; /*Let's say it's a 16 bit (RGB565) display*/

    /* Pure implementation */
    // for (int y = area->y1; y <= area->y2; y++) {
    //     for (int x = area->x1; x <= area->x2; x++) {
    //         /* here ltdc_lcd_framebuf is uint16_t*, so addition will move pointer by 2 Bytes */
    //         *(uint16_t *)(ltdc_lcd_framebuf + (DISPLAY_WIDTH * y + x)) = *buf16;
    //         buf16++;
    //     }
    // }

    /* test weird color */
    // for (int y = area->y1; y <= area->y2; y++) {
    //     for (int x = area->x1; x <= area->x2; x++) {
    //         /* here ltdc_lcd_framebuf is uint16_t*, so addition will move pointer by 2 Bytes */
    //         // *((uint8_t *)(ltdc_lcd_framebuf + (DISPLAY_WIDTH * y + x)) + 1) = *(((uint8_t *)buf16) + 1);
    //         // *((uint8_t *)(ltdc_lcd_framebuf + (DISPLAY_WIDTH * y + x))) = *(((uint8_t *)buf16) + 0);
    //         *(uint16_t *)(ltdc_lcd_framebuf + (DISPLAY_WIDTH * y + x)) = *buf16 | 0xFF00;
    //         buf16++;
    //     }
    // }

    /**
     * &ltdc_lcd_framebuf + 1 will move entile array
     * ltdc_lcd_framebuf + 1 will move one element
     *
     */
    /* memcpy ver */
    /**
     * color distorted. seems that memory must write 16bit once, but memcpy writes byte by byte
     * the color is same as only write high-8bits
     */
    // uint32_t area_width = area->x2 - area->x1 + 1;
    // for (int y = area->y1; y <= area->y2; y++) {
    //     memcpy(
    //         (ltdc_lcd_framebuf + (DISPLAY_WIDTH * y + area->x1)), buf16,
    //         area_width * BYTES_PER_PIXEL
    //     );
    //     buf16 += area_width;
    // }

    {
        __HAL_RCC_DMA2D_CLK_ENABLE();
        DMA2D->CR &= ~DMA2D_CR_START;
        DMA2D->CR = DMA2D_M2M;                                                             /* copy memory, must set */
        DMA2D->FGMAR = (uint32_t)buf16;                                                    /* "foreground", the source buffer */
        DMA2D->OMAR = (uint32_t)(ltdc_lcd_framebuf + DISPLAY_WIDTH * area->y1 + area->x1); /* "output" buffer */
        DMA2D->FGOR = 0;                         /* source buffer, = area_width - area_width in pixel  */
        DMA2D->OOR = DISPLAY_WIDTH - area_width; /* output buffer, = screen_width - area_width in pixel  */
        DMA2D->OPFCCR = LTDC_PIXEL_FORMAT_RGB565;
        DMA2D->FGPFCCR = LTDC_PIXEL_FORMAT_RGB565;
        DMA2D->NLR = (uint32_t)(area_width << 16) | (uint16_t)area_height;
        DMA2D->CR |= DMA2D_CR_START;
        /*  */
        // while (DMA2D->CR & DMA2D_CR_START) {}/* both  */
        while ((DMA2D->ISR & (DMA2D_FLAG_TC)) == 0) {}
        DMA2D->IFCR |= DMA2D_FLAG_TC;
    }




    // /* IMPORTANT!!!
    //  * Inform the graphics library that you are ready with the flushing*/
    lv_display_flush_ready(disp);
}

static void my_input_read(lv_indev_t *indev, lv_indev_data_t *data) {
    /**
     * GT9271经常会获取到无效数据
     * 但是每次my_input_read()被lvgl调用,你必须给data赋值, 不然就好像是0
     * 所以如果不赋值, lvgl拿到0会觉得RELEASED了, 导致出现按着连点
     *
     * 目前是用static来保持之前的状态
     */
    static struct TouchStatus touchstatus;

    // for (int i = 0; i < 10; i++) {
    //     if (GT9271_GetStatus(&touchstatus) == HAL_OK) {
    //         break;
    //     }
    // }
    GT9271_GetStatus(&touchstatus);
    println("my_input_read: pressed:<%d> (%d, %d)", touchstatus.pressed, touchstatus.x, touchstatus.y);
    if (touchstatus.pressed) {
        data->point.x = touchstatus.x;
        data->point.y = touchstatus.y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }



    // if ((tp_dev.sta & (1 << 0)) == 1) {
    //     data->point.x = tp_dev.x[0];
    //     data->point.y = tp_dev.y[0];
    //     data->state = LV_INDEV_STATE_PRESSED;
    // } else {
    //     data->state = LV_INDEV_STATE_RELEASED;
    // }
}
static void draw_test(void) {
    LV_FONT_DECLARE(lantingyuan_24);
    /* Change Active Screen's background color */
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x003a57), LV_PART_MAIN);
    lv_obj_set_style_text_color(lv_screen_active(), lv_color_hex(0xffffff), LV_PART_MAIN);

    /* Create a spinner */
    lv_obj_t *spinner = lv_spinner_create(lv_screen_active());
    lv_obj_set_size(spinner, 264, 264);
    lv_obj_align(spinner, LV_ALIGN_CENTER, 0, 0);
    // for (int i = 0; i < 16; i++) {
    //     lv_obj_t *spinner = lv_spinner_create(lv_screen_active());
    //     lv_obj_set_size(spinner, 64, 64);
    //     lv_obj_align(spinner, LV_ALIGN_TOP_LEFT, (i % 4) * 80, (i / 4) * 80);
    //     // println("%d, %d", i * 80, (i / 16) * 80);
    // }

    lv_obj_t *label1 = lv_label_create(lv_screen_active());
    lv_label_set_text(label1, LV_SYMBOL_OK);

    lv_obj_t *label2 = lv_label_create(lv_screen_active());
    lv_label_set_text(label2, "Test English 测试中文");
    lv_obj_align(label2, LV_ALIGN_TOP_LEFT, 0, 20);
    // lv_obj_set_style_text_color(label2, lv_color_hex(0xff0000), LV_PART_MAIN);
    // lv_obj_set_style_text_font(label2, &lv_font_simsun_16_cjk, LV_PART_MAIN);

    /**
     * 合理, 要用static, 你想你想这个function结束后stack就没了
     */
    static lv_style_t my_style;
    lv_style_init(&my_style);
    // lv_style_set_bg_color(&my_style, lv_color_hex(0x115588));
    // lv_style_set_bg_opa(&my_style, LV_OPA_50);
    // lv_style_set_border_width(&my_style, 2);
    // lv_style_set_border_color(&my_style, lv_color_black());
    // lv_style_set_text_font(&my_style, &lv_font_simsun_16_cjk);
    lv_style_set_text_font(&my_style, &lantingyuan_24);
    // lv_style_set_text_color(&my_style, lv_color_hex(0xFF00FF));

    lv_obj_add_style(label2, &my_style, 0);
}

static lv_obj_t *panel;
static lv_obj_t *btn2;
static lv_obj_t *label;
static lv_obj_t *spinner;

static void handle_click(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);

    lv_obj_t *btn = lv_event_get_current_target_obj(e);
    lv_obj_t *label = lv_event_get_user_data(e);

    if (code == LV_EVENT_CLICKED) {
        LV_LOG_USER("Clicked");
    } else if (code == LV_EVENT_VALUE_CHANGED) {
        LV_LOG_USER("Toggled");
        if (lv_obj_has_state(btn, LV_STATE_CHECKED)) {
            lv_label_set_text(label, "停止");
            lv_obj_remove_flag(spinner, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_label_set_text(label, "检测");
            lv_obj_add_flag(spinner, LV_OBJ_FLAG_HIDDEN);
        }
    }
}
static void draw_559_c(void) {
    LV_FONT_DECLARE(lantingyuan_14);
    panel = lv_obj_create(lv_screen_active());
    lv_obj_set_style_shadow_width(panel, 16, 0);
    lv_obj_set_style_shadow_offset_y(panel, 8, 0);
    lv_obj_set_style_shadow_offset_x(panel, 4, 0);
    lv_obj_set_style_shadow_opa(panel, LV_OPA_40, 0);

    lv_obj_set_size(panel, lv_pct(70), lv_pct(90));
    lv_obj_center(panel);
    // lv_obj_set_flex_flow(panel, LV_FLEX_FLOW_COLUMN);
    // lv_obj_set_flex_align(panel, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    btn2 = lv_button_create(panel);
    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_pad_hor(btn2, 32, 0);
    lv_obj_set_style_pad_ver(btn2, 24, 0);
    lv_obj_add_flag(btn2, LV_OBJ_FLAG_CHECKABLE);
    lv_obj_set_height(btn2, LV_SIZE_CONTENT);

    label = lv_label_create(btn2);
    lv_label_set_text(label, "检测");
    lv_obj_set_style_text_font(label, &lantingyuan_14, 0);
    lv_obj_center(label);
    lv_obj_add_event_cb(btn2, handle_click, LV_EVENT_ALL, label);

    spinner = lv_spinner_create(panel);
    lv_obj_set_size(spinner, 16, 16); // Set size of the spinner
    lv_obj_set_style_arc_width(spinner, 2, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(spinner, 2, LV_PART_MAIN);
    lv_obj_align_to(spinner, btn2, LV_ALIGN_OUT_RIGHT_MID, 10, 0); // Align it to the right of the button
    lv_obj_add_flag(spinner, LV_OBJ_FLAG_HIDDEN);
}
static void draw_lvgl(void) {

    lv_init();
    lv_tick_set_cb(HAL_GetTick);


    /* Basic initialization with horizontal and vertical resolution in pixels */
    // lv_display_t *disp = lv_display_create(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    // lv_display_set_flush_cb(disp, my_flush_cb); /* Set a flush callback to draw to the display */
    // lv_display_set_buffers(
    //     disp, lvgl_buf_1, lvgl_buf_2, sizeof(lvgl_buf_1), LV_DISPLAY_RENDER_MODE_PARTIAL
    // ); /* Set an initialized buffer */


    /* Manual direct render. still have flicker */
    // lv_display_t *disp = lv_display_create(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    // lv_display_set_flush_cb(disp, my_flush_cb_direct); /* Set a flush callback to draw to the display */
    // lv_display_set_buffers(
    //     disp, ltdc_lcd_framebuf, ltdc_lcd_framebuf2, sizeof(ltdc_lcd_framebuf), LV_DISPLAY_RENDER_MODE_DIRECT
    // ); /* Set an initialized buffer */

    /**
     * direct 1buffer 快, 但是会闪
     * direct 2buffer 用不了
     * partial 用不了
     *
     * update: 把NVIC开出来就能用 direct double-buffer 了
     * 看起来是st_ltdc会:
     *      HAL_LTDC_RegisterCallback(&hltdc, HAL_LTDC_RELOAD_EVENT_CB_ID, reload_event_callback);
     * 而这个callback会在LTDC的 HAL_LTDC_IRQHandler() 里面被调用
     * 然后会闪, 没想明白具体原理, 发现把CubeMX里面SDRAM的Byte enable开出来就好了
     * 这个好像是控制mask来单独写byte的, 寄存器叫NBL
     *
     */
    lv_display_t *disp = lv_st_ltdc_create_direct((void *)ltdc_lcd_framebuf, (void *)ltdc_lcd_framebuf2, 0);

    // lv_display_t *disp = lv_st_ltdc_create_partial(lvgl_buf_1, lvgl_buf_2, sizeof(lvgl_buf_1), 0);


    /* input */
    {
        /* Create and set up at least one display before you register any input devices. */
        lv_indev_t *indev = lv_indev_create();           /* Create input device connected to Default Display. */
        lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER); /* Touch pad is a pointer-like device. */
        lv_indev_set_read_cb(indev, my_input_read);      /* Set driver function. */
    }


    if (false) {
        // lv_demo_widgets();
        // lv_demo_widgets_start_slideshow();
        // lv_demo_benchmark();
        // lv_demo_stress();
        // lv_demo_scroll();
        lv_demo_music();
    } else {
        draw559();
    }
}

/* try EEPROM(24C02) via I2C */
static void try_i2c_eeprom(void) {
    /* 24C02 device address is 1010000(7bit), the function use high-7bit, so 0xA0==0xA1  */
    uint8_t sent_to_eeprom[128] = {0};
    for (int i = 0; i < 128; i++) {
        sent_to_eeprom[i] = i;
    }
    /* must paging to 8Bytes when writing */
    for (int i = 0; i < 128 / 8; i++) {
        if (HAL_I2C_Mem_Write(&hi2c2, 0xA0, 40 + 8 * i, I2C_MEMADD_SIZE_8BIT, sent_to_eeprom + 8 * i, 8, 1000) == HAL_OK) {

        } else {
            println("HAL_I2C_Mem_Write failed!");
        }
        /* MUST delay after write, seems 1ms is okay */
        HAL_Delay(1);
    }
    /* read doesn't require delay or paging */
    uint8_t got_from_eeprom[128];
    if (HAL_I2C_Mem_Read(&hi2c2, 0xA0, 40, I2C_MEMADD_SIZE_8BIT, got_from_eeprom, 128, 1000) == HAL_OK) {
        // println("i2c got: %s", got_from_eeprom);
    } else {
        println("HAL_I2C_Mem_Read failed!");
    }
    if (memcmp(got_from_eeprom, sent_to_eeprom, 128) == 0) {
        println("Succuessfully read what we wrote");
    } else {
        println("Maybe write failed?");
    }
    // HAL_I2C_Master_Transmit(&hi2c2, 40, (uint8_t *)"123", 4, 1000);
    // HAL_I2C_Master_Receive(&hi2c2, 40, tmp, 4, 1000);
}

static void try_i2c_pcf8574(void) {

    const uint8_t PCF8574_ADDR = 0x40;
    uint8_t tx_data[] = {0xFF};
    if (HAL_I2C_Master_Transmit(&hi2c2, PCF8574_ADDR, tx_data, 1, 1000) == HAL_OK) {}

    HAL_Delay(1);

    uint8_t rx_data[] = {0};
    if (HAL_I2C_Master_Receive(&hi2c2, PCF8574_ADDR, rx_data, 1, 1000) == HAL_OK) {
        println("received from PCF8574: 0x%X", rx_data[0]);
    };

    PCF8574_WriteBit(0, 0);
    HAL_Delay(1000);
    PCF8574_WriteBit(0, 1);
}

static void try_draw_lcd(void) {
    static uint32_t count = 0;
    static struct TheColorRect the_rect = {
        .x = 0,
        .y = 0,
        .width = 50,
        .height = 50,
        .r = 255,
        .g = 255,
        .b = 0,
    };
    static struct TheColorRect the_rect2 = {
        .x = 0,
        .y = 0,
        .width = 50,
        .height = 50,
        .r = 255,
        .g = 255,
        .b = 0,
    };
    static int32_t x_direction = +1;
    static int32_t y_direction = +1;

    {
        // LCD_Clear(WHITE);
        // the_rect.r = 255;
        // the_rect.g = 255;
        // the_rect.b = 255;
        // draw_rect(&the_rect);

        if (the_rect.x + the_rect.width + x_direction >= 800 || the_rect.x + x_direction < 0) {
            x_direction = -x_direction;
        }
        if (the_rect.y + the_rect.height + y_direction >= 1280 || the_rect.y + y_direction < 0) {
            y_direction = -y_direction;
        }

        the_rect.x += x_direction;
        the_rect.y += y_direction;
        /**
         * 这个对了!
         * 期望的是0~255~0~255
         * 用abs的话要提供-255~0~255~0
         * 所以周期是511
         */
        the_rect.r = abs((int)count % 511 - 255);
        the_rect.g = abs(((int)count + 255) % 511 - 255);
        the_rect.b = 255;
        draw_rect(&the_rect, ltdc_lcd_framebuf);
    }
    {
        the_rect2.x = 800 - the_rect.x - the_rect.width;
        the_rect2.y = 1280 - the_rect.y - the_rect.height;
        the_rect2.r = abs((int)count % 511 - 255);
        the_rect2.g = 255;
        the_rect2.b = abs(((int)count + 255) % 511 - 255);
        draw_rect(&the_rect2, ltdc_lcd_framebuf2);
    }
    count++;
}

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
uint8_t FLASH_ReadWriteByte(uint8_t tx_data) {
    uint8_t rx_data;
    HAL_SPI_TransmitReceive(&hspi5, &tx_data, &rx_data, 1, 1000);
    return rx_data; // 返回收到的数据
}
void FLASH_SendAddress(uint32_t address) {
    uint8_t address_data[] = {
        address >> 24,
        address >> 16,
        address >> 8,
        address >> 0,
    };
    HAL_SPI_Transmit(&hspi5, address_data, 4, 1000);
}
/* wait for writing, 等待BUSY位清空 */
void FLASH_WaitForBusy(void) {
    /* wait for writing, 等待BUSY位清空 */
    while (true) {
        HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET); // 使能器件
        FLASH_ReadWriteByte(W25X_ReadStatusReg1);             // 发送读取状态寄存器命令
        const bool busy = (FLASH_ReadWriteByte(0Xff) & 0x01) == 0x01;
        HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET); // 取消片选
        if (!busy) {
            break;
        }
    }
}

#define SELECT_SPI(code)                                                                                                         \
    do {                                                                                                                         \
        HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET);                                                                    \
        code HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);                                                                 \
    } while (0);


void try_spi_flash(void) {
    /**
     * Notes:
     * 1. minimal write unit is page (256 Bytes), minimal erase unit is sector (4096 Bytes)
     * 2. must erase sector before write, write to non-0xFF cause failure
     * 3. write will be disabled after program/erase, don't forget to enable write
     * 4. after write/erase, must wait the status register not BUSY before start reading
     */
    uint32_t address_to_test = 4096;

    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET);
    FLASH_ReadWriteByte(W25X_Enable4ByteAddr);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);

    /* 1. erase sector, required, otherwise write will failed if sector is not 0xFF */
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET);
    FLASH_ReadWriteByte(W25X_WriteEnable);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);

    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET); // 使能器件
    FLASH_ReadWriteByte(W25X_SectorErase);                // 发送扇区擦除指令
    FLASH_SendAddress(address_to_test / 4096 * 4096);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET); // 取消片选

    FLASH_WaitForBusy();

    /* 2. write */
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET);
    FLASH_ReadWriteByte(W25X_WriteEnable);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);

    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET);
    FLASH_ReadWriteByte(W25X_PageProgram);
    FLASH_SendAddress(address_to_test);
    HAL_SPI_Transmit(&hspi5, (uint8_t *)"1sddf", 7, 1000);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);

    FLASH_WaitForBusy();

    /* 3. read */
    uint8_t rx_data[128] = "NULLNULLNULLNULL";
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET);
    FLASH_ReadWriteByte(W25X_ReadData);
    FLASH_SendAddress(address_to_test);
    HAL_SPI_Receive(&hspi5, rx_data, 7, 1000);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);

    HAL_Delay(100);

    println("SPI received: %s", rx_data);
}
void try_spi_flash2(void) {
    uint8_t rx_data[128] = "NULLNULLNULLNULL";
    W25Q256_Write((uint8_t *)"13ff2", 0x123, 7);
    // HAL_Delay(100);
    W25Q256_Read(rx_data, 0x123, 7);
    println("SPI received: %s", rx_data);
}
void try_ethernet_arp(void) {
    if (HAL_GetTick() == 3000) {
        static int done = 0;
        if (done == 0) {
            println("construct ARP");
            uint8_t buffer[] = {
                // 0x30, 0x43, 0xD7, 0xEF, 0xAA, 0xF9, /*  */
                0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,                         /*  */
                0x00, 0x80, 0xE1, 0x01, 0x00, 0x00,                         /*  */
                0x08, 0x06, 0x00, 0x01, 0x08, 0x00, 0x06, 0x04, 0x00, 0x01, /* ARP */

                0x00, 0x80, 0xE1, 0x01, 0x00, 0x00, /*  */
                0xC0, 0xA8, 0x01, 0x20,             /*  */
                // 0x30, 0x43, 0xD7, 0xEF, 0xAA, 0xF9, /*  */
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, /*  */
                0xC0, 0xA8, 0x01, 0x7B,             /*  */
                // 0x00, 0x00, 0x00, 0x00,             /*  */
                // 0x00, 0x00, 0x00, 0x00,             /*  */
                // 0x00, 0x00, 0x00, 0x00,             /*  */
                // 0x00, 0x00, 0x00, 0x00,             /*  */
                // // 0x00, 0x00, 0x00, 0x00,             /*  */
                // 0x00, 0x00, /*  */
            };
            ETH_BufferTypeDef TxBuffer = {
                .buffer = buffer,
                .len = sizeof(buffer),
                .next = NULL,
            };
            ETH_TxPacketConfigTypeDef pTxConfig = {
                .TxBuffer = &TxBuffer,
                .Length = sizeof(buffer),

                .Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD,
                .ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC,
                .CRCPadCtrl = ETH_CRC_PAD_INSERT,
            };
            if (HAL_ETH_Transmit(&heth, &pTxConfig, 1000) == HAL_OK) {
                println("HAL_ETH_Transmit success");
            };

            done = 1;
        }
    }
}



/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

    /* USER CODE BEGIN 1 */

    /* USER CODE END 1 */

    /* MCU Configuration--------------------------------------------------------*/

    /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
    HAL_Init();

    /* USER CODE BEGIN Init */

    /* USER CODE END Init */

    /* Configure the system clock */
    SystemClock_Config();

    /* Configure the peripherals common clocks */
    PeriphCommonClock_Config();

    /* USER CODE BEGIN SysInit */

    /* USER CODE END SysInit */

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_LTDC_Init();
    MX_DMA2D_Init();
    MX_FMC_Init();
    MX_USART1_UART_Init();
    MX_TIM3_Init();
    MX_I2C2_Init();
    MX_I2C3_Init();
    MX_TIM1_Init();
    MX_SPI5_Init();
    MX_ETH_Init();
    /* USER CODE BEGIN 2 */


    uint32_t count = 0;

    const bool ENABLE_NETWORK = true;

    {
        /* ALIENTEK Specific */
        // SDRAM_Init();          // SDRAM初始化
        lcdltdc.pwidth = 1280; /* necessary */
        lcdltdc.pheight = 800; /* necessary */
        // lcdltdc.hbp = 140;
        // lcdltdc.hfp = 10;
        // lcdltdc.hsw = 10;
        // lcdltdc.vbp = 10;
        // lcdltdc.vfp = 10;
        // lcdltdc.vsw = 3;
        // lcdltdc.activelayer = 0;
        lcdltdc.pixsize = 2; /* necessary */
        lcdltdc.dir = 0;     /* 竖屏 */
        lcdltdc.width = 800; /* 竖屏横屏 Clear一定要这个 */
        lcdltdc.height = 1280;
        // lcdltdc.dir = 1;
        // lcdltdc.width = 1280; /* 竖屏横屏 Clear一定要这个 */
        // lcdltdc.height = 800;
        // lcddev.width = 1280;
        // lcddev.height = 800;
        // extern uint32_t *ltdc_framebuf[2]; /* `**ltdc_framebuf` doesn't work */
        // ltdc_framebuf[0] = (uint32_t *)&ltdc_lcd_framebuf;

        // HAL_LTDC_SetWindowPosition(&hltdc, 0, 0, 0);    // 设置窗口的位置
        // HAL_LTDC_SetWindowSize(&hltdc, 1280, 800, 0); // 设置窗口大小
    }

    // LCD_Init();
    // LTDC_Init();                                        /* enough */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET); /* 点亮背光 */

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);

    LTDC_Clear(WHITE, ltdc_lcd_framebuf);
    // LTDC_Clear(BLACK, ltdc_lcd_framebuf);

    HAL_TIM_Base_Start_IT(&htim3);
    HAL_TIM_Base_Start(&htim1);





    /* __WARPGATE__LVGL__ */

    // draw_lvgl();

    println("~ Welcome ~");
    // println("ltdc_lcd_framebuf: %p, ltdc_lcd_framebuf2: %p", ltdc_lcd_framebuf, ltdc_lcd_framebuf2);

    if (false) {
        try_i2c_eeprom();
    }
    if (false) {
        try_i2c_pcf8574();
    }

    if (false) {
        try_spi_flash();
        try_spi_flash2();
    }

    GT9271_Init();


    /* try malloc() */
    if (false) {
        uint32_t *ttt = malloc((1024 * 1024 * 2 - 2000) * sizeof(uint32_t));
        if (ttt != NULL) {
            ttt[1234] = 123234;
            println("the number in heap = %d", ttt[1234]);
        } else {
            println("failed to alloc");
        }
    }

    /* seems eth auto negotiation takes at least 1300ms */
    // {
    //     uint32_t value;
    //     HAL_ETH_ReadPHYRegister(&heth, 0x00, 31, &value);
    //     println("eth Special 0x%X", (value) );
    //     HAL_ETH_ReadPHYRegister(&heth, 0x00, 0, &value);
    //     println("eth BCR 0x%X", (value) );
    //     HAL_ETH_ReadPHYRegister(&heth, 0x00, 1, &value);
    //     println("eth BSR 0x%X", (value) );
    // }

    AD9959_Init();

    /* test AD9959 */
    if (false) {
        // SDIO0 = 1;
        // HAL_GPIO_WritePin(AD9959_SDIO0_GPIO_Port, AD9959_SDIO0_Pin, GPIO_PIN_SET);

        // Init_AD9959();
        // AD9959_Set_Freq(100000);//100000000
        // AD9959_SetPhase4Channel(0,90,180,270);
        // AD9959_SetAmp4Channel(1023,1023,1023,1023);
        // IO_Update();//注意,设置参数后不会马上生效,需要调用一下这个函数让配置生效

        // AD9959_SweepFrequency(3, 1, 50000000, 1, 255, 0);
        // AD9959_IoUpdate();
        // HAL_GPIO_WritePin(AD9959_RST_GPIO_Port, AD9959_RST_Pin, GPIO_PIN_RESET);
        // while (true) {
        //     HAL_GPIO_WritePin(AD9959_SCLK_GPIO_Port, AD9959_SCLK_Pin, GPIO_PIN_RESET);
        //     // WRT(SDIO0, 0);
        //     AD9959_Delay(2);
        //     HAL_GPIO_WritePin(AD9959_SCLK_GPIO_Port, AD9959_SCLK_Pin, GPIO_PIN_SET);
        //     AD9959_Delay(2);
        // }

        HAL_Delay(100);
        uint8_t ddd[8] = {0};
        AD9959_ReadData(CFTW0_ADD, CFTW0_SIZE, ddd);
        println("AD9959_ReadData = 0x%X 0x%X 0x%X 0x%X", ddd[0], ddd[1], ddd[2], ddd[3]);
    }


    if (ENABLE_NETWORK) {
        init_network(&netif);
        // tcpecho_raw_init();
        lwiperf_start_tcp_server_default(NULL, NULL);
    }

    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */

    while (1) {
        /* try send raw ethernet frame */
        if (false) {
            try_ethernet_arp();
        }

        // if ((tp_dev.sta & (1 << 0)) == 1) {
        //     println("tp_dev.sta: 0x%x, (%d, %d)", tp_dev.sta, tp_dev.x[0], tp_dev.y[0]);
        // }

        // LCD_Clear(RED);
        // HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_5);
        // HAL_UART_Transmit(&huart1, (const uint8_t *)"asdf", 4, 1000);
        // printf("asdft\n");

        // print("start\n");
        uint32_t return_of_lv_timer_handler = lv_timer_handler();
        // print("return_of_lv_timer_handler: %lu\n", return_of_lv_timer_handler);
        // HAL_LTDC_Relaod(&hltdc, LTDC_RELOAD_VERTICAL_BLANKING);


        if (ENABLE_NETWORK) {
            handle_network(&netif);
        }
        // MX_LWIP_Process();

        if (count % 20000 == 0) {
            HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1); /* RED, Active Low */

            /* try double-buffering */
            // if (count % 8000 == 0) {
            //     LTDC_Clear(WHITE, ltdc_lcd_framebuf);
            //     LTDC_Clear(WHITE, ltdc_lcd_framebuf2);
            // }
            // if (count % 4000 == 0) {
            //     HAL_LTDC_SetAddress(&hltdc, (uint32_t)&ltdc_lcd_framebuf2, 0);
            //     println("HAL_LTDC_SetAddress(hltdc, ltdc_lcd_framebuf2)");
            // } else {
            //     HAL_LTDC_SetAddress(&hltdc, (uint32_t)&ltdc_lcd_framebuf, 0);
            //     println("HAL_LTDC_SetAddress(hltdc, ltdc_lcd_framebuf)");
            // }
            // if (count % 4000 == 0) {
            //     HAL_LTDC_Relaod(&hltdc, LTDC_RELOAD_VERTICAL_BLANKING);
            // }
        }
        if (true && count % (2000 * 32) == 0 /* && count > 1280000 */) {
            // try_handle_tcp_client();
        }

        if (timer_callback_flag) {
            timer_callback_flag = 0; // Reset the flag
            /* interval: 100ms */

            // LTDC_Clear(WHITE);
            // println("uart1_rx_length %d", uart1_rx_length);

            if (false) { /* AD9959 */
                static bool is_ad9959_running = false;
                static uint32_t ccc = 0;
                if (ccc % 10 == 0) {
                    uint8_t ddd[8] = {0};
                    AD9959_ReadData(CFTW0_ADD, CFTW0_SIZE, ddd);
                    if (ddd[1] == 0x00 && ddd[2] == 0x00) {
                        is_ad9959_running = false;
                        println("[AD9959][E] crashed, re-init. CFTW0 = 0x%X 0x%X 0x%X 0x%X", ddd[0], ddd[1], ddd[2], ddd[3]);
                        AD9959_Init();
                    } else {
                        if (is_ad9959_running == false) {
                            is_ad9959_running = true;
                            println("[AD9959][I] works");
                        }
                    }
                    // println("CFTW0 = 0x%X 0x%X 0x%X 0x%X", ddd[0], ddd[1], ddd[2], ddd[3]);
                    // AD9959_ReadData(FR1_ADD, FR1_SIZE, ddd);
                    // println("FR1 = 0x%X 0x%X 0x%X", ddd[0], ddd[1], ddd[2]);
                    // AD9959_ReadData(CSR_ADD, CSR_SIZE, ddd);
                    // println("CSR = 0x%X", ddd[0]);

                    // uint8_t CFTW0_DATA[4] = {0};
                    // AD9959_Freq2Word(400, CFTW0_DATA);
                    // AD9959_WriteData(CFTW0_ADD, CFTW0_SIZE, CFTW0_DATA);
                    // AD9959_IoUpdate();
                }
                ccc++;
            }
        }
        if (uart1_rx_length >= 5) {
            uart1_rx_length = 0;
            /* try tcp client */
            if (ENABLE_NETWORK && true) {
                try_handle_tcp_client();
            }
        }

        // try_draw_lcd();

        count++;
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
    }
    /* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /** Configure the main internal regulator output voltage
     */
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    /** Initializes the RCC Oscillators according to the specified parameters
     * in the RCC_OscInitTypeDef structure.
     */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 25;
    RCC_OscInitStruct.PLL.PLLN = 360;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    /** Activate the Over-Drive mode
     */
    if (HAL_PWREx_EnableOverDrive() != HAL_OK) {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
     */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
        Error_Handler();
    }
}

/**
 * @brief Peripherals Common Clock Configuration
 * @retval None
 */
void PeriphCommonClock_Config(void) {
    RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

    /** Initializes the peripherals clock
     */
    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_TIM;
    PeriphClkInitStruct.TIMPresSelection = RCC_TIMPRES_ACTIVATED;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK) {
        Error_Handler();
    }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
    /* USER CODE BEGIN Error_Handler_Debug */
    /* User can add his own implementation to report the HAL error return state */
    __disable_irq();
    while (1) {}
    /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line) {
    /* USER CODE BEGIN 6 */
    /* User can add his own implementation to report the file name and line number,
       ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
    /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
