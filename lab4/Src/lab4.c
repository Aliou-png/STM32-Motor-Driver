#include "main.h"
#include "stm32f0xx_hal.h"

// from lab 1:
#include "assert.h"
#include "../../lab1/Inc/hal_gpio.h"


// my own clock set up:
void My_RCC_CLK_Enable(void);

/* USART3 Setup method */
void USART3_Init(void);

void SystemClock_Config(void);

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

/* enbale clock */
My_RCC_CLK_Enable();

/* NOTE: MUST BE DONE BEFORE SETTING UP USRART */
/* Configure PC10 (TX) and PC11 (RX) as Alternate Function mode (AF1 for USART3) */

GPIO_InitTypeDef pinInit = {
  .Pin = GPIO_PIN_10 | GPIO_PIN_11,
  .Mode = GPIO_MODE_AF_PP,          // Changed to Alternate Function Push-Pull
  .Speed = GPIO_SPEED_FREQ_LOW,
  .Pull = GPIO_NOPULL,
  };

  My_HAL_GPIO_Init(GPIOC, &pinInit);
  /* Set up USART */

  /* AF Fucntion both use AF1 */
  // PC10 and PC11 are pins 10 and 11, so use AFR[1] (pin - 8)
  GPIOC->AFR[1] &= ~((0xF << ((10-8)*4)) | (0xF << ((11-8)*4))); // clear
  GPIOC->AFR[1] |= (1 << ((10-8)*4));  // AF1 for PC10 (TX)
  GPIOC->AFR[1] |= (1 << ((11-8)*4));  // AF1 for PC11 (RX)

  USART3_Init();


  // TEstting
    /* Set UP LEDs*/  // 9 = green, 6 = red, 7 = blue, 8 = orange
  GPIO_InitTypeDef ledInit = {
      .Pin = GPIO_PIN_7,
      .Mode = GPIO_MODE_OUTPUT_PP,
      .Speed = GPIO_SPEED_FREQ_LOW,
     .Pull = GPIO_NOPULL
  };

  My_HAL_GPIO_Init(GPIOC, &ledInit);

  // Set initial LED states
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET);   // Orange

  while (1)
  {
 
    // Check if USART3 is enabled
    if (USART3->CR1 & USART_CR1_UE)
    {
        // USART is enabled - toggle an LED 
        My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_7);
        HAL_Delay(500);
    }
    // Wait until TXE (Transmit Register Empty) flag is set == 1?
  if ((USART3->ISR & USART_ISR_TXE))
  {
    /* write your data */
    // testing sending 'A';
    USART3->TDR = 'A';

  } else // do nothing for now
  {

  }

  }
  return -1;
}


/**
 * USART3 Setup helper function:
 * Configures USART3 for 115200 baud, 8-bit data, no parity, 1 stop bit
 * Uses PC10 (TX) and PC11 (RX)
 */
void USART3_Init(void)
{
  
  /* USART3_BRR: USART3->BRR
   *  Baud = 115200, Clock = univeraly clock, 16x Oversampling (default)
   *  BRR = universal clock / 115200;
   *
   *    Fraction of USARTDIV --> USART_BRR_DIV_FRACTION
   *    Mantissa of USARTDIV --> USART_BRR_DIV_MANTISSA
  */
  
//USART3->BRR = 69;
uint32_t clk = HAL_RCC_GetPCLK1Freq();
// uint32_t brr = clk / 115200;
uint32_t brr = clk / 9600;
USART3->BRR = brr;
  //USART3->BRR = HAL_RCC_GetPCLK1Freq() / 115200;
  
  /* USRAT3_CR1: USART3->CR1

    - USART Enable --> USART_CR1_UE
    - USART Enable in STOP Mode --> USART_CR1_UESM
    
    - Transmitter Enable --> USART_CR1_TE 
    - Receiver Enable --> USART_CR1_RE

    - Parity Control Enable --> USART_CR1_PCE 
    - Parity Selection --> USART_CR1_PS

    - Oversampling (8): --> USART_CR1_OVER8
      - 0x00 = dafualt (16)
    
    - PE Interrupt Enable --> USART_CR1_PEIE
    - TXE Interrupt Enable --> USART_CR1_TXEIE 
    - RXNE Interrupt Enable  --> USART_CR1_RXNEIE 
  */

  USART3->CR1 |= USART_CR1_TE;       // Enable Transmitter
  USART3->CR1 |= USART_CR1_RE;       // Enable Receiver
  USART3->CR1 |= USART_CR1_RXNEIE;   // Enable RXNE interrupt for interrupt-based reception
  USART3->CR1 |= USART_CR1_UE;       // Enable USART (do this last)
 
  /* USART_RDR: USART3->RDR (read-only)
   *  Read received data from here
   *    - RDR[8:0] bits (Received Data value) --> USART_RDR_RDR
  */

  
  /* USART_TDR: USART3->TDR (write-only)
   *  Write data to transmit here
   *    - TDR[8:0] bits (Transmit Data value) --> USART_TDR_TDR
  */

  
  /* USART_ISR: USART3->ISR (read-only, for reference)
   *  Check these flags when transmitting/receiving
   *
   *    - Read Data Register Not Empty --> USART_ISR_RXNE  (1 = data ready to read)
   *    - Transmission Complete        --> USART_ISR_TC    (1 = transmission done)
   *    - Transmit Data Register Empty --> USART_ISR_TXE   (1 = ready for new data)
  */

  // USART3->CR3 |= USART_CR3_IRLP;  // enable internal loopback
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
 // RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

  /* 1) Enable the timer 3 peripheral (TIM3) in the RCC. */
  // RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; // clock enablle for TIM3

  /* Enable USART3 clock in RCC */
  RCC->APB1ENR |= RCC_APB1ENR_USART3EN;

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
