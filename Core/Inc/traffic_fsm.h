/*
 * traffic_fsm.h
 *
 *  Created on: Nov 25, 2026
 *      Author: nerimensahli
 */
#ifndef INC_TRAFFIC_FSM_H
#define INC_TRAFFIC_FSM_H

#include "FreeRTOS.h"
#include "semphr.h"

typedef enum
{
    MODE_DAY,
    MODE_NIGHT
} TrafficMode_t;

typedef enum
{
    ST_GREEN,
    ST_ORANGE_1,
    ST_RED,
    ST_ORANGE_2,
    ST_TRAIN_WARNING,
    ST_TRAIN_CLOSING,
    ST_TRAIN_PASSING,
    ST_TRAIN_OPENING
} TrafficState_t;

typedef struct
{
    TrafficState_t state;
    TickType_t     phaseEndTick;
} FsmStatus_t;

/* Durations */
#define T_GREEN_DAY_MS     3000U
#define T_ORANGE_MS        1000U
#define T_RED_MS           2000U
#define T_NIGHT_POLL_MS    100U
#define T_TRAIN_WARNING_MS   3000U
#define T_TRAIN_CLEAR_MS      1500U

extern SemaphoreHandle_t xPedestrianSemaphore;
extern SemaphoreHandle_t xTrainSemaphore;
extern SemaphoreHandle_t xTrainPassedSemaphore;

void          TrafficFSM_Init(void);
void          TrafficFSM_SetMode(TrafficMode_t mode);
TrafficMode_t TrafficFSM_GetMode(void);
void          TrafficFSM_GetStatus(FsmStatus_t *out);

#endif /* INC_TRAFFIC_FSM_H_ */
