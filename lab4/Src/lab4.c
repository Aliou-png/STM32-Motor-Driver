#include "main.h"
#include "stm32f0xx_hal.h"

// from lab 1:
#include "assert.h"
#include "../../lab1/Inc/hal_gpio.h"


// my own clock set up:
void My_RCC_CLK_Enable(void);

/* USART3 Setup method */
void USART3_Init(void);

/* phrase sender method */
void sendPhrase(char arr[], int length);

/* Decode Phrase */
void decode_message(char command);
void decode_message2(char comman); // turns on off based on buffer

/* Buffered data to save old instruction */
volatile char Buffered_command;  // global 1-byte buffer

void SystemClock_Config(void);

/* inturrupt */
//void USART3_4_IRQHandler(void);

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

  /* Intialize the buffer */
  Buffered_command = '0';
  /* NOTE: MUST BE DONE BEFORE SETTING UP USRART */
  /* Configure PC10 (TX) and PC11 (RX) as Alternate Function mode (AF1 for USART3) */

 GPIO_InitTypeDef pinInit = {
  .Pin = GPIO_PIN_4 | GPIO_PIN_5,  // changed to PC4 and PC5
  .Mode = GPIO_MODE_AF_PP,
  .Speed = GPIO_SPEED_FREQ_LOW,
  .Pull = GPIO_NOPULL,
 };

 My_HAL_GPIO_Init(GPIOC, &pinInit);

  // PC4 and PC5 are pins 4 and 5, so use AFR[0]
  GPIOC->AFR[0] &= ~((0xF << (4*4)) | (0xF << (5*4))); // clear
  GPIOC->AFR[0] |= (1 << (4*4));  // AF1 for PC4 (TX)
  GPIOC->AFR[0] |= (1 << (5*4));  // AF1 for PC5 (RX)

  USART3_Init();


  /* Set UP LEDs*/  // 9 = green, 6 = red, 7 = blue, 8 = orange
  GPIO_InitTypeDef ledInit = {
    .Pin = GPIO_PIN_7| GPIO_PIN_9 | GPIO_PIN_8 | GPIO_PIN_6,
    .Mode = GPIO_MODE_OUTPUT_PP,
    .Speed = GPIO_SPEED_FREQ_LOW,
    .Pull = GPIO_NOPULL
  };

  My_HAL_GPIO_Init(GPIOC, &ledInit);

  // Set initial LED states
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);   // red
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);   // blue
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);   // organge
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);   // green


  // Generate a phrase to send.
 // char phrase[] = {'H', 'e', 'l', 'l', 'o'};
 // int length = sizeof(phrase) / sizeof(phrase[0]);
  // int expectedLength = 0;
  // int idx = 0;
  // char buffer[10];

  while (1) {

    // DO nothing
    // My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET); 

  }
    return -1;
}

void USART3_4_IRQHandler(void)
{
    if (USART3->ISR & USART_ISR_RXNE)  // Check if data received
    {
    char receivedData = USART3->RDR; // Reading clears RXNE
    if(Buffered_command == '0')
    {
      if ((receivedData != 'r') && (receivedData != 'b') &&
          (receivedData != 'g') && (receivedData != 'o'))
      {
        char error_message[55] = "Error unknown command. Select a valid LED (r,g,b,o)\n";
        sendPhrase(error_message, sizeof(error_message));
      } else {
      char message[50] = "OFF = 0, ON = 1, TOGGLE = 2\n";
      sendPhrase(message, sizeof(message));
      Buffered_command = receivedData;
      }
    }
    else
    {
      decode_message2(receivedData);
      Buffered_command = '0';
    }
  }
}

void decode_message2(char comman)
{
  /* Set UP LEDs*/  // 9 = green, 6 = red, 7 = blue, 8 = orange
    switch (Buffered_command)
    {
      case 'r': // red = pin6   
      if (comman == '0') My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
      if (comman == '1') My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET); 
      if (comman == '2') My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_6);
      break;

      case 'g': // green = pin 9
       if (comman == '0') My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);
       if (comman == '1') My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET); 
       if (comman == '2') My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_9);
       break;
      case 'o': // orange = pin 8
        if (comman == '0') My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);
       if (comman == '1') My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET); 
       if (comman == '2') My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_8);
       break;
      case 'b': // blue = pin 7
        if (comman == '0') My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);
        if (comman == '1') My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET); 
        if (comman == '2') My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_7);
        break;
      default: // handle unknown command --> send error message
        char error_message[30] = "Error unknown command.\n";
        sendPhrase(error_message, sizeof(error_message));
      break;
    }
}
  
/* Decode message directly --> tunr on and off */
void decode_message(char command)
{
  /* Set UP LEDs*/  // 9 = green, 6 = red, 7 = blue, 8 = orange
    switch (command)
    {
      case 'r': // red = pin6
        My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);   // red
        break;

      case 'g': // green = pin 9
        My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET); 
      break;
      case 'o': // orange = pin 8
        My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET);  
        break;
      case 'b': // blue = pin 7
        My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET); 
        break;
      case 'x': // all pins LED off
        My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);   // red
        My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);   // blue
        My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);   // organge
        My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);   // green
        break;

        default: // handle unknown command --> send error message
          char error_message[55] = "Error unknown command. Valid commands (r,g,b,o,x)\n";
          sendPhrase(error_message, sizeof(error_message));
        break;
    }

}
void sendPhrase(char arr[], int length) {
    for (int i = 0; i < length; i++) {
        while (!(USART3->ISR & USART_ISR_TXE));  // wait until TDR is empty
        USART3->TDR = arr[i];
    }
  while (!(USART3->ISR & USART_ISR_TC));  // wait for any final bit
}


/**
 * USART3 Setup helper function:
 * Configures USART3 for 115200 baud, 8-bit data, no parity, 1 stop bit
 * Uses PC10 (TX) and PC11 (RX)
 */
void USART3_Init(void)
{
  
  // Clear CR1 first
  USART3->CR1 = 0;
  /* USART3_BRR: USART3->BRR
   *  Baud = 115200, Clock = univeraly clock, 16x Oversampling (default)
   *  BRR = universal clock / 115200;
   *
   *    Fraction of USARTDIV --> USART_BRR_DIV_FRACTION
   *    Mantissa of USARTDIV --> USART_BRR_DIV_MANTISSA
  */
  
  //USART3->BRR = 69;
  uint32_t clk = HAL_RCC_GetPCLK1Freq();
  uint32_t brr = clk / 115200;
  //uint32_t brr = clk / 9600;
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

  NVIC_SetPriority(USART3_4_IRQn, 0);  // 0 = highest priority
  NVIC_EnableIRQ(USART3_4_IRQn);       // Make sure the IRQ handler can trigger --> shared with USART4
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
