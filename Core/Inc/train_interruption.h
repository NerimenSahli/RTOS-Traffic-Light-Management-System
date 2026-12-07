/*
 * train_interruption.h
 *
 *  Created on: Nov 22, 2026
 *      Author: nerimensahli
 */

#ifndef INC_TRAIN_INTERRUPTION_H_
#define INC_TRAIN_INTERRUPTION_H_

#include "stm32f4xx_hal.h"

void Buzzer_Init(void);
void Buzzer_On(void);
void Buzzer_Off(void);

void Barrier_Init(void);
void Barrier_Open(void);
void Barrier_Close(void);

void    IrSensor_Init(void);
void    IrSensor_OnEdge(uint16_t GPIO_Pin);

uint8_t IrSensor_Read(uint8_t id);

#endif /* INC_TRAIN_INTERRUPTION_H_ */
