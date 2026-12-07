/*
 * train_interruption.c
 *
 *  Created on: Nov 22, 2026
 *      Author: nerimensahli
 */

#include "train_interruption.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "traffic_fsm.h"
/* ---------- BUZZER PE13 ---------- */

#define BUZZER_PORT   GPIOE
#define BUZZER_PIN    GPIO_PIN_13

void Buzzer_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();

    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);

    gpio.Pin   = BUZZER_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BUZZER_PORT, &gpio);
}

void Buzzer_On(void)
{
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
}

void Buzzer_Off(void)
{
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
}

/* ---------- Barriers (TIM3 PWM) PB4 PB5 ---------- */

#define SERVO_PORT        GPIOB
#define SERVO1_PIN        GPIO_PIN_4
#define SERVO2_PIN        GPIO_PIN_5

#define SERVO_PERIOD_US   20000U
#define SERVO_OPEN_US     700U
#define SERVO_CLOSED_US   2000U

#define SERVO_STEP_US   10U
#define SERVO_STEP_MS   20U

static uint32_t servoCurrentUs = SERVO_OPEN_US;

static TIM_HandleTypeDef htim3;

void Barrier_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_OC_InitTypeDef oc = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();

    gpio.Pin       = SERVO1_PIN | SERVO2_PIN;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF2_TIM3;
    HAL_GPIO_Init(SERVO_PORT, &gpio);

    uint32_t timClk = 2U * HAL_RCC_GetPCLK1Freq();

    htim3.Instance               = TIM3;
    htim3.Init.Prescaler         = (timClk / 1000000U) - 1U;
    htim3.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim3.Init.Period            = SERVO_PERIOD_US - 1U;
    htim3.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_PWM_Init(&htim3);

    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = SERVO_OPEN_US;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_1);
    HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_2);

    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
}

void Barrier_Open(void)
{
    while (servoCurrentUs > SERVO_OPEN_US)
    {
        servoCurrentUs -= SERVO_STEP_US;
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, servoCurrentUs);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, servoCurrentUs);
        vTaskDelay(pdMS_TO_TICKS(SERVO_STEP_MS));    }
}

void Barrier_Close(void)
{
    while (servoCurrentUs < SERVO_CLOSED_US)
    {
        servoCurrentUs += SERVO_STEP_US;
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, servoCurrentUs);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, servoCurrentUs);
        vTaskDelay(pdMS_TO_TICKS(SERVO_STEP_MS));    }
}


/* ---------- IR sensors PA1, PA2 ---------- */

#define IR_PORT          GPIOA
#define IR1_PIN          GPIO_PIN_1
#define IR2_PIN          GPIO_PIN_2
#define IR_GUARD_MS      200U
#define IR_EDGE_MODE     GPIO_MODE_IT_FALLING

static uint32_t ir1Tick = 0;
static uint32_t ir2Tick = 0;

void IrSensor_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    gpio.Pin  = IR1_PIN | IR2_PIN;
    gpio.Mode = IR_EDGE_MODE;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(IR_PORT, &gpio);

    HAL_NVIC_SetPriority(EXTI1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
    HAL_NVIC_SetPriority(EXTI2_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI2_IRQn);
}

void EXTI1_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(IR1_PIN); }
void EXTI2_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(IR2_PIN); }

void IrSensor_OnEdge(uint16_t GPIO_Pin)
{
    BaseType_t woken = pdFALSE;
    uint32_t now = HAL_GetTick();

    if (GPIO_Pin == IR1_PIN)
    {
        if (((now - ir1Tick) > IR_GUARD_MS) && (xTrainSemaphore != NULL))
        {
            ir1Tick = now;
            xSemaphoreGiveFromISR(xTrainSemaphore, &woken);
        }
    }
    else if (GPIO_Pin == IR2_PIN)
    {
        if (((now - ir2Tick) > IR_GUARD_MS) && (xTrainPassedSemaphore != NULL))
        {
            ir2Tick = now;
            xSemaphoreGiveFromISR(xTrainPassedSemaphore, &woken);
        }
    }

    portYIELD_FROM_ISR(woken);
}

uint8_t IrSensor_Read(uint8_t id)
{
    uint16_t pin = (id == 1) ? IR1_PIN : IR2_PIN;
    return (HAL_GPIO_ReadPin(IR_PORT, pin) == GPIO_PIN_RESET) ? 1U : 0U;
}
