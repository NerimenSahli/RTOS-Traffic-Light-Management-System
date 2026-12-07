/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "traffic_light.h"
#include "pedestrian_light.h"
#include "train_interruption.h"
#include "uart_comm.h"
#include "traffic_fsm.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
SemaphoreHandle_t xPedestrianRequestSemaphore = NULL;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

//void GreenLED_Task(void *pvParameters);
//void OrangeLED_Task(void *pvParameters);

void PedestrianButton_Task(void *argument);

void TrafficLight_Task(void *pvParameters);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */


  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */

  /* Create FreeRTOS Task for Green LED (PD12) */
  // xTaskCreate(GreenLED_Task, "GreenLED", 128, NULL, 1, NULL);

   /* Create FreeRTOS Task for Orange LED (PD13) */
   //xTaskCreate(OrangeLED_Task, "OrangeLED", 128, NULL, 1, NULL);

  TrafficLight_Init();
  PedLight_Init();
  Buzzer_Init();
  Barrier_Init();
  TrafficFSM_Init();
  UartComm_Init();
  PedButton_Init();
  IrSensor_Init();
  vTaskStartScheduler();

  //Barrier_Init();
  //Buzzer_Init();
  //IrSensor_Init();

   /* Create pedestrian request semaphore */
   // xPedestrianRequestSemaphore = xSemaphoreCreateBinary();

   /**if (xPedestrianRequestSemaphore == NULL)
   {
       Error_Handler();
   }**/

   /* Create FreeRTOS Task for Traffic Light FSM */
   //xTaskCreate(TrafficLight_Task, "TrafficLight", 128, NULL, 1, NULL);

   /* Create FreeRTOS Task for Pedestrian Button */
   //xTaskCreate(PedestrianButton_Task, "PedButton", 128, NULL, 1, NULL);

   /* Start FreeRTOS Scheduler */
   //vTaskStartScheduler();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */


  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 100;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pin : PED_BUTTON_Pin */
  GPIO_InitStruct.Pin = PED_BUTTON_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(PED_BUTTON_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PD12 PD13 PD14 PD15 */
  GPIO_InitStruct.Pin = GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    PedButton_OnEdge(GPIO_Pin);
    IrSensor_OnEdge(GPIO_Pin);
}

/*void GreenLED_Task(void *pvParameters)
{
  for(;;)
  {
    HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12); // Toggles Green LED
    vTaskDelay(pdMS_TO_TICKS(500));        // Delay 500ms using FreeRTOS kernel
  }
}

void OrangeLED_Task(void *pvParameters)
{
  for(;;)
  {
    HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_13); // Toggles Orange LED
    vTaskDelay(pdMS_TO_TICKS(1000));       // Delay 1000ms using FreeRTOS kernel
  }
}*/

void TrafficLight_Task(void *argument)
{
    for (;;)
    {
        // STATE 1: Cars GREEN
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET);

        vTaskDelay(pdMS_TO_TICKS(5000));


        // STATE 2: Cars YELLOW
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);

        vTaskDelay(pdMS_TO_TICKS(2000));


        // STATE 3: Cars RED
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);

        vTaskDelay(pdMS_TO_TICKS(5000));


        // Check whether a pedestrian request is waiting
        if (xSemaphoreTake(xPedestrianRequestSemaphore, 0) == pdTRUE)
        {
            // STATE 4: Pedestrian GREEN, Cars remain RED
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_SET);

            vTaskDelay(pdMS_TO_TICKS(15000));

            // Pedestrian GREEN OFF
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET);

            // Clear any additional requests received during crossing
            while (xSemaphoreTake(xPedestrianRequestSemaphore, 0) == pdTRUE)
            {
                // Discard pending requests during this crossing
            }
        }
    }
}

void PedestrianButton_Task(void *argument)
{
    for (;;)
    {
        // Check if the button is pressed
        if (HAL_GPIO_ReadPin(PED_BUTTON_GPIO_Port, PED_BUTTON_Pin) == GPIO_PIN_RESET)
        {
            // Debounce: wait 30 ms
            vTaskDelay(pdMS_TO_TICKS(30));

            // Check again to confirm the press
            if (HAL_GPIO_ReadPin(PED_BUTTON_GPIO_Port, PED_BUTTON_Pin) == GPIO_PIN_RESET)
            {
                // Register pedestrian request
                xSemaphoreGive(xPedestrianRequestSemaphore);

                // Wait until the button is released
                while (HAL_GPIO_ReadPin(PED_BUTTON_GPIO_Port, PED_BUTTON_Pin) == GPIO_PIN_RESET)
                {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }

                // Debounce the release
                vTaskDelay(pdMS_TO_TICKS(30));
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
