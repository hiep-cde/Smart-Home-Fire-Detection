/*
 * button.c
 *
 *  Created on: Apr 13, 2026
 *      Author: LENOVO
 */

#include "button.h"

/* =========================================================
   CẤU HÌNH NÚT NHẤN
   PB6 - giả sử dùng INPUT PULLUP:
   - Nhấn  = GPIO_PIN_RESET
   - Thả   = GPIO_PIN_SET
========================================================= */
#define BUTTON_PORT GPIOB
#define BUTTON_PIN  GPIO_PIN_6

/* Biến nội bộ để theo dõi giữ nút */
static uint8_t buttonDangNhan = 0;
static uint32_t tickBatDauNhan = 0;
static uint8_t daBaoGiuDuThoiGian = 0;

void Button_Init(void)
{
    Button_ResetHoldState();
}

uint8_t Button_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(BUTTON_PORT, BUTTON_PIN) == GPIO_PIN_RESET) ? 1U : 0U;
}

uint8_t Button_IsHeld(uint32_t holdTimeMs)
{
    if (Button_IsPressed())
    {
        if (buttonDangNhan == 0)
        {
            buttonDangNhan = 1;
            tickBatDauNhan = osKernelGetTickCount();
            daBaoGiuDuThoiGian = 0;
            return 0;
        }
        else
        {
            if ((daBaoGiuDuThoiGian == 0) &&
                ((osKernelGetTickCount() - tickBatDauNhan) >= holdTimeMs))
            {
                daBaoGiuDuThoiGian = 1;
                return 1;
            }
        }
    }
    else
    {
        Button_ResetHoldState();
    }

    return 0;
}

void Button_ResetHoldState(void)
{
    buttonDangNhan = 0;
    tickBatDauNhan = 0;
    daBaoGiuDuThoiGian = 0;
}
