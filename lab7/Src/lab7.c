
#include <stdio.h>
#include <stdlib.h>
// #include "stm32f4xx.h"

#include "stm32f0xx.h"
#include "stm32f0xx_hal.h"
#include "motor.h"
#include "SEGGER_RTT.h"

#include "main.h"



/* -------------------------------------------------------------------------------------------------------------
 *  Global Variable Declarations
 *  -------------------------------------------------------------------------------------------------------------
 */
volatile uint32_t debouncer;

/* -------------------------------------------------------------------------------------------------------------
 *  Miscellaneous Core Functions
 *  -------------------------------------------------------------------------------------------------------------
 */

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

void Error_Handler(void) {
    // Just hang here for now
    while(1) {
        // optionally blink an LED for debug
        GPIOC->ODR ^= GPIO_ODR_8;
        for (volatile int i = 0; i < 100000; i++); // crude delay
    }
}

void LED_init(void) {
    // Initialize PC8 and PC9 for LED's
    RCC->AHBENR |= RCC_AHBENR_GPIOCEN;                                          // Enable peripheral clock to GPIOC
    GPIOC->MODER |= GPIO_MODER_MODER8_0 | GPIO_MODER_MODER9_0;                  // Set PC8 & PC9 to outputs
    GPIOC->OTYPER &= ~(GPIO_OTYPER_OT_8 | GPIO_OTYPER_OT_9);                    // Set to push-pull output type
    GPIOC->OSPEEDR &= ~((GPIO_OSPEEDR_OSPEEDR8_0 | GPIO_OSPEEDR_OSPEEDR8_1) |
                        (GPIO_OSPEEDR_OSPEEDR9_0 | GPIO_OSPEEDR_OSPEEDR9_1));   // Set to low speed
    GPIOC->PUPDR &= ~((GPIO_PUPDR_PUPDR8_0 | GPIO_PUPDR_PUPDR8_1) |
                      (GPIO_PUPDR_PUPDR9_0 | GPIO_PUPDR_PUPDR9_1));             // Set to no pull-up/down
    GPIOC->ODR &= ~(GPIO_ODR_8 | GPIO_ODR_9);                                   // Shut off LED's
}

void  button_init(void) {
    // Initialize PA0 for button input
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN;                                          // Enable peripheral clock to GPIOA
    GPIOA->MODER &= ~(GPIO_MODER_MODER0_0 | GPIO_MODER_MODER0_1);               // Set PA0 to input
    GPIOA->OSPEEDR &= ~(GPIO_OSPEEDR_OSPEEDR0_0 | GPIO_OSPEEDR_OSPEEDR0_1);     // Set to low speed
    GPIOA->PUPDR |= GPIO_PUPDR_PUPDR0_1;                                        // Set to pull-down
}

/* Called by SysTick Interrupt
 * Performs button debouncing, changes wave type on button rising edge
 * Updates frequency output from ADC value
 */
void Lab7_Systick_Callback(void) {
    // Remember that this function is called by the SysTick interrupt
    // You can't call any functions in here that use delay
    debouncer = (debouncer << 1);
    if(GPIOA->IDR & (1 << 0)) {
        debouncer |= 0x1;
    }

    if(debouncer == 0x7FFFFFFF) {
        // Begin critical section
        __disable_irq();
        switch(target_rpm) {
            case 150:
                target_rpm = 200;
                break;
            case 90:
                target_rpm = 150;
                break;
            case 0:
                target_rpm = 90;
                break;
            default:
                target_rpm = 0;
                break;
        }
        __enable_irq();
        // End critical section
    }
}

void TIM3_Encoder_Init(void) {

    RCC->AHBENR |= RCC_AHBENR_GPIOCEN;

    GPIOC->MODER &= ~((0x3 << (6*2)) | (0x3 << (7*2))); // clear mode
    GPIOC->MODER |= ((0x2 << (6*2)) | (0x2 << (7*2)));  // AF mode

    GPIOC->AFR[0] &= ~((0xF << (6*4)) | (0xF << (7*4))); // clear old AF
    GPIOC->AFR[0] |= ((0x0 << (6*4)) | (0x0 << (7*4)));  // AF0
    // 3. Enable TIM3 clock
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    // 4. Reset TIM3
    TIM3->CR1 = 0;
    TIM3->SMCR = 0;
    TIM3->CCMR1 = 0;
    TIM3->CCER = 0;

    // 5. Configure encoder mode
    TIM3->CCMR1 |= (1 << 0) | (1 << 8); // CC1S = 01, CC2S = 01 -> map TI1/TI2
    TIM3->SMCR |= (3 << 0);             // SMS = 011 -> Encoder mode 3 (counts on both TI edges)

    // 6. Optional: filter / polarity
    TIM3->CCER &= ~((1 << 1) | (1 << 5)); // active on rising edge only

    // 7. Set counter range and midpoint
    TIM3->ARR = 0xFFFF;
    TIM3->CNT = 0x7FFF; // start in middle for negative movement

    // 8. Enable counter
    TIM3->CR1 |= TIM_CR1_CEN;
}

/* -------------------------------------------------------------------------------------------------------------
 * Main Program Code
 *
 * Starts initialization of peripherals
 * Blinks green LED (PC9) in loop as heartbeat
 * -------------------------------------------------------------------------------------------------------------
 */
volatile uint32_t encoder_count = 0;

// rename to main:
int main(void) {
// int lab7_main(void) {
    HAL_Init();              // must call first
    SystemClock_Config();    // must call before peripherals

RCC->AHBENR |= RCC_AHBENR_GPIOBEN; // GPIOB for encoder
//RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; // TIM3 encoder
//RCC->APB1ENR |= RCC_APB1ENR_TIM6EN; // TIM6 ISR
RCC->AHBENR |= RCC_AHBENR_GPIOAEN; // PA4/PA5/PA6

TIM3_Encoder_Init();
    debouncer = 0;                          // Initialize global variables
    HAL_Init();                             // Initialize HAL internals
    LED_init();                             // Initialize LED's
    button_init();                          // Initialize button

    motor_init();                           // Initialize motor code

    
    // Setup SysTick to 1 ms interrupts
    SysTick_Config(SystemCoreClock / 1000);

    while (1) {
      GPIOC->ODR ^= GPIO_ODR_9;           // Toggle green LED (heartbeat)
        // encoder_count = TIM2->CNT; 
        encoder_count = TIM3->CNT; // should be TIM3
        HAL_Delay(128);                      // Delay 1/8 second
    }
}

// ----------------------------------------------------------------------------
