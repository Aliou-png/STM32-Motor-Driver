#include "main.h"
#include "stm32f0xx_hal.h"

// from lab 1:
#include "assert.h"
#include "../../lab1/Inc/hal_gpio.h"

void SystemClock_Config(void);

// my own clock set up:
void My_RCC_CLK_Enable(void);

// my own exit configuration
void exit_config(void);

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

  exit_config();

  /* Set UP LEDs*/  // 9 = green, 6 = red, 7 = blue, 8 = orange
  GPIO_InitTypeDef ledInit = {
      .Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9,
      .Mode = GPIO_MODE_OUTPUT_PP,
      .Speed = GPIO_SPEED_FREQ_LOW,
     .Pull = GPIO_NOPULL
  };

  // GPIOC->OTYSEEpder |= (3<<)

  My_HAL_GPIO_Init(GPIOC, &ledInit);


  /*Set up BUttons*/
  GPIO_InitTypeDef buttonInit = {
    .Pin = GPIO_PIN_0,
    .Mode = GPIO_MODE_INPUT,
    .Pull = GPIO_PULLDOWN,          
    .Speed = GPIO_SPEED_FREQ_LOW
  };
  My_HAL_GPIO_Init(GPIOA, &buttonInit);


  // Set initial LED states
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);   // Red
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET);   // Red

  while (1)
  {
 
    HAL_Delay(600);
    My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_6);

  }
  // return -1;
}


void exit_config(void)
{
  /*(SYSCFG_EXTICR1) mapps to pin 0 ==> PA0 (button) */
  // x000 = PA[x] --> 
  // SYSCFG_EXTICR1_EXTI0 
  // SYSCFG_EXTICR1_EXTI0_PA = PA[0] pin
  SYSCFG->EXTICR[0] |= SYSCFG_EXTICR1_EXTI0_PA;


  // NOTE: EXTI is defined on line 720 --> stm32f072
  // EXTI_IMR_MR0 == interupt mask (enable) for line 0;
  EXTI->IMR |= EXTI_IMR_MR0;
  // EXTI_RTSR_TR0   == rising edge triggered for line 0
  EXTI->RTSR |= EXTI_RTSR_TR0;


  // Section 2.4 - NVIC configuration
  // EXTI0_1_IRQn                = 5,      /*!< EXTI Line 0 and 1 Interrupt    
  NVIC_EnableIRQ(EXTI0_1_IRQn); // ---> enable interupt type

  //NVIC_SetPriority(EXTI0_1_IRQn, 1); // set prioty high (1)

  // Change EXTI to lowest priority so the SysTick can inturupt (lower prioty than SysTick_IRQn)
  NVIC_SetPriority(EXTI0_1_IRQn, 3);  


  // Change SysTick priority to 2 (medium priority)
 // to starve:
 NVIC_SetPriority(SysTick_IRQn, 3);


}

void My_RCC_CLK_Enable(void)
{
    //manually enable GPIOC clock --> line 7869 
    RCC->AHBENR |= RCC_AHBENR_GPIOCEN;  // bit 19 enables GPIOC
    // Enable clock for push button on GPIOA --> B1 connected to A
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN;
    // SYSCFG clock enable 
  
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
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