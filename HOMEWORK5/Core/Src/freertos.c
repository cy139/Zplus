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
#include "CRCS.h"
#include "adc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#define MODE_ONE 0//无力归中
#define MODE_TWO 1//手控电位器
#define MODE_THREE 2//串口
extern volatile uint8_t  g_mode;
extern volatile uint16_t g_pot_angle_x10;
extern volatile uint16_t g_pc_angle_x10;
extern volatile uint8_t  g_mode_changed;
extern uint8_t uart_frame[3];
extern volatile uint8_t uart_ready;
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

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for INPUT */
osThreadId_t INPUTHandle;
const osThreadAttr_t INPUT_attributes = {
  .name = "INPUT",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for SERVO */
osThreadId_t SERVOHandle;
const osThreadAttr_t SERVO_attributes = {
  .name = "SERVO",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for LED */
osThreadId_t LEDHandle;
const osThreadAttr_t LED_attributes = {
  .name = "LED",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for UART */
osThreadId_t UARTHandle;
const osThreadAttr_t UART_attributes = {
  .name = "UART",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);
void StartTask04(void *argument);
void StartTask05(void *argument);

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
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of INPUT */
  INPUTHandle = osThreadNew(StartTask02, NULL, &INPUT_attributes);

  /* creation of SERVO */
  SERVOHandle = osThreadNew(StartTask03, NULL, &SERVO_attributes);

  /* creation of LED */
  LEDHandle = osThreadNew(StartTask04, NULL, &LED_attributes);

  /* creation of UART */
  UARTHandle = osThreadNew(StartTask05, NULL, &UART_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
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
    osDelay(1000);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the INPUT thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */
  /* Infinite loop */
  uint32_t adc_val=0;//ADC值
  uint8_t key_last=1;//上次按键电平
  uint8_t key_stable = 1;//消抖稳定电平
  uint32_t key_change_tick=0;//电平变化时间
  for (;;) 
    {
      HAL_ADC_Start(&hadc1);// 启动ADC转换
      if (HAL_ADC_PollForConversion(&hadc1, 10)==HAL_OK)//等待ADC转换完
      {
        adc_val=HAL_ADC_GetValue(&hadc1);//获取ADC转换结果
        g_pot_angle_x10 =(uint16_t)((adc_val * 1800)/4095);
        }

        //按钮加消抖
        uint8_t  key_now=HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0);//读按键电平
        uint32_t now_time=osKernelGetTickCount();//当前时间
        if (key_now!=key_last)
        {
          key_change_tick=now_time;
          key_last=key_now;
        }
        if ((now_time-key_change_tick)>=20)//消抖
        {
          if (key_now!=key_stable)
          {
            key_stable=key_now;
            if (key_stable== 0) //确认按下，切换形态
            {
              if (g_mode==MODE_ONE)
              g_mode=MODE_TWO;
            else if (g_mode== MODE_TWO)  
             g_mode=MODE_THREE;
            else
             g_mode =MODE_ONE;
            g_mode_changed=1;//标志换了
                }
            }
        }
        osDelay(20);
    }
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the SERVO thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
  /* Infinite loop */
    int32_t target_x10=900;
    for(;;)
    {//舵机
      if (g_mode==MODE_ONE)//初始90
        target_x10=900;
      else if(g_mode==MODE_TWO)
        target_x10=(int32_t)g_pot_angle_x10;//手控
      else
        target_x10=(int32_t)g_pc_angle_x10;//上位机
        uint16_t ccr = (uint16_t)(500 + ((uint32_t)target_x10*10)/9);//计算角度
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, ccr);
        osDelay(20);
    }
  /* USER CODE END StartTask03 */
}

/* USER CODE BEGIN Header_StartTask04 */
/**
* @brief Function implementing the LED thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask04 */
void StartTask04(void *argument)//灯
{
  /* USER CODE BEGIN StartTask04 */
  /* Infinite loop */
    uint8_t last_mode = 0xFF;//记录上次模式
    for (;;)
    {
      if(g_mode!=last_mode)
        {
          last_mode=g_mode;
          HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);//灯暗
          g_mode_changed = 0;//清除切换标志
        }
        if(g_mode==MODE_ONE)//慢闪
        {
          HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1);
          osDelay(500);
        }
        else if(g_mode==MODE_TWO)//长亮
        {
          HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
          osDelay(50);
        }
        else //快闪
        {
          HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1);
          osDelay(100);
        }
    }
  /* USER CODE END StartTask04 */
}

/* USER CODE BEGIN Header_StartTask05 */
/**
* @brief Function implementing the UART thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask05 */
void StartTask05(void *argument)
{
  /* USER CODE BEGIN StartTask05 */
  /* Infinite loop */
  for (;;)
  {
    if (uart_ready == 1) //串口解析
    {
      uart_ready = 0;//清标志
      if (uart_frame[0] == 0xA5&&CRC08_Calculate(uart_frame, 2) == uart_frame[2])
      {
        uint8_t angle = uart_frame[1];
        if (angle > 180) 
          {angle = 180;}
        g_pc_angle_x10 = (uint16_t)angle * 10;
        HAL_UART_Transmit(&huart1, uart_frame, 3, 100);
        }
        }
        osDelay(10);
    }
  /* USER CODE END StartTask05 */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

