/*
 * traffic_light.c
 *
 *  Created on: Nov 21, 2026
 *      Author: nerimensahli
 */


#include "traffic_light.h"

#define CAR_PORT          GPIOE

#define CAR1_RED_PIN      GPIO_PIN_7
#define CAR1_YELLOW_PIN   GPIO_PIN_8
#define CAR1_GREEN_PIN    GPIO_PIN_9
#define CAR2_RED_PIN      GPIO_PIN_10
#define CAR2_YELLOW_PIN   GPIO_PIN_11
#define CAR2_GREEN_PIN    GPIO_PIN_12

#define CAR_ALL_PINS  (CAR1_RED_PIN | CAR1_YELLOW_PIN | CAR1_GREEN_PIN | \
                       CAR2_RED_PIN | CAR2_YELLOW_PIN | CAR2_GREEN_PIN)

void TrafficLight_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();

    HAL_GPIO_WritePin(CAR_PORT, CAR_ALL_PINS, GPIO_PIN_RESET);

    gpio.Pin   = CAR_ALL_PINS;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(CAR_PORT, &gpio);
}

void TrafficLight_Set(LightColor_t color)
{
    HAL_GPIO_WritePin(CAR_PORT, CAR_ALL_PINS, GPIO_PIN_RESET);

    switch (color)
    {
        case LIGHT_GREEN:
            HAL_GPIO_WritePin(CAR_PORT, CAR1_GREEN_PIN | CAR2_GREEN_PIN, GPIO_PIN_SET);
            break;
        case LIGHT_ORANGE:
            HAL_GPIO_WritePin(CAR_PORT, CAR1_YELLOW_PIN | CAR2_YELLOW_PIN, GPIO_PIN_SET);
            break;
        case LIGHT_RED:
            HAL_GPIO_WritePin(CAR_PORT, CAR1_RED_PIN | CAR2_RED_PIN, GPIO_PIN_SET);
            break;
        default:
            break;
    }
}
