#include "main.h"
#include "stm32f0xx_hal.h"

void SystemClock_Config(void);

// from lab 1:
#include "assert.h"
#include "../../lab1/Inc/hal_gpio.h"

/* Set up Methods: */
void My_RCC_CLK_Enable(void); // my own clock set up
void Pin_init(void); // LED set up
void ADC_init(void); // ADC set up and start up

void ADC_loop(void); // handle all the ADC part of the lab

/* DAC */
void DAC_init(void);
void DAC_GPIO_init(void);
void DAC_loop(void);

/* Global Watch dog count */
volatile uint32_t watchdog_count = 0; 
void ADC1_IRQHandler(void); // handler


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
  My_RCC_CLK_Enable(); // my own clock set up

  /* Run ADC loop */
  //ADC_loop();

  /* Run DAC */
  // DAC_loop();
  
  return -1;
}

/*********************************************************************
 *  Peripheral Clock Configuration:
 *********************************************************************/
void My_RCC_CLK_Enable(void)
{
  //Enable GPIOC clock
  RCC->AHBENR |= RCC_AHBENR_GPIOCEN;

  // ADC clock enable
  //RCC->AHBENR |= RCC_APB2ENR_ADCEN;
  RCC->APB2ENR |= RCC_APB2ENR_ADCEN;
}
/*********************************************************************
 *  ADC Configuration:
 *********************************************************************/
void ADC_init(void)
{
  /*******************  ADC_CFGR1 register  *****************/
    ADC1->CFGR1 |= ADC_CFGR1_RES_1; // (10) = 8-bit resolution
    ADC1->CFGR1 &= ~ ADC_CFGR1_ALIGN; // alighment (0) right, (1) left
    //ADC1->CFGR1 |= ADC_CFGR1_EXTEN; // external trigger anable
    
    ADC1->CFGR1 &= ~ADC_CFGR1_EXTEN;   // force both EXTEN bits to 00
    
    // ADC1->CFGR1 &= ~ADC_CFGR1_EXTEN_0; // external trigger 0
    ADC1->CFGR1 |= ADC_CFGR1_CONT; // contirnouse conversion mode --> Note Discontinouse must be off
    ADC1->CFGR1 &= ~ADC_CFGR1_DISCEN; // discontinouse --> must be off
    ADC1->CFGR1 &= ~ADC_CFGR1_AUTOFF; // Auto off --> do not want on
    // ADC1->CFGR1 |= ~ADC_CFGR1_EXTEN_0 ; // External (00) set by software

  /*******************  Watch Dog set up  ***********************/ 
 // ADC1->TR &= ~ADC_TR_HT;   // clear high threshold bits first
ADC1->TR &= ~ADC_TR_LT;   // clear low threshold bits first
    ADC1->TR |= (250 << 16);  // set high threshold to 200
    ADC1->TR |= (50 << 0);    // set low threshold to 50
    ADC1->CFGR1 |= ADC_CFGR1_AWDEN;    // enable analog watchdog
    ADC1->CFGR1 |= ADC_CFGR1_AWDSGL;   // watch a single channel
    ADC1->CFGR1 |= (10 << 26);          // watch channel 10 (PC0)
    NVIC_EnableIRQ(ADC1_IRQn);  // tell the processor to listen for ADC interrupts
    ADC1->IER |= ADC_IER_AWDIE;  // enable watchdog interrupt
  /*******************  ADC_CHSELK register  ***********************/
    ADC1->CHSELR |= ADC_CHSELR_CHSEL10;  // PC0 = ADC_IN10

  /*******************  Calibrate  ***********************/ 
    ADC1->CR &= ~ADC_CR_ADEN;           // Must be Disabled ADC
    ADC1->CR |= ADC_CR_ADCAL;          // start calibration
    while(ADC1->CR & ADC_CR_ADCAL);    // wait for hardware to clear flag

  /*******************  Enable ADC  ***********************/
    ADC1->CR |= ADC_CR_ADEN;           // enable ADC
    while(!(ADC1->ISR & ADC_ISR_ADRDY)); // wait for hardware to set ready flag

    /*******************  Enable ADC  ***********************/
    ADC1->CR |= ADC_CR_ADSTART;        // start continuous conversions
}
/*********************************************************************
 *  LED Configuration:
*********************************************************************/
void Pin_init(void)
{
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

    /********* Set up PC0 *********/
    GPIO_InitTypeDef adcPin = {
        .Pin  = GPIO_PIN_0,
        .Mode = GPIO_MODE_ANALOG,
        .Pull = GPIO_NOPULL
    };
    
    HAL_GPIO_Init(GPIOC, &adcPin);
}
/*********************************************************************
 *  ADC loop:
*********************************************************************/
void ADC_loop(void)
{
  Pin_init(); // LED set up
  ADC_init(); // ADC set up and start up

  uint8_t ADC_value;
  while(1)
  {
    ADC_value = ADC1->DR;  // read ADC value (0-255)
      
    // Blue - lowest
    if (ADC_value > 50)
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET);
    else
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);   
    
    // Green - low middle
    if (ADC_value > 75)
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET); 
    else
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET); 
    
    // Orange - high middle
    if (ADC_value > 100)
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET);
    else
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);
    
    // Red - highest
    if (ADC_value > 150)
       My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);
    else
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
  }
}
/*********************************************************************
 *  DAC Configuration:
 *********************************************************************/
void DAC_init(void)
{
  // enable DAC clock
  RCC->APB1ENR |= RCC_APB1ENR_DACEN;
    
  // configure DAC channel 1
  DAC->CR &= ~DAC_CR_TEN1;   // software trigger mode (TEN1 = 0)
  DAC->CR |= DAC_CR_EN1;     // enable DAC channel 1

}
/*********************************************************************
 *  PA4 Configuration:
 *********************************************************************/
void DAC_GPIO_init(void)
{
  // enable GPIOA clock
  RCC->AHBENR |= RCC_AHBENR_GPIOAEN;

    // Configure PA4
      GPIO_InitTypeDef dacInit = {
        .Pin   = GPIO_PIN_4,          // PA4 = DAC_OUT1
        .Mode  = GPIO_MODE_ANALOG,    // analog mode
        .Speed = GPIO_SPEED_FREQ_LOW, // low speed
        .Pull  = GPIO_NOPULL          // no pull up/down
    };

    My_HAL_GPIO_Init(GPIOA, &dacInit);

}
/*********************************************************************
 *  Main DAC loop:
 *********************************************************************/
void DAC_loop(void)
{
  DAC_init();
  DAC_GPIO_init();
  // wave table

  // 32 sample:
 // volatile uint8_t sine_table[32] = {127,151,175,197,216,232,244,251,254,251,244,
 // 232,216,197,175,151,127,102,78,56,37,21,9,2,0,2,9,21,37,56,78,102};

  // Sine Wave: 8-bit, 64 samples/cycle
  volatile uint8_t sine_table[64] = {
    127, 139, 152, 164, 176, 187, 198, 208, 
    217, 225, 233, 239, 245, 249, 252, 254, 
    255, 254, 252, 249, 245, 239, 233, 225, 
    217, 208, 198, 187, 176, 164, 152, 139, 
    127, 114, 101,  89,  77,  66,  55,  45, 
     36,  28,  20,  14,   8,   4,   1,   0, 
      0,   1,   4,   8,  14,  20,  28,  36, 
     45,  55,  66,  77,  89, 101, 114, 127
    };
  
  // Square Wave: 8-bit, 64 samples/cycle
  volatile uint8_t square_table[64] = {
    254, 254, 254, 254, 254, 254, 254, 254,
    254, 254, 254, 254, 254, 254, 254, 254,
    254, 254, 254, 254, 254, 254, 254, 254,
    254, 254, 254, 254, 254, 254, 254, 254,
      0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0,
      0,   0,   0,   0,   0,   0,   0,   0
    };

  uint8_t index = 0;  // sine table index

  while(1)
  {
    DAC->DHR8R1 = sine_table[index];  // for sine wave
   // DAC->DHR8R1 = square_table[index];  // for suqr wave
    index++;                           
    if(index >= 64)                    // change this for sample size!
      index = 0;                 
  }
}
/*********************************************************************
 *  WatchDog Handler:
*********************************************************************/
void ADC1_IRQHandler(void)
{

  
    if (ADC1->ISR & ADC_ISR_AWD)
    {
        // DISABLE INTERRUPT FIRST THING!
        // ADC1->IER &= ~ADC_IER_AWDIE;  // ← missing this!

        uint8_t ADC_Capture = ADC1->DR;  // save value incase it changes
        watchdog_count++;
        // only toggle LED every 10000 triggers
        if (watchdog_count >= 10000)
        {
          if(ADC_Capture > 220) // voltage to high!!
          {
           // My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
            My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);
            My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);
            My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);
            My_HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_6);
          }
          else if (ADC_Capture < 50) // voltage to low
          {
            My_HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_7);
          }
          watchdog_count = 0; // reset counter
        }
        // clear the flag
        //ADC1->ISR |= ADC_ISR_AWD;
        ADC1->ISR = ADC_ISR_AWD;  // write directly, not OR
        // re-enable watchdog interrupt
       // ADC1->IER |= ADC_IER_AWDIE;
      
    }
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
