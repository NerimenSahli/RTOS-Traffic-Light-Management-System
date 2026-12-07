/*
 * traffic_light.h
 *
 *  Created on: Nov 21, 2026
 *      Author: nerimensahli
 */

#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include "stm32f4xx_hal.h"

typedef enum
{
    LIGHT_OFF,
    LIGHT_GREEN,
    LIGHT_ORANGE,
    LIGHT_RED
} LightColor_t;

void TrafficLight_Init(void);
void TrafficLight_Set(LightColor_t color);

#endif /* INC_TRAFFIC_LIGHT_H_ */
