/*
 * pedestrian_light.c
 *
 *  Created on: Nov 22, 2026
 *      Author: nerimensahli
 */

#include "pedestrian_light.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "traffic_fsm.h"

/* ---------- Pedestrian lights ---------- */

#define PED_PORT          GPIOD

#define PED1_RED_PIN      GPIO_PIN_0
#define PED1_GREEN_PIN    GPIO_PIN_1
#define PED2_RED_PIN      GPIO_PIN_2
#define PED2_GREEN_PIN    GPIO_PIN_3

#define PED_ALL_PINS  (PED1_RED_PIN | PED1_GREEN_PIN | \
                       PED2_RED_PIN | PED2_GREEN_PIN)

void PedLight_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOD_CLK_ENABLE();

    HAL_GPIO_WritePin(PED_PORT, PED_ALL_PINS, GPIO_PIN_RESET);

    gpio.Pin   = PED_ALL_PINS;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(PED_PORT, &gpio);
}

void PedLight_Set(PedColor_t color)
{
    HAL_GPIO_WritePin(PED_PORT, PED_ALL_PINS, GPIO_PIN_RESET);

    switch (color)
    {
        case PED_RED:
            HAL_GPIO_WritePin(PED_PORT, PED1_RED_PIN | PED2_RED_PIN, GPIO_PIN_SET);
            break;
        case PED_GREEN:
            HAL_GPIO_WritePin(PED_PORT, PED1_GREEN_PIN | PED2_GREEN_PIN, GPIO_PIN_SET);
            break;
        default:
            break;
    }
}

/* ---------- Pedestrian button (EXTI) PD6 ---------- */

#define PED_BTN_PORT         GPIOD
#define PED_BTN_PIN          GPIO_PIN_6
#define PED_BTN_PRESSED      GPIO_PIN_RESET
#define PED_BTN_PULL         GPIO_PULLUP
#define PED_BTN_IRQ          EXTI9_5_IRQn
#define PED_BTN_IRQ_HANDLER  EXTI9_5_IRQHandler

#define PED_BTN_DEBOUNCE_MS  30

static volatile uint8_t  pedCandidate = 0;
static volatile uint32_t pedPressTick = 0;

void PedButton_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOD_CLK_ENABLE();

    gpio.Pin  = PED_BTN_PIN;
    gpio.Mode = GPIO_MODE_IT_RISING_FALLING;
    gpio.Pull = PED_BTN_PULL;
    HAL_GPIO_Init(PED_BTN_PORT, &gpio);

    HAL_NVIC_SetPriority(PED_BTN_IRQ, 5, 0);
    HAL_NVIC_EnableIRQ(PED_BTN_IRQ);
}

void PED_BTN_IRQ_HANDLER(void)
{
    HAL_GPIO_EXTI_IRQHandler(PED_BTN_PIN);
}

void PedButton_OnEdge(uint16_t GPIO_Pin)
{
    if (GPIO_Pin != PED_BTN_PIN)
    {
        return;
    }

    uint32_t now = HAL_GetTick();

    if (HAL_GPIO_ReadPin(PED_BTN_PORT, PED_BTN_PIN) == PED_BTN_PRESSED)
    {
        pedPressTick = now;
        pedCandidate = 1;
    }
    else
    {
        if (pedCandidate && ((now - pedPressTick) >= PED_BTN_DEBOUNCE_MS))
        {
            if (xPedestrianSemaphore != NULL)
            {
                BaseType_t woken = pdFALSE;
                xSemaphoreGiveFromISR(xPedestrianSemaphore, &woken);
                portYIELD_FROM_ISR(woken);
            }
        }
        pedCandidate = 0;
    }
}


