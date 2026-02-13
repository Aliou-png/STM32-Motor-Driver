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

// PMW configuration
 void clk_pmw(void);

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

      /* Set up PMW */
  clk_pmw();


  /* Set UP LEDs*/  // 9 = green, 6 = red, 7 = blue, 8 = orange
  GPIO_InitTypeDef ledInit = {
      .Pin = GPIO_PIN_8 | GPIO_PIN_9,
      .Mode = GPIO_MODE_OUTPUT_PP,
      .Speed = GPIO_SPEED_FREQ_LOW,
     .Pull = GPIO_NOPULL
  };

  My_HAL_GPIO_Init(GPIOC, &ledInit);

  // Set initial LED states
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET);   // Orange

  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);  // Green OFF


  int i = 10;
  while (1)
  {

    TIM3->CCR1 = i;   // inverted (red)
    TIM3->CCR2 = i; // not inverted (blue)

    // will start: --> red low: blue: high

    i +=2;

    if(i == 120)
    {
      i = 10;
    }

    HAL_Delay(60);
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

  /*1) Enable the timer 3 peripheral (TIM3) in the RCC. */
  RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; // clock enablle for TIM3
 
}

// section 3.1 making led toggles from clock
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
 * This exercise sets up a PWM output to dim the LEDs on the Discovery board: 
 * changing the waveform’s duty cycle controls the apparent  brightness of 
 * the LED. For this exercise you will be using capture/compare 
 * channels 1 & 2 of the timer.
 */

void clk_pmw(void)
{

    /* Manually Configure PC6/PC7 alternate function FIRST! */
    /* Moder 6 = pin 6 = bits [13:12], Moder 7 = pin 7 = bits [15:14] */
    GPIOC->OTYPER &= ~((1 << 6) | (1 << 7));             // push-pull
    GPIOC->OSPEEDR |= ((1 << (6*2)) | (1 << (7*2)));     // speed
    GPIOC->PUPDR &= ~((3 << (6*2)) | (3 << (7*2)));      // no pull
    GPIOC->MODER &= ~((3 << (6*2)) | (3 << (7*2)));     // clear MODER
    /* Set to Altername function mode --> 2 (2'b10)*/
    GPIOC->MODER |=  (2 << (12));
    GPIOC->MODER |=  (2 << (14));  

  /* Alternate functions selected through GPIOA_AFR0 for port C --> TIM3_CH1 

    - AFR[0] → pins 0–7. each pin gets 4 bits
      - pin 6 = starts at bits [6*4] = 24
      - pin 7 = starts at bits [7*4] = 28
    
      Setting: 
      - PC6 to AF_TIM3_CH1 = AF 0, 
      - PC7 to AF_TIM3_CH2 = AF 0,  
  */
    
  GPIOC->AFR[0] &= ~((0xF << (24)) | (0xF << (28))); // clear  bits AF0 (leave others that might be set)
  GPIOC->AFR[0] |= (0 << (24));     // AF0 = TIM3 Channel 1
  GPIOC->AFR[0] |= (0 << (28));     // AF0 = TIM3 Channel 2

  /* CONFIGURE freq: how many times it repeat every cyccle == 800
    f(euv) = TIM_clk/ (PSC + 1) *(ARR + 1) --> 800 = 8,000,000/ (PSC + 1) *(ARR + 1)
      - TIM_clk = 8 Hz
      - f(euv) = 800
    PSC+1)(ARR+1) --> 10,000

    If you increase PSC a lot:
      - Counter runs slow
      - ARR must shrink to keep 800 Hz
      - Duty resolution gets worse
    If you keep PSC small:
      - Counter runs fast
      - ARR can be large
      - Duty resolution improves

    Testing:
      
      PSC = 79
      ARR = 124
  */

TIM3->PSC = 79;   // prescaler
TIM3->ARR = 124;    // auto-reload
 
/* C apture/Compare Mode Register 1 (CCMR1) register to configure the output channels to PWM mode.*/
/* Channel 1 --> PWM Mode 2: pin HIGH while counter < CCR, LOW after --> normal */
TIM3->CCMR1 &= ~TIM_CCMR1_OC1M;      // clear OC1M bits
TIM3->CCMR1 |= (0b111 << TIM_CCMR1_OC1M_Pos);  // set to PWM Mode 2 
/* Channel 2 --> PWM Mode 1 (oposite action as chanel 2 (polarity)) */
TIM3->CCMR1 &= ~TIM_CCMR1_OC2M;      // clear OC2M bits
TIM3->CCMR1 |= (0b110 << TIM_CCMR1_OC2M_Pos);  // set to PWM Mode 1


/*  DUTY CYCLE:  the avg power and current of the LED --> ex 25% means 25% brightness

  Duty Cycle(%) = (CCR) / (ARR + 1)
  
  NOTE: CCR CANNOT be > ARR

  NOTE: chanel 2 is inverted (mode 2) from channel 1 

  channel 1 (CCR1): Blue
  Bright LED: high CCR
  Low LED: = low CCR

  channel 2 (CCR2): Red
  Low LED: high CCR
  Bright LED: = low CCR
*/
  
/* Very dim (Both) */
//TIM3->CCR1 = 12;   // (red) 10% brightness for red (PWM Mode 2)
//TIM3->CCR2 = 112;  // (blue) 10% brightness for blue (PWM Mode 1, inverted)

/* Red: Bright, Blue: Dim*/
TIM3->CCR1 = 12;   // (red) 90% brightness for red (PWM Mode 2)
TIM3->CCR2 = 12;  // (blue) 10% brightness for blue (PWM Mode 1, inverted)




/* Medium brightness (both) */
//TIM3->CCR1 = 62;   // (red) 50% 
//TIM3->CCR2 = 62;   // (blue) 50%

/* Very bright (both) */
// TIM3->CCR1 = 112;  // 90%
// TIM3->CCR2 = 12;   // 90% (note this is inverted)

/* Enable preload */
/* Set OC2PE to safty: CCR can only update at the next counter reset */
TIM3->CCMR1 |= TIM_CCMR1_OC1PE | TIM_CCMR1_OC2PE;

/* enable cannel outputs: */
TIM3->CCER |= TIM_CCER_CC1E | TIM_CCER_CC2E;  // enable channel 1 & 2 outputs

/* Enable timer: start  */ 
TIM3->CR1 |= TIM_CR1_CEN; 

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
