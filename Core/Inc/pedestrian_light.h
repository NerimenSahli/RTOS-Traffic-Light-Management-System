/*
 * pedestrian_light.h
 *
 *  Created on: Nov 22, 2026
 *      Author: nerimensahli
 */

#ifndef INC_PEDESTRIAN_LIGHT_H_
#define INC_PEDESTRIAN_LIGHT_H_

#include "stm32f4xx_hal.h"

typedef enum
{
    PED_OFF,
    PED_RED,
    PED_GREEN
} PedColor_t;

//les fonctions pour le feu
void PedLight_Init(void);
void PedLight_Set(PedColor_t color);

//les fonctions pour les boutons
void PedButton_Init(void);
void PedButton_OnEdge(uint16_t GPIO_Pin);
#endif /* INC_PEDESTRIAN_LIGHT_H_ */
