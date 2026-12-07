/*
 * traffic_fsm.c
 *
 *  Created on: Nov 25, 2026
 *      Author: nerimensahli
 */

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "traffic_fsm.h"
#include "traffic_light.h"
#include "pedestrian_light.h"
#include "train_interruption.h"

SemaphoreHandle_t xPedestrianSemaphore  = NULL;
SemaphoreHandle_t xTrainSemaphore       = NULL;
SemaphoreHandle_t xTrainPassedSemaphore = NULL;

static volatile TrafficMode_t trafficMode = MODE_DAY;

static void    TrafficFSM_Task(void *argument);
static void    Train_Sequence(void);
static uint8_t WaitPhase(uint32_t ms);
static void    SetStatus(TrafficState_t s, uint32_t durationMs);
static SemaphoreHandle_t xStatusMutex = NULL;
static FsmStatus_t       fsmStatus    = { ST_GREEN, 0 };

void TrafficFSM_Init(void)
{
    xPedestrianSemaphore  = xSemaphoreCreateBinary();
    xTrainSemaphore       = xSemaphoreCreateBinary();
    xTrainPassedSemaphore = xSemaphoreCreateBinary();
    xStatusMutex          = xSemaphoreCreateMutex();


    if ((xPedestrianSemaphore == NULL) || (xTrainSemaphore == NULL) ||
        (xTrainPassedSemaphore == NULL) || (xStatusMutex == NULL))
    {
        Error_Handler();
    }

    if (xTaskCreate(TrafficFSM_Task, "TrafficFSM", 256, NULL, 2, NULL) != pdPASS)
    {
        Error_Handler();
    }
}

void TrafficFSM_SetMode(TrafficMode_t mode) { trafficMode = mode; }
TrafficMode_t TrafficFSM_GetMode(void)      { return trafficMode; }

static void SetStatus(TrafficState_t s, uint32_t durationMs)
{
    xSemaphoreTake(xStatusMutex, portMAX_DELAY);
    fsmStatus.state        = s;
    fsmStatus.phaseEndTick = durationMs ? (xTaskGetTickCount() + pdMS_TO_TICKS(durationMs)) : 0;
    xSemaphoreGive(xStatusMutex);
}

void TrafficFSM_GetStatus(FsmStatus_t *out)
{
    xSemaphoreTake(xStatusMutex, portMAX_DELAY);
    *out = fsmStatus;
    xSemaphoreGive(xStatusMutex);
}

static uint8_t WaitPhase(uint32_t ms)
{
    if (xSemaphoreTake(xTrainSemaphore, pdMS_TO_TICKS(ms)) == pdTRUE)
    {
        Train_Sequence();
        return 1;
    }
    return 0;
}

static void Train_Sequence(void)
{
    xSemaphoreTake(xTrainPassedSemaphore, 0);

    SetStatus(ST_TRAIN_WARNING, T_TRAIN_WARNING_MS);
    Buzzer_On();
    TrafficLight_Set(LIGHT_ORANGE);
    PedLight_Set(PED_RED);
    vTaskDelay(pdMS_TO_TICKS(T_TRAIN_WARNING_MS));

    SetStatus(ST_TRAIN_CLOSING, 0);
    TrafficLight_Set(LIGHT_RED);
    Barrier_Close();

    SetStatus(ST_TRAIN_PASSING, 0);
        xSemaphoreTake(xTrainPassedSemaphore, portMAX_DELAY);

        {
            TickType_t clearStart = 0;
            uint8_t    wasClear   = 0;

            for (;;)
            {
                if (IrSensor_Read(1) || IrSensor_Read(2))
                {
                    wasClear = 0;
                }
                else
                {
                    if (!wasClear)
                    {
                        wasClear   = 1;
                        clearStart = xTaskGetTickCount();
                    }
                    if ((xTaskGetTickCount() - clearStart) >= pdMS_TO_TICKS(T_TRAIN_CLEAR_MS))
                    {
                        break;
                    }
                }
                vTaskDelay(pdMS_TO_TICKS(50));
            }
        }
    SetStatus(ST_TRAIN_OPENING, 0);
    Barrier_Open();
    Buzzer_Off();

    xSemaphoreTake(xTrainSemaphore, 0);
    xSemaphoreTake(xPedestrianSemaphore, 0);
}


static void TrafficFSM_Task(void *argument)
{
    TrafficState_t state = ST_GREEN;

    for (;;)
    {
        switch (state)
        {
            case ST_GREEN:
                TrafficLight_Set(LIGHT_GREEN);
                PedLight_Set(PED_RED);

                if (trafficMode == MODE_DAY)
                {
                    SetStatus(ST_GREEN, T_GREEN_DAY_MS);
                    if (!WaitPhase(T_GREEN_DAY_MS))
                    {
                        state = ST_ORANGE_1;
                    }
                }
                else
                {
                    SetStatus(ST_GREEN, 0);
                    while (trafficMode == MODE_NIGHT)
                    {
                        if (WaitPhase(T_NIGHT_POLL_MS))
                        {
                            break;
                        }
                        if (xSemaphoreTake(xPedestrianSemaphore, 0) == pdTRUE)
                        {
                            state = ST_ORANGE_1;
                            break;
                        }
                    }
                }
                break;

            case ST_ORANGE_1:
                SetStatus(ST_ORANGE_1, T_ORANGE_MS);
                TrafficLight_Set(LIGHT_ORANGE);
                PedLight_Set(PED_RED);
                state = WaitPhase(T_ORANGE_MS) ? ST_GREEN : ST_RED;
                break;

            case ST_RED:
                SetStatus(ST_RED, T_RED_MS);
                TrafficLight_Set(LIGHT_RED);
                PedLight_Set(PED_GREEN);
                state = WaitPhase(T_RED_MS) ? ST_GREEN : ST_ORANGE_2;
                break;

            case ST_ORANGE_2:
                SetStatus(ST_ORANGE_2, T_ORANGE_MS);
                TrafficLight_Set(LIGHT_ORANGE);
                PedLight_Set(PED_RED);
                if (!WaitPhase(T_ORANGE_MS))
                {
                    xSemaphoreTake(xPedestrianSemaphore, 0);
                }
                state = ST_GREEN;
                break;

            default:
                state = ST_GREEN;
                break;
        }
    }
}
