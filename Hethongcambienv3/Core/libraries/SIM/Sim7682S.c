#include "Sim7682S.h"

#define PRIME 101

static int SIM7682S_FindSubstring(char *str, char *substr) {
    int len_str = strlen(str);
    int len_substr = strlen(substr);

    if (len_substr == 0 || len_str < len_substr) return -1;

    int i, j;
    int hash_str = 0;
    int hash_substr = 0;
    int h = 1;

    for (i = 0; i < len_substr - 1; i++) {
        h = (h * 256) % PRIME;
    }

    for (i = 0; i < len_substr; i++) {
        hash_substr = (256 * hash_substr + (unsigned char)substr[i]) % PRIME;
        hash_str = (256 * hash_str + (unsigned char)str[i]) % PRIME;
    }

    for (i = 0; i <= len_str - len_substr; i++) {
        if (hash_substr == hash_str) {
            for (j = 0; j < len_substr; j++) {
                if (str[i + j] != substr[j]) break;
            }
            if (j == len_substr) return i;
        }

        if (i < len_str - len_substr) {
            hash_str = (256 * (hash_str - (unsigned char)str[i] * h)
                    + (unsigned char)str[i + len_substr]) % PRIME;
            if (hash_str < 0) hash_str += PRIME;
        }
    }

    return -1;
}

void SIM7682S_UART_DMA_CallBack(sim7682s_t *_sim) {
    HAL_UARTEx_ReceiveToIdle_DMA(_sim->hardware.huart,
                                 (uint8_t *)_sim->buffer,
                                 SIM7682S_RX_BUFF_SIZE);
}

void SIM7682S_ClearBuffer(sim7682s_t *_sim) {
    HAL_UART_DMAStop(_sim->hardware.huart);
    memset(_sim->buffer, 0, SIM7682S_RX_BUFF_SIZE);
    HAL_UARTEx_ReceiveToIdle_DMA(_sim->hardware.huart,
                                 (uint8_t *)_sim->buffer,
                                 SIM7682S_RX_BUFF_SIZE);

    if (_sim->hardware.hdma != NULL) {
        __HAL_DMA_DISABLE_IT(_sim->hardware.hdma, DMA_IT_HT);
    }
}

int SIM7682S_WaitForResponse(sim7682s_t *_sim, char *response, long long timeout, uint8_t clear_buffer) {
    long long time = timeout;

#ifdef SIM7682S_DEBUG
    memset(_sim->DebugStr, 0, sizeof(_sim->DebugStr));
    strncpy(_sim->DebugStr, response, sizeof(_sim->DebugStr) - 1);
#endif

    while (time >= 0) {
        int found = SIM7682S_FindSubstring(_sim->buffer, response);

        if (found != -1) {
            if (clear_buffer) SIM7682S_ClearBuffer(_sim);
            return found;
        }

        SIM7682S_Delay(5);
        time -= 5;
    }

    if (clear_buffer) SIM7682S_ClearBuffer(_sim);
    return SIM7682S_TIMEOUT;
}

int SIM7682S_WaitForTrueFalse(sim7682s_t *_sim, char *trueStr, char *falseStr, long long timeout, uint8_t clear_buffer) {
    long long time = timeout;

    while (time >= 0) {
        if (SIM7682S_FindSubstring(_sim->buffer, trueStr) != -1) {
            if (clear_buffer) SIM7682S_ClearBuffer(_sim);
            return 1;
        }

        if (SIM7682S_FindSubstring(_sim->buffer, falseStr) != -1) {
            if (clear_buffer) SIM7682S_ClearBuffer(_sim);
            return 0;
        }

        SIM7682S_Delay(10);
        time -= 10;
    }

    if (clear_buffer) SIM7682S_ClearBuffer(_sim);
    return SIM7682S_TIMEOUT;
}

int SIM7682S_SendCommand(sim7682s_t *_sim, char *command, char *response, long long timeout, uint8_t clear_buffer) {
    uint16_t length = strlen(command);

    if (HAL_UART_Transmit(_sim->hardware.huart, (uint8_t *)command, length, 1000) != HAL_OK) {
        return SIM7682S_ERROR;
    }

    return SIM7682S_WaitForResponse(_sim, response, timeout, clear_buffer);
}

int SIM7682S_SendCommandTrueFalse(sim7682s_t *_sim, char *command, char *trueStr, char *falseStr, long long timeout, uint8_t clear_buffer) {
    uint16_t length = strlen(command);

    if (HAL_UART_Transmit(_sim->hardware.huart, (uint8_t *)command, length, 1000) != HAL_OK) {
        return SIM7682S_ERROR;
    }

    return SIM7682S_WaitForTrueFalse(_sim, trueStr, falseStr, timeout, clear_buffer);
}

int SIM7682S_Init(sim7682s_t *_sim,
                  UART_HandleTypeDef *huart,
                  DMA_HandleTypeDef *hdma,
                  uint16_t PowerPin,
                  GPIO_TypeDef *PowerPort,
                  uint16_t ResetPin,
                  GPIO_TypeDef *ResetPort,
                  uint16_t StatusPin,
                  GPIO_TypeDef *StatusPort) {
    memset(_sim, 0, sizeof(sim7682s_t));

    _sim->hardware.huart = huart;
    _sim->hardware.hdma = hdma;

    _sim->hardware.PowerPin = PowerPin;
    _sim->hardware.PowerPort = PowerPort;

    _sim->hardware.ResetPin = ResetPin;
    _sim->hardware.ResetPort = ResetPort;

    _sim->hardware.StatusPin = StatusPin;
    _sim->hardware.StatusPort = StatusPort;

    HAL_UARTEx_ReceiveToIdle_DMA(_sim->hardware.huart,
                                 (uint8_t *)_sim->buffer,
                                 SIM7682S_RX_BUFF_SIZE);

    if (_sim->hardware.hdma != NULL) {
        __HAL_DMA_DISABLE_IT(_sim->hardware.hdma, DMA_IT_HT);
    }

    return SIM7682S_StartService(_sim);
}

int SIM7682S_PowerOn(sim7682s_t *_sim) {
#ifdef SIM7682S_DEBUG
    strcpy(_sim->response, "POWER ON");
#endif

    HAL_GPIO_WritePin(_sim->hardware.PowerPort, _sim->hardware.PowerPin, GPIO_PIN_SET);
    SIM7682S_Delay(700);
    HAL_GPIO_WritePin(_sim->hardware.PowerPort, _sim->hardware.PowerPin, GPIO_PIN_RESET);
    SIM7682S_Delay(3000);

    _sim->ModulePower = 1;
    return SIM7682S_OK;
}

int SIM7682S_Reset(sim7682s_t *_sim) {
#ifdef SIM7682S_DEBUG
    strcpy(_sim->response, "RESET MODULE");
#endif

    HAL_GPIO_WritePin(_sim->hardware.ResetPort, _sim->hardware.ResetPin, GPIO_PIN_SET);
    SIM7682S_Delay(300);
    HAL_GPIO_WritePin(_sim->hardware.ResetPort, _sim->hardware.ResetPin, GPIO_PIN_RESET);
    SIM7682S_Delay(5000);

    SIM7682S_ClearBuffer(_sim);
    return SIM7682S_OK;
}

int SIM7682S_StartService(sim7682s_t *_sim) {
    if (SIM7682S_PowerOn(_sim) != SIM7682S_OK) {
        _sim->ModulePower = 0;
        return SIM7682S_ERROR;
    }

    if (SIM7682S_ConnectToModule(_sim) != SIM7682S_OK) {
        SIM7682S_Reset(_sim);

        if (SIM7682S_ConnectToModule(_sim) != SIM7682S_OK) {
            _sim->ModuleConnect = 0;
            return SIM7682S_ERROR;
        }
    }

    _sim->ModuleConnect = 1;

    SIM7682S_CheckSim(_sim);
    SIM7682S_GetSignal(_sim);

    return SIM7682S_OK;
}

int SIM7682S_ConnectToModule(sim7682s_t *_sim) {
    int retry = 0;

    while (SIM7682S_SendCommand(_sim, SIM7682S_AT, SIM7682S_OK_STR, 1000, 1) == SIM7682S_TIMEOUT) {
        retry++;

        if (retry > 30) {
#ifdef SIM7682S_DEBUG
            strcpy(_sim->response, "AT ERROR");
#endif
            return SIM7682S_ERROR;
        }

        SIM7682S_Delay(500);
    }

    if (SIM7682S_SendCommand(_sim, SIM7682S_ATE0, SIM7682S_OK_STR, 1000, 1) == SIM7682S_TIMEOUT) {
        return SIM7682S_ERROR;
    }

    return SIM7682S_OK;
}

int SIM7682S_CheckSim(sim7682s_t *_sim) {
    if (SIM7682S_SendCommand(_sim, "AT+CPIN?\r\n", "+CPIN: READY", 2000, 1) == SIM7682S_TIMEOUT) {
        _sim->SimConnect = SIM_CARD_NOT_FOUND;

#ifdef SIM7682S_DEBUG
        strcpy(_sim->response, "NO SIM");
#endif

        return SIM7682S_ERROR;
    }

    _sim->SimConnect = SIM_CARD_CONNECTED;

#ifdef SIM7682S_DEBUG
    strcpy(_sim->response, "SIM READY");
#endif

    SIM7682S_GetPhoneNumber(_sim);

    return SIM7682S_OK;
}

int SIM7682S_GetPhoneNumber(sim7682s_t *_sim) {
    int found = SIM7682S_SendCommand(_sim, "AT+CNUM\r\n", "+CNUM:", 2000, 0);

    if (found == SIM7682S_TIMEOUT) {
        SIM7682S_ClearBuffer(_sim);
        return SIM7682S_ERROR;
    }

    char line[100];
    memset(line, 0, sizeof(line));

    int count = 0;
    for (int i = found; i < SIM7682S_RX_BUFF_SIZE && count < sizeof(line) - 1; i++) {
        if (_sim->buffer[i] == '\r') break;
        line[count++] = _sim->buffer[i];
    }

    char *p = strchr(line, '+');
    if (p == NULL) {
        SIM7682S_ClearBuffer(_sim);
        return SIM7682S_ERROR;
    }

    int quoteCount = 0;
    int index = 0;
    memset(_sim->PhoneNumber, 0, sizeof(_sim->PhoneNumber));

    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == '"') {
            quoteCount++;
            continue;
        }

        if (quoteCount == 3) {
            if (index < SIM7682S_PHONE_MAX_LEN - 1) {
                _sim->PhoneNumber[index++] = line[i];
            }
        }

        if (quoteCount >= 4) break;
    }

    SIM7682S_ClearBuffer(_sim);
    return SIM7682S_OK;
}

int SIM7682S_GetRSSI(sim7682s_t *_sim) {
    int found = SIM7682S_SendCommand(_sim, "AT+CSQ\r\n", "+CSQ:", 2000, 0);

    if (found == SIM7682S_TIMEOUT) {
        SIM7682S_ClearBuffer(_sim);
        return SIM7682S_ERROR;
    }

    char line[50];
    memset(line, 0, sizeof(line));

    int count = 0;
    for (int i = found; i < SIM7682S_RX_BUFF_SIZE && count < sizeof(line) - 1; i++) {
        if (_sim->buffer[i] == '\r') break;
        line[count++] = _sim->buffer[i];
    }

    int ber = 0;
    sscanf(line, "+CSQ: %d,%d", &_sim->RSSI, &ber);

    SIM7682S_ClearBuffer(_sim);
    return SIM7682S_OK;
}

int SIM7682S_GetSignal(sim7682s_t *_sim) {
    if (SIM7682S_GetRSSI(_sim) != SIM7682S_OK) {
        return SIM7682S_ERROR;
    }

    if (_sim->RSSI == 99 || _sim->RSSI <= 1) {
        _sim->Signal = 0;
        _sim->NetTech = 0;
    } else if (_sim->RSSI >= 2 && _sim->RSSI <= 7) {
        _sim->Signal = 1;
        _sim->NetTech = 4;
    } else if (_sim->RSSI >= 8 && _sim->RSSI <= 15) {
        _sim->Signal = 2;
        _sim->NetTech = 4;
    } else if (_sim->RSSI >= 16 && _sim->RSSI <= 23) {
        _sim->Signal = 3;
        _sim->NetTech = 4;
    } else if (_sim->RSSI >= 24 && _sim->RSSI <= 31) {
        _sim->Signal = 4;
        _sim->NetTech = 4;
    }

    return SIM7682S_OK;
}
