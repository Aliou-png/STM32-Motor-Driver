#include "main.h"
#include "stm32f0xx_hal.h"
#include "stm32f0xx_it.h"

// from lab1
#include "../../lab1/Inc/hal_gpio.h"

/******************************************************************************/
/*           Cortex-M0 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
   while (1)
  {
  }
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  while (1)
  {
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
}

/**
  * @brief System tick timer interrupt handler - called every 1ms by hardware
  * 
  * This function is automatically invoked by the SysTick hardware timer every
  * millisecond (1000 Hz). It maintains the HAL library's time base and toggles
  * the blue LED (PC7) every 200ms.
  * 
  * @note The SysTick timer counts down from a configured value and triggers
  *       this interrupt when it reaches zero, then automatically reloads.
  * 
  * @note HAL_IncTick() must be called to maintain HAL timing functions like
  *       HAL_Delay(). Do not remove this call.
  * 
  * @warning Never use delay functions inside interrupt handlers as they will
  *          cause deadlock with the SysTick interrupt itself.
  * 
  * @param None
  * @retval None
  */
void SysTick_Handler(void)
{
  HAL_IncTick();

    static uint32_t count = 0;  // Static variable persists between calls
  
  HAL_IncTick();  // Keep the original HAL code!
  
  count++;
  if (count >= 200) {  // 200 milliseconds have passed
    My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_7);
    count = 0;  // Reset counter
  }
}

/******************************************************************************/
/* STM32F0xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f0xx.s).                    */
/******************************************************************************/


void EXTI0_1_IRQHandler()
{

  // Toggle green and orange LEDs Before Delay
  My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_8);
  My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_9);
  
  // Delay loop
  for(volatile uint32_t i = 0; i < 1500000; i++) {
    // Do nothing, just count
 }

  // Toggle green and orange LEDs After Delay
  My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_8);
 My_HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_9);

  // Clear the pending flag for EXTI line 0
  EXTI->PR |= EXTI_PR_PR0;

}
