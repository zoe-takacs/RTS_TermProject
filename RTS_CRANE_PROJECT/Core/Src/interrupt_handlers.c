/*
 * interrupt_handlers.c
 *
 *  Created on: Nov 26, 2025
 *      Author: Zoe
 */

#include <stdint.h>
#include <main.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"
#include "crane.h"
#include "timers.h"
#include "queue.h"

extern TIM_HandleTypeDef htim2;
extern osThreadId_t vert_motor_controller_handle;
extern osThreadId_t rot_motor_controller_handle;
extern osThreadId_t auto_motor_controller_handle;
extern osThreadId_t calibration_task_handle;

extern TimerHandle_t pwmTimer1_Up_Handle;
extern TimerHandle_t pwmTimer1_Down_Handle;
extern TimerHandle_t pwmTimer2_Right_Handle;
extern TimerHandle_t pwmTimer2_Left_Handle;

extern uint8_t capturing;
extern uint32_t echo_rising;
extern uint32_t echo_falling;

extern QueueHandle_t usartQueue;

int mode = MANUAL;
int in_error_state = 0;
char msg[50];
volatile uint8_t pwm_enable_up = 1;
volatile uint8_t pwm_enable_down = 1;
volatile uint8_t pwm_enable_right = 1;
volatile uint8_t pwm_enable_left = 1;

extern void add_msg_to_queue(int instruction);

void rot_motor_right(void){
	RotServo_SetPulseUs(1400);
	add_msg_to_queue(RIGHT);
}

void rot_motor_left(void){
	RotServo_SetPulseUs(1600);
	add_msg_to_queue(LEFT);
}

void vert_motor_up(void){
	VertServo_SetPulseUs(1400);
	add_msg_to_queue(UP);
}

void vert_motor_down(void){
	VertServo_SetPulseUs(1600);
	add_msg_to_queue(DOWN);
}

void vert_motor_stop(void){
	VertServo_SetPulseUs(1500);
	add_msg_to_queue(STOP);
}

void rot_motor_stop(void){
	RotServo_SetPulseUs(1500);
	add_msg_to_queue(STOP);
}

void change_mode(void){
	mode = (mode + 1) % 3;
	switch(mode){
		case(MANUAL):
		snprintf(msg, sizeof(msg), "Mode = MANUAL\r\n");
			break;
		case(AUTO):
			snprintf(msg, sizeof(msg), "Mode = AUTO\r\n");
			break;
		case(CALIBRATION):
			snprintf(msg, sizeof(msg), "Mode = CALIBRATION\r\n");
			break;
		default:
			snprintf(msg, sizeof(msg), "Mode = UNKNOWN\r\n");
			break;
	}
	send_usart(msg);
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        __HAL_TIM_CLEAR_IT(&htim2, TIM_IT_CC1);

        if (capturing == 0)
        {
            echo_rising = HAL_TIM_ReadCapturedValue(&htim2, TIM_CHANNEL_1);

            TIM_IC_InitTypeDef sConfig = {0};
            sConfig.ICPolarity = TIM_INPUTCHANNELPOLARITY_FALLING;
            sConfig.ICSelection = TIM_ICSELECTION_DIRECTTI;
            HAL_TIM_IC_ConfigChannel(&htim2, &sConfig, TIM_CHANNEL_1);

            capturing = 1;
        }
        else if (capturing == 1)
        {
            echo_falling = HAL_TIM_ReadCapturedValue(&htim2, TIM_CHANNEL_1);
            capturing = 2;

            // restore rising edge for next measurement
            TIM_IC_InitTypeDef sConfig = {0};
            sConfig.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
            sConfig.ICSelection = TIM_ICSELECTION_DIRECTTI;
            HAL_TIM_IC_ConfigChannel(&htim2, &sConfig, TIM_CHANNEL_1);
        }
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (GPIO_Pin == mode_btn_Pin)
    {
         change_mode();
         in_error_state = 0;
    }
    else if (GPIO_Pin == vert_btn_Pin && (mode == MANUAL))
    {
        // Resume task from ISR
        xHigherPriorityTaskWoken = xTaskResumeFromISR(vert_motor_controller_handle);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
    else if (GPIO_Pin == rot_btn_Pin && (mode == MANUAL))
    {
        xHigherPriorityTaskWoken = xTaskResumeFromISR(rot_motor_controller_handle);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
    else if (GPIO_Pin == auto_btn_Pin && mode == AUTO)
    {
    	xHigherPriorityTaskWoken = xTaskResumeFromISR(auto_motor_controller_handle);
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }else if (GPIO_Pin == auto_btn_Pin && mode == CALIBRATION){
    	xHigherPriorityTaskWoken = xTaskResumeFromISR(calibration_task_handle);
    	portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }else if(GPIO_Pin == limit_sw_Pin && !in_error_state && mode != CALIBRATION){
    	in_error_state = 1;
    	mode = ERROR_MODE;
    	snprintf(msg, sizeof(msg), "Mode = ERROR: Limit Switch Hit\r\n");
    	send_usart(msg);
    }
}

void vPWM_Timer1_Up_Callback(TimerHandle_t xTimer)
{
    // Toggle PWM enable flag
	pwm_enable_up = !pwm_enable_up;

    if(pwm_enable_up)
    {
    	vert_motor_up();
    }
    else
    {
    	vert_motor_stop();
    }
}

void vPWM_Timer1_Down_Callback(TimerHandle_t xTimer)
{
    // Toggle PWM enable flag
	pwm_enable_down = !pwm_enable_down;

    if(pwm_enable_down)
    {
    	vert_motor_down();
    }
    else
    {
    	vert_motor_stop();
    }
}

void vPWM_Timer2_Right_Callback(TimerHandle_t xTimer)
{
    // Toggle PWM enable flag
	pwm_enable_left = !pwm_enable_left;

    if(pwm_enable_left)
    {
    	rot_motor_right();
    }
    else
    {
    	rot_motor_stop();
    }
}

void vPWM_Timer2_Left_Callback(TimerHandle_t xTimer)
{
    // Toggle PWM enable flag
	pwm_enable_right = !pwm_enable_right;

    if(pwm_enable_right)
    {
    	rot_motor_left();
    }
    else
    {
    	rot_motor_stop();
    }
}
