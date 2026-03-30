#include "main.h"
#include "stm32f0xx_hal.h"

// from lab 1:
#include "assert.h"
#include "../../lab1/Inc/hal_gpio.h"

/* Set up Methods: */
void My_RCC_CLK_Enable(void); // my own clock set up
void stm32_I2C_init(void);
void L3GD20_I2C_init(void);

/* IMPORTAN: Reset Buss */
void I2C_Bus_Reset(void);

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

// Set up PA0 (ENABLE), PA1 (INPUT1), PA2 (INPUT2)
    GPIO_InitTypeDef motorInit = {
        .Pin   = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2,
        .Mode  = GPIO_MODE_OUTPUT_PP,
        .Speed = GPIO_SPEED_FREQ_LOW,
        .Pull  = GPIO_NOPULL
    };
    My_HAL_GPIO_Init(GPIOA, &motorInit);

    // ENABLE high, INPUT1 high, INPUT2 low = spin one direction
    My_HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);  // ENABLE
    My_HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);  // INPUT1
    My_HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_RESET);// INPUT2

    while(1)
    {
        // hold forever
    }

  // Set PC0 and PB14 HIGH immediately after clocks
    // before ANY other initialization
    // Set up PC0 (I2C mode select)
    GPIO_InitTypeDef pc0Init = {
        .Pin = GPIO_PIN_0 | GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9,
        .Mode = GPIO_MODE_OUTPUT_PP,
        .Speed = GPIO_SPEED_FREQ_LOW,
        .Pull = GPIO_NOPULL
    };
    My_HAL_GPIO_Init(GPIOC, &pc0Init);
    // Set up PB14 (SA0 address select)
    GPIO_InitTypeDef pb14Init = {
        .Pin = GPIO_PIN_14,
        .Mode = GPIO_MODE_OUTPUT_PP,
        .Speed = GPIO_SPEED_FREQ_LOW,
        .Pull = GPIO_NOPULL
    };
    My_HAL_GPIO_Init(GPIOB, &pb14Init);
    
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

    L3GD20_I2C_init();
    // ******************************************************************************************
    //    IMPORTANT: RESET I2C2 BUSS
    // ******************************************************************************************
    I2C_Bus_Reset();


  // 5. Initialize I2C peripheral
  stm32_I2C_init();

  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);
  HAL_Delay(100);

  // ******************************************************************************************
  //   SET UP GYRO
  // ******************************************************************************************

  // --- 1. Start Condition ---
  I2C2->CR2 |= I2C_CR2_START;  

  // --- 2. Wait for TXIS (TX empty) ---
  while (!(I2C2->ISR & I2C_ISR_TXIS)) 
  {
    // Handle Wait
    My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);
  }
  My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);

  // --- 3. Request CTRL_REG1 register address 0x20 --- 
  I2C2->TXDR = 0x20;

    // ---  Wait for TXIS (TX empty) - AGAIN ---
    while (!(I2C2->ISR & I2C_ISR_TXIS)) 
    {
      // Handle Wait
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);
    }
    My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
    /*
     - Bit [0] --> X axis =  on
     - Bit [1] --> Y axis =  on
     - Bit [2] --> Z axis =  off
     - Bit [3] --> offnormal mode (out of power down) = on
     - everything else off

     send: CTRL_REG1 = 0x0B
    */
    // --- 3. Send CTRL_REG1 = CTRL_REG1 = 0x0B --- 
    I2C2->TXDR = 0x0B;

    // --- 4. Wait until transfer complete (TC) ---
    while (!(I2C2->ISR & I2C_ISR_TC))
    {
      // -- Wait --
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);
    }
    My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);

    // --- 9. Stoptransaction ---
    I2C2->CR2 |= I2C_CR2_STOP;

  // ******************************************************************************************
  //   Start reading X, Y
  // ******************************************************************************************


int16_t x_axis = 0;
int16_t y_axis = 0;

  while(1)
 { 
  // Wait for bus to be free (hardware requiers a few clock cycles)
  while (I2C2->ISR & I2C_ISR_BUSY);

  // IMPORTAN: must clear NACKF & STOPF flags manually
  I2C2->ICR |= I2C_ICR_NACKCF | I2C_ICR_STOPCF;

    // ---- Read X axis (OUT_X_L = 0xA8, auto increment) ----
    // Step 1: Write register address
    I2C2->CR2 &= ~((0xFF << 16) | (0x3FF << 0));
    I2C2->CR2 |= (1 << 16) | (0x69 << 1);
    I2C2->CR2 &= ~I2C_CR2_RD_WRN;  // write
    I2C2->CR2 |= I2C_CR2_START;

    while (!(I2C2->ISR & I2C_ISR_TXIS));
    I2C2->TXDR = 0xA8;  // OUT_X_L with MSB set for auto increment

    while (!(I2C2->ISR & I2C_ISR_TC));

    // Step 2: Read 2 bytes
    I2C2->CR2 &= ~((0xFF << 16) | (0x3FF << 0));
    I2C2->CR2 |= (2 << 16) | (0x69 << 1);
    I2C2->CR2 |= I2C_CR2_RD_WRN;  // read
    I2C2->CR2 |= I2C_CR2_START;  // repeated start

    uint8_t x_low, x_high;
    while (!(I2C2->ISR & I2C_ISR_RXNE));
    x_low = I2C2->RXDR;

    while (!(I2C2->ISR & I2C_ISR_RXNE));
    x_high = I2C2->RXDR;

    while (!(I2C2->ISR & I2C_ISR_TC));
    I2C2->CR2 |= I2C_CR2_STOP;

    // Assemble 16 bit value
    x_axis = (int16_t)((x_high << 8) | x_low);

    // Wait for bus to be free before Y
    while (I2C2->ISR & I2C_ISR_BUSY);

    // ---- Read Y axis (OUT_Y_L = 0xAA, auto increment) ----
    I2C2->CR2 &= ~((0xFF << 16) | (0x3FF << 0));
    I2C2->CR2 |= (1 << 16) | (0x69 << 1);
    I2C2->CR2 &= ~I2C_CR2_RD_WRN;  // write
    I2C2->CR2 |= I2C_CR2_START;

    while (!(I2C2->ISR & I2C_ISR_TXIS));
    I2C2->TXDR = 0xAA;  // OUT_Y_L with MSB set for auto increment

    while (!(I2C2->ISR & I2C_ISR_TC));

    I2C2->CR2 &= ~((0xFF << 16) | (0x3FF << 0));
    I2C2->CR2 |= (2 << 16) | (0x69 << 1);
    I2C2->CR2 |= I2C_CR2_RD_WRN;  // read
    I2C2->CR2 |= I2C_CR2_START;

    uint8_t y_low, y_high;
    while (!(I2C2->ISR & I2C_ISR_RXNE));
    y_low = I2C2->RXDR;

    while (!(I2C2->ISR & I2C_ISR_RXNE));
    y_high = I2C2->RXDR;

    while (!(I2C2->ISR & I2C_ISR_TC));
    I2C2->CR2 |= I2C_CR2_STOP;

    // Assemble 16 bit value
    y_axis = (int16_t)((y_high << 8) | y_low);

    // ---- Update LEDs ----
    // threshold to avoid noise triggering LEDs
    int16_t threshold = 700;

    if (x_axis > threshold){
    My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);
    My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET);
  } else if (x_axis < -threshold) {
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET);
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);
  } else {
      // within threshold - turn both off
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);
  }

  if (y_axis > threshold){
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);
  } else if (y_axis < -threshold){
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET);
  } else {
      // within threshold - turn both off
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
      My_HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);
  }

  }

}


 // IMPORTAN:   Call this after L3GD20_I2C_init() and before stm32_I2C_init()
 // clears any undefiend states:
void I2C_Bus_Reset(void)
{
    // Temporarily set PB13 (SCL) and PB11 (SDA) to GPIO output mode
    GPIOB->MODER &= ~((3 << (13*2)) | (3 << (11*2)));
    GPIOB->MODER |=  (1 << (13*2)) | (1 << (11*2));

    // Toggle SCL 9 times to unstick any stuck slave
    for (int i = 0; i < 9; i++)
    {
        GPIOB->ODR &= ~(1 << 13);  // SCL LOW
        HAL_Delay(1);
        GPIOB->ODR |=  (1 << 13);  // SCL HIGH
        HAL_Delay(1);
    }

    // Manual STOP condition: SDA low then high while SCL high
    GPIOB->ODR &= ~(1 << 11);  // SDA LOW
    HAL_Delay(1);
    GPIOB->ODR |=  (1 << 11);  // SDA HIGH
    HAL_Delay(1);

    // Restore PB13 and PB11 back to Alternate Function mode for I2C
    GPIOB->MODER &= ~((3 << (13*2)) | (3 << (11*2)));
    GPIOB->MODER |=  (2 << (13*2)) | (2 << (11*2));

    // Give gyro time to recover
    HAL_Delay(50);
}

void L3GD20_I2C_init(void)
{
  // 1. Set PB11/ PB10: Open-Drain
    GPIOB->OTYPER |= (1 << 11) | (1 << 13);

  // 2. Set PB11/ PB10: NO pull-up, external ones handle it
    GPIOB->PUPDR &= ~((3 << (2*11)) | (3 << (2*13))); // clear
  
  /* 3. Set PB11/ PB13: to Altername function mode --> 2 (2'b10)*/
    GPIOB->MODER &= ~((3 << (11*2)) | (3 << (2*13)));  // clear bits
    GPIOB->MODER |=  (2 << (2*11)); // pin 11
    GPIOB->MODER |=  (2 << (2*13)); // pin 13
    // NOTE AFR[1] = pins 8-15, PB11 → (11 - 8) * 4 = 12, PB10 → (13 - 8) * 4 = 20
    GPIOB->AFR[1] &= ~((0xF << 12) | (0xF << 20)); // clear  bits AF5 (leave others that might be set)
    
    // Set PB11: to alternate function mode (I2C2_SDA) --> AF1, open-drain output
    GPIOB->AFR[1] |=  (1 << 12);
    // Set PB10 to alternate function mode (I2C2_SCL) --> AF1, open-drain output type
    GPIOB->AFR[1] |=  (5 << 20); 

  // Force PB15 to input mode, no pull up/down - do NOT drive this pin
    GPIOB->MODER &= ~(3 << (15*2));  // input mode (00)
    GPIOB->PUPDR &= ~(3 << (15*2));  // no pull up or down
    GPIOB->OTYPER &= ~(1 << 15);     // clear output type

}

void stm32_I2C_init(void)
{

  /* 2. Disable peripheral before configuration */
    I2C2->CR1 &= ~I2C_CR1_PE;

  /* CR1 set up: */
    /*Enable analog filter (default = enabled) Disable digital filter (set to 0) */
    I2C2->CR1 &= ~I2C_CR1_ANFOFF;     // analog filter ON
    I2C2->CR1 &= ~I2C_CR1_DNF;        // digital filter OFF

    // SBC is for slave mode only. You are the master. 
    // I2C2->CR1 |= (1 << 10);



  /* CR2 Set up */

    /* Clear the NBYTES and SADD bit fields */
    I2C2->CR2 &= ~((0xFF << 16) | (0x3FF << 0)); // NBYTES is 8 bits not 7

  /* Set the NBYTES and SADD bit fields */
    I2C2->CR2 |= (2 << 16) | (0x69 << 1);

    /* set the RD_WRN bit to indicate a write operation. */
    I2C2->CR2 &= ~I2C_CR2_RD_WRN;   // Write direction (0)

    /* Auto End */
     I2C2->CR2 &= ~I2C_CR2_AUTOEND;  // (0)manual STOP
    // I2C2->CR2 |= I2C_CR2_AUTOEND;   //    (1)automatic STOP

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