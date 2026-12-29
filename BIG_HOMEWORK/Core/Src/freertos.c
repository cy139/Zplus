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
#include "oled.h"
#include "stdlib.h"
#include "string.h"
#include "stdio.h"
#include "can.h"
#include "usart.h"
extern volatile uint8_t g_menu,g_cur,g_run,g_cd,g_rec_idx,g_his_cnt;
extern volatile int16_t g_temp,g_his[5];
extern uint8_t can_tx[4];
extern CAN_RxHeaderTypeDef rxh;
extern int16_t LM75_ReadX10(void);
extern void CAN_Send(uint8_t cmd,uint8_t idx,int16_t temp);
#define MENU_MAIN 0//主菜单宏
#define MENU_TEMP 1
#define MENU_HIS 2
#define MENU_REC 3
#define MENU_READ 4
#define MENU_UP 5
#define MENU_DONE 6

#define OP_CHOOSE 1
#define OP_YES 2
#define OP_ESC 3
uint8_t Key_Scan(void)//反映按钮按下状态加消抖
{
static uint8_t key_last=0;  
static uint8_t key_stable=0; 
static uint32_t tick=0;      
uint8_t now=0;             
if(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0)==GPIO_PIN_RESET)
  now=1;//选择
else if(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1)==GPIO_PIN_RESET)
  now=2;//确认
else if(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_12)==GPIO_PIN_RESET)
  now=3;//ESC
  if(now!=key_last)
  {   
    tick=osKernelGetTickCount();    
    key_last=now;                 
    if(osKernelGetTickCount()-tick>=20)//消抖
    { // 稳定20ms
      if(now!=key_stable)
        {             
        key_stable=now;               
        if(now!=0)
          return now;       
    }
  }
  return 0; 
}
}
void FormatTemp(int16_t t,char*b)//显示温度函数
{
  int16_t i=t/10;//整数部分
  int16_t d=abs(t%10);//小数部分绝对值
  sprintf(b,"%d.%dC",i,d);
}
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
/* Definitions for Temp_Sensor */
osThreadId_t Temp_SensorHandle;
const osThreadAttr_t Temp_Sensor_attributes = {
  .name = "Temp_Sensor",
  .stack_size = 192 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for KEYMENU */
osThreadId_t KEYMENUHandle;
const osThreadAttr_t KEYMENU_attributes = {
  .name = "KEYMENU",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for OLED */
osThreadId_t OLEDHandle;
const osThreadAttr_t OLED_attributes = {
  .name = "OLED",
  .stack_size = 192 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for CAN_USART1 */
osThreadId_t CAN_USART1Handle;
const osThreadAttr_t CAN_USART1_attributes = {
  .name = "CAN_USART1",
  .stack_size = 192 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void temp_sensor(void *argument);
void Keymenu(void *argument);
void OLED1(void *argument);
void CAN_USART(void *argument);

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
  /* creation of Temp_Sensor */
  Temp_SensorHandle = osThreadNew(temp_sensor, NULL, &Temp_Sensor_attributes);

  /* creation of KEYMENU */
  KEYMENUHandle = osThreadNew(Keymenu, NULL, &KEYMENU_attributes);

  /* creation of OLED */
  OLEDHandle = osThreadNew(OLED1, NULL, &OLED_attributes);

  /* creation of CAN_USART1 */
  CAN_USART1Handle = osThreadNew(CAN_USART, NULL, &CAN_USART1_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_temp_sensor */
/**
  * @brief  Function implementing the Temp_Sensor thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_temp_sensor */
void temp_sensor(void *argument)
{
  /* USER CODE BEGIN temp_sensor */
  /* Infinite loop */
  for(;;)
  {
    g_temp=LM75_ReadX10();
    osDelay(500);
  }
  /* USER CODE END temp_sensor */
}

/* USER CODE BEGIN Header_Keymenu */
/**
* @brief Function implementing the KEYMENU thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Keymenu */
void Keymenu(void *argument)
{
  /* USER CODE BEGIN Keymenu */
  /* Infinite loop */
for(;;)
{
if(Key_Scan()==OP_CHOOSE)//选择
{
  if(g_menu==MENU_MAIN)//光标
    g_cur=(g_cur+1)%3;
  else if(g_menu==MENU_HIS)
    g_cur=(g_cur+1)%2;
}

else if(Key_Scan()==OP_YES)//确认
{
  if(g_menu==MENU_MAIN)
  {
    if(g_cur==0)
     {
      g_menu=MENU_TEMP;
      g_run=1;
    }
    else if(g_cur==1)
      {
        g_menu=MENU_HIS;
        g_cur=0;
      }
    else
    {
      g_menu=MENU_UP;g_cd=10;
    }
}
else if(g_menu==MENU_TEMP)
{
  g_run=!g_run;
}
else if(g_menu==MENU_HIS)
{
if(g_cur==0)
{
  g_menu=MENU_REC;
  g_cd=5;
  g_rec_idx=1;
}
else
{
  g_menu=MENU_READ;
  g_his_cnt=0;
  CAN_Send(2,0,0);
}
}
else if(g_menu==MENU_REC)
{
  g_menu=MENU_HIS;
  g_cur=0;
}
}

else if(Key_Scan()==OP_ESC)
{//返回
  if(g_menu==MENU_MAIN)
    g_cur=0;
  else if(g_menu==MENU_HIS)
  {
    g_menu=MENU_MAIN;
    g_cur=1;
    }
else
{
  g_menu=MENU_MAIN;
  g_cur=0;
  g_run=1;
}
}
osDelay(20);
}
  /* USER CODE END Keymenu */
}

/* USER CODE BEGIN Header_OLED1 */
/**
* @brief Function implementing the OLED thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_OLED1 */
void OLED1(void *argument)
{
  /* USER CODE BEGIN OLED1 */
  /* Infinite loop */
  char b[20];
  for(;;)
  {
  OLED_Clear();
  if(g_menu==MENU_MAIN)//主菜单文字显示加光标
  {
    OLED_ShowString(0,0,"Menu");
    OLED_ShowString(0,16,g_cur==0?">1.Temp":" 1.Temp");
    OLED_ShowString(0,32,g_cur==1?">2.His":" 2.His");
    OLED_ShowString(0,48,g_cur==2?">3.Upload":" 3.Upload");
  }
  else if(g_menu==MENU_TEMP)
  {
    FormatTemp(g_temp,b);
    OLED_ShowString(0,16,b);
    OLED_ShowString(0,40,g_run?"Run":"Stop");
  }
  else if(g_menu==MENU_HIS)
  {
    OLED_ShowString(0,0,"History");
    OLED_ShowString(0,16,g_cur==0?">1.Record":" 1.Record");
    OLED_ShowString(0,32,g_cur==1?">2.Read":" 2.Read");
  }
  else if(g_menu==MENU_REC)
  {
    sprintf(b,"Rec %ds",g_cd);
    OLED_ShowString(0,0,b);
    FormatTemp(g_temp,b);
    OLED_ShowString(0,24,b);
    sprintf(b,"No.%d",g_rec_idx);
    OLED_ShowString(0,48,b);
  }
  else if(g_menu==MENU_READ)  
  {
    OLED_ShowString(0,0,"Read His");
    for(uint8_t i=0;i<g_his_cnt&&i<5;i++)
  {
    FormatTemp(g_his[i],b);
    OLED_ShowString(0,12+i*10,b);
  }
  }
  else if(g_menu==MENU_UP)
  {
    sprintf(b,"Upload %ds",g_cd);
    OLED_ShowString(0,0,b);
    FormatTemp(g_temp,b);
    OLED_ShowString(0,24,b);
  }
  else if(g_menu==MENU_DONE)
  {
    OLED_ShowString(0,16,"DONE!");
    OLED_ShowString(0,36,"Power Off");
  }
  OLED_Refresh();
  osDelay(200);
  }
  /* USER CODE END OLED1 */
}

/* USER CODE BEGIN Header_CAN_USART */
/**
* @brief Function implementing the CAN_USART1 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_CAN_USART */
void CAN_USART(void *argument)
{
  /* USER CODE BEGIN CAN_USART */
  /* Infinite loop */
  char up[20];
  uint32_t last=0;
  uint8_t last_menu=0xFF;
  for(;;)
  {
  uint32_t now=osKernelGetTickCount();//重置倒计时
  if(g_menu!=last_menu)
  {
  last=now;
  last_menu=g_menu;
  }
  if(g_menu==MENU_REC&&g_cd>0)
  {
  if(now-last>=1000)
  {
  last=now;
  CAN_Send(1,g_rec_idx,g_temp);
  if(g_cd>0)
  g_cd--;
  if(g_rec_idx<5)
  g_rec_idx++;
  if(g_cd==0)
  {
    g_menu=MENU_DONE;
  }
  }
  }
  else if(g_menu==MENU_UP&&g_cd>0)
  {
  if(now-last>=1000)
  {
    last=now;
    FormatTemp(g_temp,up);
    HAL_UART_Transmit(&huart1,(uint8_t*)up,strlen(up),100);
    HAL_UART_Transmit(&huart1,(uint8_t*)"\r\n",2,100);
    g_cd--;
    if(g_cd==0)
    {
      g_menu=MENU_MAIN;
      g_cur=0;
    }
  }
  }
  if(HAL_CAN_GetRxFifoFillLevel(&hcan,CAN_RX_FIFO0)>0)
  {
    uint8_t rx[8];
    if(HAL_CAN_GetRxMessage(&hcan,CAN_RX_FIFO0,&rxh,rx)==HAL_OK)
    {
      if(rxh.StdId==0x124&&rxh.DLC>=3&&g_menu==MENU_READ)
      {
        uint8_t i=rx[0];
        if(i<5)
        {
          g_his[i]=(int16_t)((rx[1]<<8)|rx[2]);
          g_his_cnt++;
        }
    }
    }
  }
  osDelay(20);
  }
  
  
  /* USER CODE END CAN_USART */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

