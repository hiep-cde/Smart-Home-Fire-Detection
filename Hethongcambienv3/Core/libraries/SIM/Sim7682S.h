#ifndef LIBRARIES_SIM7682S_SIM7682S_H_
#define LIBRARIES_SIM7682S_SIM7682S_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#define SIM7682S_Delay(x) HAL_Delay(x)

#define SIM7682S_RX_BUFF_SIZE        1100
#define SIM7682S_PHONE_MAX_LEN       20
#define SIM7682S_HTTP_RES_MAX_LEN    600
#define SIM7682S_MAX_HTTP_ERROR      5

#define SIM7682S_OK                  1
#define SIM7682S_ERROR               0
#define SIM7682S_TIMEOUT            -1
#define SIM7682S_SIGNAL_ERROR        2

#define SIM_CARD_CONNECTED           1
#define SIM_CARD_NOT_FOUND           0

#define SIM7682S_AT                  "AT\r\n"
#define SIM7682S_ATE0                "ATE0\r\n"
#define SIM7682S_OK_STR              "OK\r\n"
#define SIM7682S_ERROR_STR           "ERROR\r\n"

#define SIM7682S_DEBUG

typedef struct {
    UART_HandleTypeDef *huart;
    DMA_HandleTypeDef  *hdma;

    uint16_t PowerPin;
    GPIO_TypeDef *PowerPort;

    uint16_t ResetPin;
    GPIO_TypeDef *ResetPort;

    uint16_t StatusPin;
    GPIO_TypeDef *StatusPort;
} sim7682s_hardware_t;

typedef struct {
    sim7682s_hardware_t hardware;

    uint8_t ModulePower;
    uint8_t ModuleConnect;
    uint8_t SimConnect;

    int RSSI;
    int Signal;

    uint8_t NetTech;
    uint8_t Roaming;

    int HTTPInit;
    int SuperviseHTTPError;

    char PhoneNumber[SIM7682S_PHONE_MAX_LEN];

    char buffer[SIM7682S_RX_BUFF_SIZE];

#ifdef SIM7682S_DEBUG
    char DebugStr[100];
    char response[80];

    int DebugHTTPCode;
    int DebugHTTPDataLen;

    int CountHTTPGetOK;
    int CountHTTPGetError;

    int CountHTTPPostOK;
    int CountHTTPPostError;

    int CallState;
#endif

} sim7682s_t;

/* UART DMA */
void SIM7682S_UART_DMA_CallBack(sim7682s_t *_sim);
void SIM7682S_ClearBuffer(sim7682s_t *_sim);

/* Core AT */
int SIM7682S_WaitForResponse(sim7682s_t *_sim, char *response, long long timeout, uint8_t clear_buffer);
int SIM7682S_WaitForTrueFalse(sim7682s_t *_sim, char *trueStr, char *falseStr, long long timeout, uint8_t clear_buffer);

int SIM7682S_SendCommand(sim7682s_t *_sim, char *command, char *response, long long timeout, uint8_t clear_buffer);
int SIM7682S_SendCommandTrueFalse(sim7682s_t *_sim, char *command, char *trueStr, char *falseStr, long long timeout, uint8_t clear_buffer);

/* Init */
int SIM7682S_Init(sim7682s_t *_sim,
                  UART_HandleTypeDef *huart,
                  DMA_HandleTypeDef *hdma,
                  uint16_t PowerPin,
                  GPIO_TypeDef *PowerPort,
                  uint16_t ResetPin,
                  GPIO_TypeDef *ResetPort,
                  uint16_t StatusPin,
                  GPIO_TypeDef *StatusPort);

int SIM7682S_PowerOn(sim7682s_t *_sim);
int SIM7682S_Reset(sim7682s_t *_sim);
int SIM7682S_StartService(sim7682s_t *_sim);

/* SIM and network */
int SIM7682S_ConnectToModule(sim7682s_t *_sim);
int SIM7682S_CheckSim(sim7682s_t *_sim);
int SIM7682S_GetPhoneNumber(sim7682s_t *_sim);
int SIM7682S_GetRSSI(sim7682s_t *_sim);
int SIM7682S_GetSignal(sim7682s_t *_sim);

/* Call */
int SIM7682S_Call(sim7682s_t *_sim, char *phoneNumber);
int SIM7682S_AnswerCall(sim7682s_t *_sim);
int SIM7682S_HangUp(sim7682s_t *_sim);
int SIM7682S_CheckIncomingCall(sim7682s_t *_sim);

/* HTTP 4G data */
int SIM7682S_HTTP_Init(sim7682s_t *_sim);
int SIM7682S_HTTP_DeInit(sim7682s_t *_sim);
int SIM7682S_HTTP_SetURL(sim7682s_t *_sim, char *url);

int SIM7682S_HTTP_Get(sim7682s_t *_sim, char *url, char *response, int responseSize, int *httpCode);
int SIM7682S_HTTP_Post(sim7682s_t *_sim, char *url, char *jsonData, int *httpCode);

#ifdef __cplusplus
}
#endif

#endif /* LIBRARIES_SIM7682S_SIM7682S_H_ */
