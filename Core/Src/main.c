/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : HumilityControl Main Program
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/*******************************************************
 *  系统参数配置
 *******************************************************/
#define ADC_LOW  1000      // 低湿度(或低电压)阈值 -> 下降
#define ADC_HIGH 3000      // 高湿度(或高电压)阈值 -> 上升
#define STEP_DELAY_MS  2   // 步进间隔 (控制速度，越小越快)
#define MAX_STEPS 3000     // 软件限位：最大允许移动步数 (假设 2000步 = 10圈)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// 当前位置记录 (0 为起始位置)
long current_position = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void Move_Stepper(uint8_t direction, uint32_t steps);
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
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  
  // 启动 ADC
  if (HAL_ADC_Start(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /*******************************************************
     *  ADC 采集与步进电机控制循环
     *******************************************************/
    
    // 1. 读取 ADC 值
    // 启动转换并等待完成 (超时 10ms)
    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
    {
      uint32_t adcValue = HAL_ADC_GetValue(&hadc1);

      // 2. 逻辑判断 (改为位置跟随模式)
      // 将 ADC(0-4095) 映射到 电梯高度(0-MAX_STEPS)
      // 解决 "4000->3500 应该向下" 的问题
      
      long target_pos = (adcValue * MAX_STEPS) / 4095;
      
      // 计算目标与当前的差距
      long gap = target_pos - current_position;

      // 允许一定的误差范围(20步)，减少抖动
      if (gap > 20)
      {
         // 差距为正 -> 目标在上方 -> 向上爬升
         // 比例控制: 差距越大走得越快
         uint32_t steps = gap / 10; 
         
         if(steps > 50) steps = 50; // 限制单次最大步数
         if(steps < 1)  steps = 1;  // 至少走1步
         
         Move_Stepper(1, steps);
      }
      else if (gap < -20)
      {
         // 差距为负 -> 目标在下方 -> 向下修正
         // (例如 4000->3500 时，差距是负数，进入此分支)
         uint32_t steps = (-gap) / 10;
         
         if(steps > 50) steps = 50;
         if(steps < 1)  steps = 1;
         
         Move_Stepper(0, steps);
      }
      else
      {
         // 这里的 else 是 gap 在 -20 到 20 之间，认为已到位
         HAL_Delay(10);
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/**
 * @brief (可选) 封装函数：控制步进电机移动指定步数
 *        如果你想让主循环更简洁，或者实现"一键直达楼层"，可以用这个函数。
 *        目前主循环使用的是单步控制以实现实时响应。
 * @param direction: 1 = UP, 0 = DOWN
 * @param steps: 需要移动的脉冲数
 */
void Move_Stepper(uint8_t direction, uint32_t steps)
{
  // 1. 设置方向
  if (direction) {
    HAL_GPIO_WritePin(DIR_PIN_GPIO_Port, DIR_PIN_Pin, GPIO_PIN_SET); 
  } else {
    HAL_GPIO_WritePin(DIR_PIN_GPIO_Port, DIR_PIN_Pin, GPIO_PIN_RESET);
  }

  // 2. 循环产生脉冲
  for (uint32_t i = 0; i < steps; i++)
  {
    HAL_GPIO_WritePin(STEP_PIN_GPIO_Port, STEP_PIN_Pin, GPIO_PIN_SET);
    HAL_Delay(1);               // 脉冲高电平宽度
    HAL_GPIO_WritePin(STEP_PIN_GPIO_Port, STEP_PIN_Pin, GPIO_PIN_RESET);
    
    // 更新全局位置计数 (可选，如果混合使用单步和多步控制需要注意同步)
    if (direction) current_position++;
    else current_position--;

    HAL_Delay(STEP_DELAY_MS);   // 速度控制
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

#ifdef  USE_FULL_ASSERT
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
