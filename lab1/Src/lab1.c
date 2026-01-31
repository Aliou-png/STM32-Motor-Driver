#include "main.h"
#include "stm32f0xx_hal.h"
#include "assert.h"
#include"hal_gpio.h"



void SystemClock_Config(void);

// my own clock set up:
void My_RCC_GPIOC_CLK_Enable(void);

/**
  * @brief  The application entry point.
  * @retval int
  */


int main(void)
{
  /* Reset of all peripherals, initializes Flash and Systick */
  HAL_Init();

  /* Configure the system clock */
  SystemClock_Config();

  /* Enable GPIOC clock */
  // __HAL_RCC_GPIOC_CLK_ENABLE();
  My_RCC_GPIOC_CLK_Enable();

  /* Set up a configuration struct to pass to the initialization function

  /* Set UP LEDs*/
  GPIO_InitTypeDef ledInit = {
       .Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9,
       .Mode = GPIO_MODE_OUTPUT_PP,
       .Speed = GPIO_SPEED_FREQ_LOW,
       .Pull = GPIO_NOPULL
  };
  My_HAL_GPIO_Init(GPIOC, &ledInit);

  /*Set up BUttons*/
  GPIO_InitTypeDef buttonInit = {
    .Pin = GPIO_PIN_0,
    .Mode = GPIO_MODE_INPUT,
    .Pull = GPIO_PULLUP,          
    .Speed = GPIO_SPEED_FREQ_LOW
  };
  My_HAL_GPIO_Init(GPIOA, &buttonInit);

  // MODER (01 = output) Pin8 & pin9 & Pin6 & pin7 & Buttons (B1) PA 0
  assert((GPIOC->MODER & (0x3 << (16))) == (0x1 << (16)));
  assert((GPIOC->MODER & (0x3 << (18))) == (0x1 << (18)));
  assert((GPIOC->MODER & (0x3 << (12))) == (0x1 << (12)));
  assert((GPIOC->MODER & (0x3 << (14))) == (0x1 << (14)));
  // Button
  assert((GPIOA->MODER & (0x3 << (0))) == (0x0 << (0)));

  // OTYPER (0 = push-pull) Pin8 & pin9 & Pin6 & pin7 & Buttons (B1) PA 0
  assert((GPIOC->OTYPER & (1 << 8)) == 0);
  assert((GPIOC->OTYPER & (1 << 9)) == 0);
  assert((GPIOC->OTYPER & (1 << 6)) == 0);
  assert((GPIOC->OTYPER & (1 << 7)) == 0);
  // Button
  assert((GPIOA->OTYPER & (1 << 0)) == 0);

  // OSPEEDR (00 = low speed) Pin8 & pin9 & Pin6 & pin7 & Buttons (B1) PA 0
  assert((GPIOC->OSPEEDR & (0x3 << (16))) == 0);
  assert((GPIOC->OSPEEDR & (0x3 << (18))) == 0);
  assert((GPIOC->OSPEEDR & (0x3 << (12))) == 0);
  assert((GPIOC->OSPEEDR & (0x3 << (14))) == 0);
  // Button
  assert((GPIOA->OSPEEDR & (0x3 << (0))) == 0); // input mode 00


// Set initial LED states
// My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);   // Red


uint32_t debouncer = 0;
uint8_t state = 0;  // Current state (0-3)

while(1) {
   

  debouncer = (debouncer << 1); // Always shift every loop iteration
    
  if (My_HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0)) { // If HIGH (not pressed)
     debouncer |= 0x01; // Set lowest bit
  }
    
  // Button is steady IS pressed (all 1's)
  if (debouncer == 0xFFFFFFFF) {
    My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);    // Red OFF
    My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);  // Orange OFF
    My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);  // Blue OFF
    My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);  // GREEN ON
  }
    
  // Button is NOT Pressed (all 0's)
  if (debouncer == 0x00000000) {
      switch(state) {
        case 0: // RED
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);    // Red ON
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);  // Orange OFF
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);  // Blue OFF
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);  // GREEN OFF
          break;
        case 1: // BLUE
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);    // Red OFF
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);  // Orange OFF
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET);  // Blue ON
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);  // GREEN OFF
          break;
        case 2: // GREEN
         My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);    // Red OFF
         My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);  // Orange OFF
         My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);  // Blue OFF
         My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET);  // GREEN ON
         break;
        case 3: // ORANGE
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);    // Red OFF
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET);  // Orange ON
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);  // Blue OFF
          My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);  // GREEN OFF
          break;        
    }
  }
    // (pressing button)
   if (debouncer == 0x7FFFFFFF) {
      state++;
        if (state > 3) {
          state = 0;  // Wrap around to state 0
        }
    }
  
  }
}

void My_RCC_GPIOC_CLK_Enable(void)
{
    //manually enable GPIOC clock --> line 7869 
    RCC->AHBENR |= RCC_AHBENR_GPIOCEN;  // bit 19 enables GPIOC
    
    // Enable clock for push button on GPIOA --> B1 connected to A
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN;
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
