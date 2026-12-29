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
#include "can.h"
#include "spi.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define CS_LOW() HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET)
#define CS_HIGH() HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET)

volatile uint8_t can_flag=0;//标志位初始化
uint8_t can_cmd=0;//类行
uint8_t can_idx=0;//序号
int16_t can_10xtemp=0;//温度*10

uint8_t rx_buf[8];
CAN_RxHeaderTypeDef rx_hdr;
CAN_TxHeaderTypeDef tx_hdr;
uint32_t tx_mbox=0;

uint8_t spi_txrx(uint8_t tx)//法收
{
  uint8_t rx=0;
  HAL_SPI_TransmitReceive(&hspi1,&tx,&rx,1,100);
  return rx;
}

uint8_t flash_sta(void)//存储器状态
{
  uint8_t s=0;
  CS_LOW();
  spi_txrx(0x05);
  s=spi_txrx(0xFF);
  CS_HIGH();
  return s;
}
void flash_we(void)//使能
{
  CS_LOW();
  spi_txrx(0x06);
  CS_HIGH();
}

void flash_wait(void)//等待
{
uint32_t t=0;
while((flash_sta()&0x01)==0x01)
{
  if(t>500000)
  break;
}
}

void flash_erase(uint32_t addr)//擦除
{
flash_we();
flash_wait();
CS_LOW();
spi_txrx(0x20);
spi_txrx(addr>>16);
spi_txrx(addr>>8);
spi_txrx(addr);
CS_HIGH();
flash_wait();
}

void flash_write(uint32_t addr,uint8_t*data,uint16_t len)//写入
{
flash_we();flash_wait();
CS_LOW();
spi_txrx(0x02);
spi_txrx(addr>>16);
spi_txrx(addr>>8);
spi_txrx(addr);
for(uint16_t i=0;i<len;i++)spi_txrx(data[i]);
  CS_HIGH();
flash_wait();
}

void flash_read(uint32_t addr,uint8_t*buf,uint16_t len)//读
{
CS_LOW();
spi_txrx(0x03);
spi_txrx(addr>>16);
spi_txrx(addr>>8);
spi_txrx(addr);
for(uint16_t i=0;i<len;i++)buf[i]=spi_txrx(0xFF);
CS_HIGH();
}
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
  MX_SPI1_Init();
  MX_CAN_Init();
  /* USER CODE BEGIN 2 */
CAN_FilterTypeDef cf;//滤波配置
cf.FilterBank=0;
cf.FilterMode=CAN_FILTERMODE_IDMASK;
cf.FilterScale=CAN_FILTERSCALE_32BIT;
cf.FilterIdHigh=0;
cf.FilterIdLow=0;
cf.FilterMaskIdHigh=0;
cf.FilterMaskIdLow=0;
cf.FilterFIFOAssignment=CAN_RX_FIFO0;
cf.FilterActivation=ENABLE;
HAL_CAN_ConfigFilter(&hcan,&cf);
HAL_CAN_Start(&hcan);
HAL_CAN_ActivateNotification(&hcan,CAN_IT_RX_FIFO0_MSG_PENDING);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  if(can_flag==1)//收货
  {
    can_flag=0;
    if(can_cmd==1)//写入温度
    {
      if(can_idx>=1&&can_idx<=5)
      {
        if(can_idx==1)
          flash_erase(0x000000);
        uint32_t addr=(uint32_t)(can_idx-1)*2;
        flash_write(addr,(uint8_t*)&can_10xtemp,2);
      }
        }
      else if(can_cmd==2)//读取
        {
        int16_t his[5];
        flash_read(0x000000,(uint8_t*)his,10);
        for(uint8_t i=0;i<5;i++)
        {
          uint8_t tbuf[3];
          tbuf[0]=i;
          tbuf[1]=(uint8_t)(his[i]>>8);
          tbuf[2]=(uint8_t)his[i];
          uint32_t t=0;
          while(HAL_CAN_GetTxMailboxesFreeLevel(&hcan)==0)//等邮箱空了
          {
            if(t>100000)
            break;
          }
          tx_hdr.StdId=0x124;
          tx_hdr.ExtId=0;
          tx_hdr.IDE=CAN_ID_STD;
          tx_hdr.RTR=CAN_RTR_DATA;
          tx_hdr.DLC=3;
          HAL_CAN_AddTxMessage(&hcan,&tx_hdr,tbuf,&tx_mbox);
          HAL_Delay(30);
      }
    }
  }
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef*hcan)//
{
  if(HAL_CAN_GetRxMessage(hcan,CAN_RX_FIFO0,&rx_hdr,rx_buf)==HAL_OK)
  {
    if(rx_hdr.StdId==0x123&&rx_hdr.DLC>=4)
    {
      can_cmd=rx_buf[0];
      can_idx=rx_buf[1];
      can_10xtemp=(int16_t)((rx_buf[2]<<8)|rx_buf[3]);
      can_flag=1;
    }
  }
}
/* USER CODE END 4 */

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
