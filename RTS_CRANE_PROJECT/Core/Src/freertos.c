/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "crane.h"
#include "queue.h"
#include "timers.h"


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
TaskHandle_t  vert_motor_controller_handle;
TaskHandle_t  rot_motor_controller_handle;
TaskHandle_t  auto_motor_controller_handle;
TaskHandle_t usart_handle;
TaskHandle_t calibration_task_handle;
TimerHandle_t pwmTimer1_Up_Handle;
TimerHandle_t pwmTimer1_Down_Handle;
TimerHandle_t pwmTimer2_Right_Handle;
TimerHandle_t pwmTimer2_Left_Handle;

QueueHandle_t usartQueue;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
extern void vPWM_Timer1_Up_Callback( TimerHandle_t xTimer );
extern void vPWM_Timer1_Down_Callback( TimerHandle_t xTimer );
extern void vPWM_Timer2_Right_Callback( TimerHandle_t xTimer );
extern void vPWM_Timer2_Left_Callback( TimerHandle_t xTimer );
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
//	pwmTimer1_Up_Handle = xTimerCreate(
//		"PWM1_Up_Timer",
//		pdMS_TO_TICKS(10),
//		pdTRUE,
//		(void *)0,
//		vPWM_Timer1_Up_Callback
//	);
//
//	pwmTimer1_Down_Handle = xTimerCreate(
//			"PWM1_Down_Timer",
//			pdMS_TO_TICKS(10),
//			pdTRUE,
//			(void *)0,
//			vPWM_Timer1_Down_Callback
//		);
//
//	pwmTimer2_Right_Handle = xTimerCreate(
//		"PWM2_Right_Timer",
//		pdMS_TO_TICKS(10),
//		pdTRUE,
//		(void *)0,
//		vPWM_Timer2_Right_Callback
//	);
//
//	pwmTimer2_Left_Handle = xTimerCreate(
//		"PWM2_Left_Timer",
//		pdMS_TO_TICKS(10),
//		pdTRUE,
//		(void *)0,
//		vPWM_Timer2_Left_Callback
//	);
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
	usartQueue = xQueueCreate(10, sizeof(char[50]));
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  xTaskCreate(vert_motor_controller_task,
              "VertMotor",
              500,
              NULL,
              osPriorityNormal,
              &vert_motor_controller_handle);

  xTaskCreate(rot_motor_controller_task,
              "RotMotor",
              500,
              NULL,
              osPriorityNormal,
              &rot_motor_controller_handle);

  xTaskCreate(auto_motor_controller_task,
                "AutoTask",
                500,
                NULL,
                osPriorityNormal,
                &auto_motor_controller_handle);

  xTaskCreate(usart_task,
                "USARTTASK",
                256,
                NULL,
                osPriorityNormal,
                &usart_handle);

  xTaskCreate(calibration_task,
              "CalTask",
              500,
              NULL,
              osPriorityNormal,
              &calibration_task_handle);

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
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

