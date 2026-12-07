/*
 * uart_comm.c
 *
 *  Created on: Nov 28, 2026
 *      Author: nerimensahli
 */


#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "uart_comm.h"
#include "traffic_fsm.h"
#include "train_interruption.h"
#include <string.h>

#define UART_PORT      GPIOB
#define UART_TX_PIN    GPIO_PIN_6    /* USART1_TX */
#define UART_RX_PIN    GPIO_PIN_7    /* USART1_RX */
#define STATUS_PERIOD_MS  200U

static UART_HandleTypeDef huart1;
/* ---------- Reception of commands: "M,D\n" and "M,N\n" ---------- */
static uint8_t rxByte;
static char    rxLine[16];
static uint8_t rxLen = 0;

void USART1_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart1);
}

/* Called by HAL each time one byte has been received (ISR context) */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1)
    {
        return;
    }

    if ((rxByte == '\n') || (rxByte == '\r'))
    {
        rxLine[rxLen] = '\0';

        if (strcmp(rxLine, "M,D") == 0)
        {
            TrafficFSM_SetMode(MODE_DAY);
        }
        else if (strcmp(rxLine, "M,N") == 0)
        {
            TrafficFSM_SetMode(MODE_NIGHT);
        }
        rxLen = 0;
    }
    else if (rxLen < (sizeof(rxLine) - 1U))
    {
        rxLine[rxLen++] = (char)rxByte;
    }

    HAL_UART_Receive_IT(huart, &rxByte, 1);      /* wait for the next byte */
}

/* Restart reception after an overrun or framing error */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        HAL_UART_Receive_IT(huart, &rxByte, 1);
    }
}
typedef struct
{
    const char *code;
    char        cars;
    char        ped;
    char        barrier;
    uint8_t     buzzer;
} StateInfo_t;

static const StateInfo_t stateInfo[] =
{
    /* ST_GREEN         */ { "G",  'G', 'R', 'O', 0 },
    /* ST_ORANGE_1      */ { "O1", 'O', 'R', 'O', 0 },
    /* ST_RED           */ { "R",  'R', 'G', 'O', 0 },
    /* ST_ORANGE_2      */ { "O2", 'O', 'R', 'O', 0 },
    /* ST_TRAIN_WARNING */ { "TW", 'O', 'R', 'O', 1 },
    /* ST_TRAIN_CLOSING */ { "TC", 'R', 'R', 'M', 1 },
    /* ST_TRAIN_PASSING */ { "TP", 'R', 'R', 'C', 1 },
    /* ST_TRAIN_OPENING */ { "TO", 'R', 'R', 'M', 1 },
};

static void UartTx_Task(void *argument)
{
    char        buf[64];
    FsmStatus_t st;

    for (;;)
    {
        TrafficFSM_GetStatus(&st);
        const StateInfo_t *info = &stateInfo[st.state];

        /* Seconds left in the current phase (0 if no timer) */
        uint32_t seconds = 0;
        if (st.phaseEndTick != 0)
        {
            int32_t left = (int32_t)(st.phaseEndTick - xTaskGetTickCount());
            if (left > 0)
            {
                uint32_t ms = ((uint32_t)left * 1000U) / configTICK_RATE_HZ;
                seconds = (ms + 999U) / 1000U;
            }
        }

        int n = snprintf(buf, sizeof(buf), "S,%c,%s,%c,%c,%c,%u,%u,%u,%lu\n",
                         (TrafficFSM_GetMode() == MODE_DAY) ? 'D' : 'N',
                         info->code, info->cars, info->ped, info->barrier,
                         (unsigned)info->buzzer,
                         (unsigned)IrSensor_Read(1), (unsigned)IrSensor_Read(2),
                         (unsigned long)seconds);

        HAL_UART_Transmit(&huart1, (uint8_t *)buf, (uint16_t)n, 50);
        vTaskDelay(pdMS_TO_TICKS(STATUS_PERIOD_MS));
    }
}

void UartComm_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_USART1_CLK_ENABLE();

    gpio.Pin       = UART_TX_PIN | UART_RX_PIN;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Speed     = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(UART_PORT, &gpio);

    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = 115200;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }
    HAL_NVIC_SetPriority(USART1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
    HAL_UART_Receive_IT(&huart1, &rxByte, 1);

    if (xTaskCreate(UartTx_Task, "UartTx", 384, NULL, 1, NULL) != pdPASS)
    {
        Error_Handler();
    }
}
