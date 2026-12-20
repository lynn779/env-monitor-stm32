/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "env_sensors.h"
#include "env_report.h"
#include "oled.h"
#include "encoder.h"
#include "fan.h"
#include "queue.h"
#include "usart.h"
#include <string.h>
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
/* USER CODE BEGIN Variables */
#define SAMPLE_DEPTH 4
static QueueHandle_t samples, screens, reports;
static StaticQueue_t sampleQueue, screenQueue, reportQueue;
static uint8_t sampleStorage[SAMPLE_DEPTH * sizeof(EnvSample)];
static uint8_t screenStorage[sizeof(EnvState)], reportStorage[sizeof(EnvState)];
static volatile uint32_t dropped;
static DisplayStats displayStats;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for ctrlTask */
osThreadId_t ctrlTaskHandle;
const osThreadAttr_t ctrlTask_attributes = {
  .name = "ctrlTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for sensorTask */
osThreadId_t sensorTaskHandle;
const osThreadAttr_t sensorTask_attributes = {
  .name = "sensorTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for displayTask */
osThreadId_t displayTaskHandle;
const osThreadAttr_t displayTask_attributes = {
  .name = "displayTask",
  .stack_size = 384 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for commaTask */
osThreadId_t commaTaskHandle;
const osThreadAttr_t commaTask_attributes = {
  .name = "commaTask",
  .stack_size = 384 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartCtrlTask(void *argument);
void StartSensorTask(void *argument);
void StartDisplayTask(void *argument);
void StartCommaTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName);

/* USER CODE BEGIN 4 */
void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName)
{
  (void)xTask;
  (void)pcTaskName;
  Error_Handler();
}
/* USER CODE END 4 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  Bus_Init();
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  samples = xQueueCreateStatic(SAMPLE_DEPTH, sizeof(EnvSample), sampleStorage, &sampleQueue);
  screens = xQueueCreateStatic(1, sizeof(EnvState), screenStorage, &screenQueue);
  reports = xQueueCreateStatic(1, sizeof(EnvState), reportStorage, &reportQueue);
  if (!samples || !screens || !reports) Error_Handler();
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of ctrlTask */
  ctrlTaskHandle = osThreadNew(StartCtrlTask, NULL, &ctrlTask_attributes);

  /* creation of sensorTask */
  sensorTaskHandle = osThreadNew(StartSensorTask, NULL, &sensorTask_attributes);

  /* creation of displayTask */
  displayTaskHandle = osThreadNew(StartDisplayTask, NULL, &displayTask_attributes);

  /* creation of commaTask */
  commaTaskHandle = osThreadNew(StartCommaTask, NULL, &commaTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  if (!defaultTaskHandle || !ctrlTaskHandle || !sensorTaskHandle ||
      !displayTaskHandle || !commaTaskHandle) Error_Handler();
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  osThreadExit();
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartCtrlTask */
/**
* @brief Function implementing the ctrlTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartCtrlTask */
void StartCtrlTask(void *argument)
{
  /* USER CODE BEGIN StartCtrlTask */
  EnvState state = {0};
  EnvSample event;
  if (osKernelGetTickFreq() != 1000u) Error_Handler();
  if (!env_init(&state.control, PWM_MIN_PERCENT)) Error_Handler();
  Fan_Init();
  Encoder_Init();
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    uint32_t now = osKernelGetTickCount();
    UBaseType_t count = uxQueueMessagesWaiting(samples);
    bool backlog = count > 1;
    while (count--) {
      if (xQueueReceive(samples, &event, 0) == pdPASS)
        env_accept(&state, &event, now, backlog);
    }
    uint8_t pwm = env_step(&state, now, Encoder_KeyPressed() != 0, Encoder_TakeDelta());
    if (pwm != Fan_GetPercent()) Fan_SetPercent(pwm);
    state.pwm = Fan_GetPercent();
    xQueueOverwrite(screens, &state);
    xQueueOverwrite(reports, &state);
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(10));
  }
  /* USER CODE END StartCtrlTask */
}

/* USER CODE BEGIN Header_StartSensorTask */
/**
* @brief Function implementing the sensorTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartSensorTask */
void StartSensorTask(void *argument)
{
  /* USER CODE BEGIN StartSensorTask */
  EnvSample sample = {0};
  osDelay(30);
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    Sensors_Poll(&sample);
    if (xQueueSend(samples, &sample, 0) != pdPASS) ++dropped;
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(500));
  }
  /* USER CODE END StartSensorTask */
}

/* USER CODE BEGIN Header_StartDisplayTask */
/**
* @brief Function implementing the displayTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartDisplayTask */
void StartDisplayTask(void *argument)
{
  /* USER CODE BEGIN StartDisplayTask */
  EnvState state;
  DisplayStats stats = {0};
  char rows[8][17];
  osDelay(100);
  for (;;) {
    if (!stats.addr && OLED_Init() == HAL_OK) stats.addr = OLED_Address();
    if (stats.addr && xQueuePeek(screens, &state, 0) == pdPASS) {
      env_screen(&state, rows);
      for (uint8_t p = 0; p < 8; ++p) OLED_ShowString(0, p, rows[p]);
      uint32_t start = HAL_GetTick();
      if (OLED_Refresh() != HAL_OK) stats.addr = 0;
      if (stats.addr && OLED_Payload()) {
        stats.bytes = OLED_Payload();
        stats.refresh_ms = HAL_GetTick() - start;
        if (stats.refresh_ms > stats.max_refresh_ms) stats.max_refresh_ms = stats.refresh_ms;
      }
    }
    if (!stats.addr) ++stats.errors;
    taskENTER_CRITICAL();
    displayStats = stats;
    taskEXIT_CRITICAL();
    osDelay(stats.addr ? 100 : 1000);
  }
  /* USER CODE END StartDisplayTask */
}

/* USER CODE BEGIN Header_StartCommaTask */
/**
* @brief Function implementing the commaTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartCommaTask */
void StartCommaTask(void *argument)
{
  /* USER CODE BEGIN StartCommaTask */
  static char line[CSV_SIZE];
  EnvState state;
  Diagnostics diag = {0};
  if (HAL_UART_Transmit(&huart1, (uint8_t *)csv_header, strlen(csv_header), 100) != HAL_OK)
    ++diag.uart_errors;
  osDelay(350);
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    if (xQueuePeek(reports, &state, 0) == pdPASS) {
      taskENTER_CRITICAL();
      diag.display = displayStats;
      diag.dropped = dropped;
      taskEXIT_CRITICAL();
      diag.bus = Bus_Stats();
      diag.heap_min = xPortGetMinimumEverFreeHeapSize();
      diag.stack_free[0] = osThreadGetStackSpace(ctrlTaskHandle);
      diag.stack_free[1] = osThreadGetStackSpace(sensorTaskHandle);
      diag.stack_free[2] = osThreadGetStackSpace(displayTaskHandle);
      diag.stack_free[3] = osThreadGetStackSpace(commaTaskHandle);
      int n = env_csv(&state, &diag, line);
      if (n <= 0 || n >= CSV_SIZE ||
          HAL_UART_Transmit(&huart1, (uint8_t *)line, (uint16_t)n, 100) != HAL_OK)
        ++diag.uart_errors;
    }
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(1000));
  }
  /* USER CODE END StartCommaTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

