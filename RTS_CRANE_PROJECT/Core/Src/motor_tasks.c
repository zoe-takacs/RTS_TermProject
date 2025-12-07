#include "crane.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "queue.h"
#include "timers.h"
#include <math.h>
#include <stdbool.h>
#include "main.h"

extern int mode;

extern TaskHandle_t vert_motor_controller_handle;
extern TaskHandle_t  rot_motor_controller_handle;

extern TimerHandle_t pwmTimer1_Up_Handle_;
extern TimerHandle_t pwmTimer1_Down_Handle_;
extern TimerHandle_t pwmTimer2_Right_Handle_;
extern TimerHandle_t pwmTimer2_Left_Handle_;

extern void vert_motor_stop();
extern void vert_motor_up();
extern void vert_motor_down();
extern void rot_motor_stop();
extern void rot_motor_right();
extern void rot_motor_left();

volatile uint8_t pwm_enable_up_ = 1;
volatile uint8_t pwm_enable_down_ = 1;
volatile uint8_t pwm_enable_right_ = 1;
volatile uint8_t pwm_enable_left_ = 1;

int delay = 0;
bool calibration = false;

extern QueueHandle_t usartQueue;

void add_msg_to_queue(int instruction){
	char msg[25];

	switch(instruction){
		case(UP):
				snprintf(msg, sizeof(msg), "Moving UP\r\n");
			break;
		case(DOWN):
				snprintf(msg, sizeof(msg), "Moving DOWN\r\n");
			break;
		case(LEFT):
				snprintf(msg, sizeof(msg), "Moving LEFT\r\n");
			break;
		case(RIGHT):
				snprintf(msg, sizeof(msg), "Moving RIGHT\r\n");
			break;
		case(STOP):
				snprintf(msg, sizeof(msg), "Motor STOPPED\r\n");
			break;
		default:
			snprintf(msg, sizeof(msg), "Moving UNKNOWN WAY!!\r\n");
			break;
	}
	xQueueSend(usartQueue, &msg, 0);
}

void calibration_task(void *argument){

	vTaskSuspend(NULL);

	for(;;){

		float speed = 5.0f;
		calibration = false;

		while(speed > 1.6f){

			float dist = 5.0f;
			char msg[100];
			pwm_enable_down_ = 1;
			pwm_enable_up_ = 1;

			while((dist = HCSR04_ReadDistanceCm()) > 4.0f || dist == -1.0f){

				pwm_enable_down_ = !pwm_enable_down_;

				snprintf(msg, sizeof(msg), "Height: %f\r\n", dist);
				xQueueSend(usartQueue, &msg, 0);

				if(dist == -1.0f){
					continue;
				}

				if(pwm_enable_down_ && calibration)
				{
					vert_motor_stop();
					vTaskDelay(pdMS_TO_TICKS(delay));
				}
				else
				{
					vert_motor_down();
					vTaskDelay(pdMS_TO_TICKS(10));
				}

			}

			snprintf(msg, sizeof(msg), "Height: %f\r\n", dist);
			xQueueSend(usartQueue, &msg, 0);

			float first_dist = 0.0f;
			float last_dist = 0.0f;
			dist = 0.0f;
			uint32_t t1, t2;

			t1 = HAL_GetTick();
			do {
			    first_dist = HCSR04_ReadDistanceCm();
			    vTaskDelay(pdMS_TO_TICKS(20));
			} while(first_dist < 0);

			while((dist = HCSR04_ReadDistanceCm()) < 11.0f){

				snprintf(msg, sizeof(msg), "Height: %f\r\n", dist);
				xQueueSend(usartQueue, &msg, 0);

				pwm_enable_up_ = !pwm_enable_up_;
				if(pwm_enable_up_ && calibration)
				{
					vert_motor_stop();
					vTaskDelay(pdMS_TO_TICKS(delay));
				}
				else
				{
					vert_motor_up();
					vTaskDelay(pdMS_TO_TICKS(10));
				}

			}

			do {
			    last_dist = HCSR04_ReadDistanceCm();
			    vTaskDelay(pdMS_TO_TICKS(20));
			} while(last_dist < 0);
			t2 = HAL_GetTick();

			vert_motor_stop();
			speed = fabsf(last_dist - first_dist) / ((float)t2 - (float)t1) * 1000;
			delay = delay + 5;
			calibration = true;

			snprintf(msg, sizeof(msg), "Speed: %fcm/s\r\nDelay: %dms\r\n", speed, delay);
			xQueueSend(usartQueue, &msg, 0);
			snprintf(msg, sizeof(msg), "Start Height: %f\r\nLast Height: %f\r\n", first_dist, last_dist);
			xQueueSend(usartQueue, &msg, 0);

		}

		vTaskSuspend(NULL);

	}

}

void vert_motor_controller_task(void *argument)
{
    // === 1) Initialize the vertical servo ===
    VertServo_Init();
    HCSR04_Init();
    char msg_ultrasound[50];
    float dist = 0.0f;

    char msg_init[] = "Vertical Motor Controller Task Initialized!\r\n";
    xQueueSend(usartQueue, &msg_init, 0);
    vTaskSuspend(NULL);

    for (;;)
    {
        // === 2) Check if vertical button is still pressed ===
        if (!Read_Vert_Button() || mode == ERROR_MODE)
        {
            // Suspend if not pressed
            char msg_suspend[] = "Vertical Motor Controller Task suspended!\r\n";
            xQueueSend(usartQueue, &msg_suspend, 0);
            vert_motor_stop();
            vTaskSuspend(NULL);
            char msg_unsuspend[] = "Vertical Motor Controller Task UNsuspended!\r\n";
            xQueueSend(usartQueue, &msg_unsuspend, 0);
            continue;
        }

        dist = HCSR04_ReadDistanceCm();
        snprintf(msg_ultrasound, sizeof(msg_ultrasound), "Height: %.2fcm\r\n", dist);
		xQueueSend(usartQueue, &msg_ultrasound, 0);

        if ((dist == -1) || (dist >= VERT_DIST_MAX_CM && Read_Vert_Switch() == DIR_UP) ||
            (dist <= VERT_DIST_MIN_CM && Read_Vert_Switch() == DIR_DOWN))
        {
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        uint8_t dir = Read_Vert_Switch();

        pwm_enable_up_ = !pwm_enable_up_;
        pwm_enable_down_ = !pwm_enable_down_;

        if (dir == DIR_UP)
        {
            if(calibration){
            	if (pwm_enable_up_)
				{
					vert_motor_stop();
					vTaskDelay(pdMS_TO_TICKS(delay));
				}
				else
				{
					vert_motor_up();
					vTaskDelay(pdMS_TO_TICKS(10));
				}
            }else{
            	vert_motor_up();
            	vTaskDelay(pdMS_TO_TICKS(10));
            }
        }
        else  // DIR_DOWN
        {
            if(calibration){
            	if (pwm_enable_down_)
				{
					vert_motor_stop();
					vTaskDelay(pdMS_TO_TICKS(delay));
				}
				else
				{
					vert_motor_down();
					vTaskDelay(pdMS_TO_TICKS(10));
				}
            }else{
            	vert_motor_down();
            	vTaskDelay(pdMS_TO_TICKS(10));
            }
        }
    }
}


void rot_motor_controller_task(void *argument)
{
	// === 1) Initialize the rotating servo ===
    RotServo_Init();
    char msg[] = "Rotational Motor Controller Task initialized!\r\n";
    xQueueSend(usartQueue, &msg, 0);
    vTaskSuspend(NULL);

    for (;;)
    {
    	// === 2) Check if rotational button is still pressed ===
        if (!Read_Rot_Button() || mode == ERROR_MODE)
        {
        	char msg_suspend[] = "Rotational Motor Controller Task suspended!\r\n";
        	xQueueSend(usartQueue, &msg_suspend, 0);
        	rot_motor_stop();
        	vTaskSuspend(NULL);
            char msg_unsuspend[] = "Rotational Motor Controller Task UNsuspended!\r\n";
            xQueueSend(usartQueue, &msg_unsuspend, 0);
            continue;
        }

        // === 3) If button is pressed, then check the direction to go ===
        uint8_t dir = Read_Rot_Switch();

        // === 4) Check direction, and adjust pwm accordingly ===
        pwm_enable_right_ = !pwm_enable_right_;
		pwm_enable_left_ = !pwm_enable_left_;
		if (dir == DIR_RIGHT){
			if(calibration){
				if(pwm_enable_right_)
				{
					rot_motor_stop();
					vTaskDelay(pdMS_TO_TICKS(delay));
				}
				else
				{
					rot_motor_right();
					vTaskDelay(pdMS_TO_TICKS(10));
				}
			}else{
				rot_motor_right();
				vTaskDelay(pdMS_TO_TICKS(10));
			}
		}
		else {
			if(calibration){
				if(pwm_enable_left_)
				{
					rot_motor_stop();
					vTaskDelay(pdMS_TO_TICKS(delay));
				}
				else
				{
					rot_motor_left();
					vTaskDelay(pdMS_TO_TICKS(10));
				}
			}else{
				rot_motor_left();
				vTaskDelay(pdMS_TO_TICKS(10));
			}
		}
    }
}

void auto_motor_controller_task(void *argument){

	vTaskSuspend(NULL);

	for(;;)
	{
		/* === 1) Assume starting position (nothing to do) === */
		// If you need to home or reset, add it here

		/* === 2) Rotate rot motor RIGHT for 1 second === */
		while(HCSR04_ReadDistanceCm() > 3.0){
			pwm_enable_down_ = !pwm_enable_down_;
			if(pwm_enable_down_){
				vert_motor_stop();
				vTaskDelay(pdMS_TO_TICKS(delay));
			}else{
				vert_motor_down();
				vTaskDelay(pdMS_TO_TICKS(10));
			}
		}
		vert_motor_stop();


		/* === 2) Rotate rot motor RIGHT for 1 second === */
		uint32_t tim_start = HAL_GetTick();
		while(HAL_GetTick() - tim_start < 1750){
			pwm_enable_left_ = !pwm_enable_left_;
			if(pwm_enable_left_){
				rot_motor_stop();
				vTaskDelay(pdMS_TO_TICKS(delay));
			}else{
				rot_motor_left();
				vTaskDelay(pdMS_TO_TICKS(10));
			}
		}
		rot_motor_stop();


		/* === 3) Rotate vert motor UP for 0.5 seconds === */
		while(HCSR04_ReadDistanceCm() <14.5){
			pwm_enable_up_ = !pwm_enable_up_;
			if(pwm_enable_up_){
				vert_motor_stop();
				vTaskDelay(pdMS_TO_TICKS(delay));
			}else{
				vert_motor_up();
				vTaskDelay(pdMS_TO_TICKS(10));
			}
		}
		vert_motor_stop();

		/* === 4) Rotate rot motor LEFT for 1 second === */
		tim_start = HAL_GetTick();
		while(HAL_GetTick() - tim_start < 3200){
			pwm_enable_right_ = !pwm_enable_right_;
			if(pwm_enable_right_){
				rot_motor_stop();
				vTaskDelay(pdMS_TO_TICKS(delay));
			}else{
				rot_motor_right();
				vTaskDelay(pdMS_TO_TICKS(10));
			}
		}
		rot_motor_stop();

		vTaskDelay(pdMS_TO_TICKS(1000));

		/* === 5) Rotate vert motor UP for 4 seconds === */
		while(HCSR04_ReadDistanceCm() > 10.5){
			pwm_enable_down_ = !pwm_enable_down_;
			if(pwm_enable_down_){
				vert_motor_stop();
				vTaskDelay(pdMS_TO_TICKS(delay));
			}else{
				vert_motor_down();
				vTaskDelay(pdMS_TO_TICKS(10));
			}
		}
		vert_motor_stop();

		/* === 6) Rotate rot motor LEFT for 1 second === */
		tim_start = HAL_GetTick();
		while(HAL_GetTick() - tim_start < 1750){
			pwm_enable_left_ = !pwm_enable_left_;
			if(pwm_enable_left_){
				rot_motor_stop();
				vTaskDelay(pdMS_TO_TICKS(delay));
			}else{
				rot_motor_left();
				vTaskDelay(pdMS_TO_TICKS(10));
			}
		}
		rot_motor_stop();

		/* === Finished sequence === */
		vTaskSuspend(NULL);
	}

}
