#include "main.h"
#include "stm32f0xx_hal.h"

// from lab 1:
#include "assert.h"
#include "../../lab1/Inc/hal_gpio.h"

/* Set up Methods: */
void My_RCC_CLK_Enable(void); // my own clock set up
void stm32_I2C_init(void);
void L3GD20_I2C_init(void);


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

  /* start clock */
  My_RCC_CLK_Enable();

  /* inilize the L3GD20_I2C_init */
  L3GD20_I2C_init();

  /* iniliaze the stm32 IC2 */
  stm32_I2C_init();

  //*********************************************************************
  // Communication:
  uint8_t WHO_AM_I = 0;

  I2C2->CR2 |= I2C_CR2_START;            // start transaction --> aautomaticall sends slave address

  // --- 2. Wait for TXIS (TX empty) ---
  while (!(I2C2->ISR & I2C_ISR_TXIS)) 
  {
    // Handle Error here
  }

  // --- 3. Send WHO_AM_I register address (0xF) --- 
  I2C2->TXDR = 0x0F;

  // --- 4. Wait until transfer complete (TC) ---
  while (!(I2C2->ISR & I2C_ISR_TC))
  {
    // heandle wait
  }

  // --- 5. Set up CR2 for reading --- only need to change the read direction
    I2C2->CR2 &= ~(I2C_CR2_SADD | I2C_CR2_NBYTES | I2C_CR2_RD_WRN); // clear for new transaction
    /* Set the NBYTES and SADD bit fields */
    I2C2->CR2 |= (1 << 16) | (0x69 << 1); // reload slave address SADD and set NBYTES = 1
    I2C2->CR2 |= I2C_CR2_RD_WRN;  // read direction


  I2C2->CR2 |= I2C_CR2_START;   // repeated start

    // --- 6. Wait until RXNE (data ready) or NACKF (no ack) ---
    while (!(I2C2->ISR & (I2C_ISR_RXNE | I2C_ISR_NACKF)));

    // --- 7. Read the data ---
    if (I2C2->ISR & I2C_ISR_RXNE)
        WHO_AM_I = I2C2->RXDR;

    // --- 8. Wait until transfer complete ---
    while (!(I2C2->ISR & I2C_ISR_TC));

    // --- 9. Stop the transaction ---
    I2C2->CR2 |= I2C_CR2_STOP;


  // while (1)
  //{
 
  //}
  // return -1;
}


void L3GD20_I2C_init(void)
{
  // 1. Set PB11/ PB13: Open-Drain
    GPIOB->OTYPER |= (1 << 11) | (1 << 13);

  // 2. Set PB11/ PB13: pull-up
    GPIOB->PUPDR &= ~((3 << (22)) | (3 << (26))); // clear
    GPIOB->PUPDR |=  (1 << (22)) | (1 << (26));   // 01 = pull-up
  
  /* 3. Set PB11/ PB13: to Altername function mode --> 2 (2'b10)*/
    GPIOB->MODER &= ~((3 << (11*2)) | (3 << (13*2)));  // clear bits
    GPIOB->MODER |=  (2 << (22)); // pin 11
    GPIOB->MODER |=  (2 << (26)); // pin 13
    // NOTE AFR[1] = pins 8-15, PB11 → (11 - 8) * 4 = 12, PB13 → (13 - 8) * 4 = 20
    GPIOB->AFR[1] &= ~((0xF << 12) | (0xF << 20)); // clear  bits AF5 (leave others that might be set)
    
    // Set PB11: to alternate function mode (I2C2_SDA) --> AF5, open-drain output
    GPIOB->AFR[1] |=  (5 << 12);
    // Set PB13 to alternate function mode (I2C2_SCL) --> AF5, open-drain output type
    GPIOB->AFR[1] |=  (5 << 20); 

  /* Set up PB14 */
    GPIOB->MODER &= ~(3 << (28)); // Set PB14 to general purpose output
    GPIOB->MODER |=  (1 << (28)); // 01 = output
    GPIOB->OTYPER &= ~(1 << 14); // Push-pull

  /* Set up GPIOC PinC0 */
    GPIOC->MODER &= ~(3 << (0));  // Set PC0 to general purpose output
    GPIOC->MODER |=  (1 << (0));  // 01 = output
    GPIOC->OTYPER &= ~(1 << 0);   // Push-pull
    GPIOC->PUPDR &= ~(3 << (0));  // No pull-up/down

  /* 5.2 Setting the GPIO Modes

    - PC0 → mode select (SPI vs I2C)
      0: SPI mode
      1: I2C mode
    - PB14 → I2C address select sets SA0: (This sets the LSB of the I2C address.)
      SA0 = 0 → 0x68
      SA0 = 1 → 0x69
  */
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET);  // turn pin on --> Mode = I2C
  My_HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);  // turn pin on --> SA0 = 1

}

void stm32_I2C_init(void)
{

  /* 2. Disable peripheral before configuration */
    I2C2->CR1 &= ~I2C_CR1_PE;

  /* CR1 set up: */
    /*Enable analog filter (default = enabled) Disable digital filter (set to 0) */
    I2C2->CR1 &= ~I2C_CR1_ANFOFF;     // analog filter ON
    I2C2->CR1 &= ~I2C_CR1_DNF;        // digital filter OFF

    // set AKS
    I2C2->CR1 |= (1 << 10);



  /* CR2 Set up */

    /* ACK Enable */
    // I2C2->CR2 |= I2C_CR2_NACK;
    /* Clear the NBYTES and SADD bit fields */
    // I2C2->CR2 &= ~((0xFF << 16) | (0x3FF << 0));
    I2C2->CR2 &= ~((0xFF << 16) | (0x3FF << 0)); // NBYTES is 8 bits not 7

    /* Set the NBYTES and SADD bit fields */
    I2C2->CR2 |= (1 << 16) | (0x69 << 1);

    /* et the RD_WRN bit to indicate a write operation. */
    I2C2->CR2 &= ~I2C_CR2_RD_WRN;   // Write direction (0)

    /* Auto End */
    // I2C2->CR2 &= ~I2C_CR2_AUTOEND;  // (0)manual STOP
    I2C2->CR2 |= I2C_CR2_AUTOEND;   //    (1)automatic STOP

    // NOTE when you want to send start signal --> I2C2->CR2 |= I2C_CR2_START;  // begin transaction
    // NOTE when you want to stop a signal --> I2C2->CR2 |= I2C_CR2_STOP;  // end transaction onlt if = ~I2C_CR2_AUTOEND
    /* Start: */


  /*Configure timing register
    PRESC  = 1
    SCLL   = 13
    SCLH   = 0xF
    SDADEL = 0x2
    SCLDEL = 0x4
    -----------------
  */
I2C2->TIMINGR =  ((uint32_t)(1 & 0xF) << 28)  // PRESC
               | ((uint32_t)(4 & 0xF) << 20)  // SCLDEL
               | ((uint32_t)(2 & 0xF) << 16)  // SDADEL
               | ((uint32_t)(0xF & 0xFF) << 8) // SCLH
               | ((uint32_t)(13 & 0xFF));     // SCLL

  /* 7. Enable peripheral */
  I2C2->CR1 |= I2C_CR1_PE;
}

/**
 * My Own Clock set up helper method
 */
void My_RCC_CLK_Enable(void)
{
  //Enable GPIOC clock
  RCC->AHBENR |= RCC_AHBENR_GPIOCEN;
  //Enable GPIOB clock
  RCC->AHBENR |= RCC_AHBENR_GPIOBEN;
  
  // Enable clock for push button on GPIOA --> B1 connected to A
  RCC->AHBENR |= RCC_AHBENR_GPIOAEN;

  /* Enable I2C2 peripheral clock */
  //RCC->AHBENR |= RCC_APB1ENR1_I2C2EN;  // enable I2C2 clock
  // RCC->AHBENR |= RCC_APB1ENR_I2C2EN;  // Enable I2C2 clock
  RCC->APB1ENR |= (1 << 22);  // enable I2C2 clock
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
