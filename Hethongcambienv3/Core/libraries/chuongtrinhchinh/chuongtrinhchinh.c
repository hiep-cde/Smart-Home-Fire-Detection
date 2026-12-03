#include "chuongtrinhchinh.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

/* Thư viện SIM7682S */
#include "../SIM/Sim7682S.h"

/* USART1: PA9 TX, PA10 RX */
extern UART_HandleTypeDef huart1;

/* DMA USART1 RX */
extern DMA_HandleTypeDef hdma_usart1_rx;

/* ================= BIẾN SIM ================= */
sim7682s_t sim4g;

/* ================= BIẾN TEST - XEM TRONG DEBUG =================
   0 = FAIL
   1 = OK
========================================================= */
volatile int test_reset_module   = 0;
volatile int test_module_at      = 0;
volatile int test_tat_echo       = 0;
volatile int test_sim_ready      = 0;
volatile int test_doc_song       = 0;
volatile int test_dang_ky_4g     = 0;
volatile int test_nha_mang       = 0;
volatile int test_goi_dien       = 0;
volatile int test_gac_may        = 0;

volatile int sim_rssi            = 0;
volatile int sim_signal          = 0;

/* Đổi thành số điện thoại thật của bạn */
#define SO_DIEN_THOAI_TEST    "0586172267"

/* =========================================================
   RESET CỨNG SIM QUA PB15

   Bạn đã đặt User Label trong CubeMX là:
   Sim_reset

   CubeMX sẽ sinh:
   Sim_reset_Pin
   Sim_reset_GPIO_Port
========================================================= */
static void SIM_HardwareReset(void)
{
    /*
     * Theo kiểu code thư viện cũ của bạn:
     * RESET = SET trong 300ms, sau đó kéo LOW lại.
     */
    HAL_GPIO_WritePin(Sim_reset_GPIO_Port, Sim_reset_Pin, GPIO_PIN_SET);
    HAL_Delay(300);

    HAL_GPIO_WritePin(Sim_reset_GPIO_Port, Sim_reset_Pin, GPIO_PIN_RESET);
    HAL_Delay(5000);

    test_reset_module = 1;
}

/* =========================================================
   KHỞI TẠO UART DMA CHO SIM

   Không gọi SIM7682S_Init() vì hàm đó yêu cầu thêm PowerPin,
   StatusPin. Ở đây ta tự gán huart, hdma, reset pin.
========================================================= */
static void SIM_Test_Init_UART_DMA(void)
{
    memset(&sim4g, 0, sizeof(sim4g));

    sim4g.hardware.huart = &huart1;
    sim4g.hardware.hdma  = &hdma_usart1_rx;

    sim4g.hardware.ResetPin  = Sim_reset_Pin;
    sim4g.hardware.ResetPort = Sim_reset_GPIO_Port;

    memset(sim4g.buffer, 0, SIM7682S_RX_BUFF_SIZE);

    HAL_UARTEx_ReceiveToIdle_DMA(sim4g.hardware.huart,
                                 (uint8_t *)sim4g.buffer,
                                 SIM7682S_RX_BUFF_SIZE);

    __HAL_DMA_DISABLE_IT(sim4g.hardware.hdma, DMA_IT_HT);
}

/* =========================================================
   TEST MODULE CÓ PHẢN HỒI AT KHÔNG
========================================================= */
static void SIM_Test_AT(void)
{
    if (SIM7682S_SendCommand(&sim4g,
                             SIM7682S_AT,
                             SIM7682S_OK_STR,
                             2000,
                             1) != SIM7682S_TIMEOUT)
    {
        test_module_at = 1;
    }
    else
    {
        test_module_at = 0;
    }
}

/* =========================================================
   TẮT ECHO
========================================================= */
static void SIM_Test_ATE0(void)
{
    if (SIM7682S_SendCommand(&sim4g,
                             SIM7682S_ATE0,
                             SIM7682S_OK_STR,
                             2000,
                             1) != SIM7682S_TIMEOUT)
    {
        test_tat_echo = 1;
    }
    else
    {
        test_tat_echo = 0;
    }
}

/* =========================================================
   TEST SIM ĐÃ SẴN SÀNG CHƯA
========================================================= */
static void SIM_Test_CPIN(void)
{
    if (SIM7682S_CheckSim(&sim4g) == SIM7682S_OK)
    {
        test_sim_ready = 1;
    }
    else
    {
        test_sim_ready = 0;
    }
}

/* =========================================================
   TEST SÓNG
========================================================= */
static void SIM_Test_Signal(void)
{
    if (SIM7682S_GetSignal(&sim4g) == SIM7682S_OK)
    {
        test_doc_song = 1;
        sim_rssi = sim4g.RSSI;
        sim_signal = sim4g.Signal;
    }
    else
    {
        test_doc_song = 0;
        sim_rssi = 0;
        sim_signal = 0;
    }
}

/* =========================================================
   TEST ĐĂNG KÝ MẠNG 4G LTE

   +CEREG: 0,1 = đã đăng ký mạng nội địa
   +CEREG: 0,5 = đã đăng ký roaming
========================================================= */
static void SIM_Test_CEREG(void)
{
    int res1;
    int res2;

    SIM7682S_ClearBuffer(&sim4g);

    SIM7682S_SendCommand(&sim4g,
                         "AT+CEREG?\r\n",
                         "+CEREG:",
                         3000,
                         0);

    res1 = SIM7682S_WaitForResponse(&sim4g, "+CEREG: 0,1", 1000, 0);
    res2 = SIM7682S_WaitForResponse(&sim4g, "+CEREG: 0,5", 1000, 0);

    if ((res1 != SIM7682S_TIMEOUT) || (res2 != SIM7682S_TIMEOUT))
    {
        test_dang_ky_4g = 1;
    }
    else
    {
        test_dang_ky_4g = 0;
    }

    SIM7682S_ClearBuffer(&sim4g);
}

/* =========================================================
   TEST NHÀ MẠNG
========================================================= */
static void SIM_Test_COPS(void)
{
    if (SIM7682S_SendCommand(&sim4g,
                             "AT+COPS?\r\n",
                             "+COPS:",
                             5000,
                             1) != SIM7682S_TIMEOUT)
    {
        test_nha_mang = 1;
    }
    else
    {
        test_nha_mang = 0;
    }
}

/* =========================================================
   TEST GỌI ĐIỆN
========================================================= */
static void SIM_Test_Call(void)
{
    char cmd[50];

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "ATD%s;\r\n", SO_DIEN_THOAI_TEST);

    if (SIM7682S_SendCommand(&sim4g,
                             cmd,
                             SIM7682S_OK_STR,
                             5000,
                             1) != SIM7682S_TIMEOUT)
    {
        test_goi_dien = 1;
    }
    else
    {
        test_goi_dien = 0;
        return;
    }

    /*
     * Cho SIM gọi 15 giây rồi gác máy.
     */
    HAL_Delay(15000);

    if (SIM7682S_SendCommand(&sim4g,
                             "ATH\r\n",
                             SIM7682S_OK_STR,
                             5000,
                             1) != SIM7682S_TIMEOUT)
    {
        test_gac_may = 1;
    }
    else
    {
        if (SIM7682S_SendCommand(&sim4g,
                                 "AT+CHUP\r\n",
                                 SIM7682S_OK_STR,
                                 5000,
                                 1) != SIM7682S_TIMEOUT)
        {
            test_gac_may = 1;
        }
        else
        {
            test_gac_may = 0;
        }
    }
}

/* =========================================================
   TEST TOÀN BỘ SIM
========================================================= */
static void SIM_Test_All(void)
{
    /*
     * Chờ nguồn SIM ổn định.
     */
    HAL_Delay(3000);

    /*
     * Khởi tạo UART DMA trước.
     */
    SIM_Test_Init_UART_DMA();

    /*
     * Reset SIM bằng chân PB15.
     */
    SIM_HardwareReset();

    HAL_Delay(1000);

    /*
     * Test AT.
     */
    SIM_Test_AT();

    if (test_module_at == 0)
    {
        /*
         * Nếu dừng ở đây:
         * - Kiểm tra TX/RX có đấu chéo chưa.
         * - Kiểm tra GND chung chưa.
         * - Kiểm tra nguồn SIM có đủ dòng chưa.
         * - Kiểm tra baudrate USART1 = 115200.
         */
        while (1)
        {
            HAL_Delay(1000);
        }
    }

    HAL_Delay(500);
    SIM_Test_ATE0();

    HAL_Delay(500);
    SIM_Test_CPIN();

    HAL_Delay(500);
    SIM_Test_Signal();

    HAL_Delay(500);
    SIM_Test_CEREG();

    HAL_Delay(500);
    SIM_Test_COPS();

    HAL_Delay(2000);
    SIM_Test_Call();
}

/* =========================================================
   HÀM KHỞI TẠO CHÍNH
========================================================= */
void KhoiTao(void)
{
    SIM_Test_All();

    while (1)
    {
        /*
         * Xem các biến này trong Debug -> Expressions:
         *
         * test_reset_module
         * test_module_at
         * test_tat_echo
         * test_sim_ready
         * test_doc_song
         * test_dang_ky_4g
         * test_nha_mang
         * test_goi_dien
         * test_gac_may
         * sim_rssi
         * sim_signal
         * sim4g.response
         * sim4g.DebugStr
         */
        HAL_Delay(1000);
    }
}
