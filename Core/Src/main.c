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
#include "ltdc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <lcd.h>
#include "ltdc_.h"
#include "sdram.h"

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
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
extern uint16_t ltdc_lcd_framebuf[];
volatile uint8_t timer_callback_flag = 0;

u8 wttttt[1024] __attribute__((section(".sdram_bss")));
struct TheColorRect {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};
void draw_rect(struct TheColorRect *rect) {
    LTDC_Fill(
        rect->x, rect->y, rect->x + rect->width, rect->y + rect->height,
        ((uint16_t)rect->r >> 3 << 11) + ((uint16_t)rect->g >> 2 << 5) + ((uint16_t)rect->b >> 3 << 0)
    );
}
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
    timer_callback_flag = 1;
    // LCD_Clear(WHITE);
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

    /* USER CODE BEGIN SysInit */

    /* USER CODE END SysInit */

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_LTDC_Init();
    MX_DMA2D_Init();
    MX_FMC_Init();
    MX_USART1_UART_Init();
    MX_TIM3_Init();
    /* USER CODE BEGIN 2 */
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

    LTDC_Clear(WHITE);

    uint32_t count = 0;
    struct TheColorRect the_rect = {
        .x = 0,
        .y = 0,
        .width = 50,
        .height = 50,
        .r = 255,
        .g = 255,
        .b = 0,
    };
    int32_t x_direction = +1;
    int32_t y_direction = +1;
    HAL_TIM_Base_Start_IT(&htim3);
    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1) {
        // LCD_Clear(RED);
        // HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_5);
        // HAL_UART_Transmit(&huart1, (const uint8_t *)"asdf", 4, 1000);
        // printf("asdft\n");

        if (count % 2000 == 0) {
            HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1); /* RED, Active Low */
            // LCD_Clear(WHITE);
        }
        if (timer_callback_flag) {
            timer_callback_flag = 0; // Reset the flag
            LTDC_Clear(WHITE);
        }
        // if (wttttt==0xC0000000) {
        // wttttt[0] = 0;
        // if (wttttt[0] == 0) {
        //     HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
        // }
        // LCD_ShowString(10, 80, 240, 24, 24, (u8 *)"LTDC TEST");

        // HAL_Delay(1000);
        {
            // LCD_Clear(WHITE);
            // the_rect.r = 255;
            // the_rect.g = 255;
            // the_rect.b = 255;
            // draw_rect(&the_rect);

            if (the_rect.x + the_rect.width + x_direction >= 800 || the_rect.x + x_direction <= 0) {
                x_direction = -x_direction;
            }
            if (the_rect.y + the_rect.height + y_direction >= 1280 || the_rect.y + y_direction <= 0) {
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
            draw_rect(&the_rect);
            count++;
        }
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
