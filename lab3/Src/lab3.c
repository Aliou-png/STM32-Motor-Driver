#include "main.h"
#include "stm32f0xx_hal.h"

// from lab 1:
#include "assert.h"
#include "../../lab1/Inc/hal_gpio.h"

void SystemClock_Config(void);

// my own clock set up:
void My_RCC_CLK_Enable(void);

// TIMx clock configuration:
void clk_timx_configure(void);

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();
  /* Configure the system clock */
  SystemClock_Config();

  /* Enable GPIOC clock */
  My_RCC_CLK_Enable();

  /*Set up TIM2 */
  clk_timx_configure();


  /* Set UP LEDs*/  // 9 = green, 6 = red, 7 = blue, 8 = orange
  GPIO_InitTypeDef ledInit = {
      .Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9,
      .Mode = GPIO_MODE_OUTPUT_PP,
      .Speed = GPIO_SPEED_FREQ_LOW,
     .Pull = GPIO_NOPULL
  };

  My_HAL_GPIO_Init(GPIOC, &ledInit);


  // Set initial LED states
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET);   // Orange

  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);  // Green OFF

  while (1)
  {
    // nothing will happen if code is incorrect.
  }
}

/**
 * My Own Clock set up helper method
 */
void My_RCC_CLK_Enable(void)
{
  //manually enable GPIOC clock --> line 7869 
  RCC->AHBENR |= RCC_AHBENR_GPIOCEN;  // bit 19 enables GPIOC
  // Enable clock for push button on GPIOA --> B1 connected to A
  RCC->AHBENR |= RCC_AHBENR_GPIOAEN;

  /* (TIM2) RCC clock enable RCC_APB1ENR_TIM2EN*/
  RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
}

void clk_timx_configure(void)
{
  /* 1) Set up clock divider to be 4 Hz from 8Hz

    - PSC register value = 8000 (becomes PSC - 1 = 7999)
    - Timer frequency after PSC: 8,000,000 / 8000 = 1000 Hz (1 ms per tick)
    - ARR register value  should be about 250 or (249)
  */

  TIM2->PSC = 8000;   // prescaler
  TIM2->ARR = 250;    // auto-reload --> about (1ms)

  /* 3) Enable Interups: */
  TIM2->DIER |= TIM_DIER_UIE;

  /* 5) Configure the NVIC to handle the TIM interupt: */   
  NVIC_EnableIRQ(TIM2_IRQn); // ---> enable interupt from TIM2

  NVIC_SetPriority(TIM2_IRQn, 1); // set prioty high (1)

  /* 4) Enable/start the timer in CR1 register --> LAST STEP  */
  TIM2->CR1 |= TIM_CR1_CEN;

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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* User can add their own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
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
  /* User can add their own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
}
#endif /* USE_FULL_ASSERT */
