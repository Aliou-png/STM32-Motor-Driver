#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>

void My_HAL_GPIO_Init(GPIO_TypeDef  *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    // Clear MODER bits for pins 8 and 9
    // MODER[17:16] = pin 8,      MODER[18:19] = pin 9
    GPIOx->MODER = 0; /* Safe to clear all pins */

    /* PIN 8 & 9*/
    // Set MODER to General Purpose Output (01) = 2 (decimal) 
    //GPIOx->MODER |= (0x1 << (16)); /* Set MODER[17:16] = pin 8 --> (shift 0x1 (2) by 16) */
   // GPIOx->MODER |= (0x1 << (18)); /* Set MODER[19:18] = pin 9 --> (shift 0x1 (2) by 18) */


    /* PIN 6 & 7*/
    // Set MODER to General Purpose Output (01) = 2 (decimal) 
    GPIOx->MODER |= (0x1 << (12)); /* Set MODER[17:16] = pin 6 --> (shift 0x1 (2) by 16) */
    GPIOx->MODER |= (0x1 << (14)); /* Set MODER[19:18] = pin 7--> (shift 0x1 (2) by 18) */

    // Clear OTYPER bits for pins 8 and 9 (push-pull = 0)
    GPIOx->OTYPER = 0; // safe to clear all

    // Clear OSPEEDR bits for pins 8 and 9 (low speed = 00)
    GPIOx->OSPEEDR = 0; // safe to clear all

    // Clear PUPDR bits for pins 8 and 9 (no pull-up, no pull-down)
    GPIOx->PUPDR = 0; // safe to clear all
}

/*
void My_HAL_GPIO_DeInit(GPIO_TypeDef  *GPIOx, uint32_t GPIO_Pin)
{
}
*/

/*
GPIO_PinState My_HAL_GPIO_ReadPin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    return -1;
}
*/


/**
 * @brief  Set or reset the specified GPIO pin(s).
 * @param  GPIOx: Pointer to GPIO port (e.g., GPIOA, GPIOB, GPIOC)
 * @param  GPIO_Pin: Bitmask of pin(s) to modify (e.g., GPIO_PIN_8 | GPIO_PIN_9)
 * @param  PinState: Desired state (GPIO_PIN_SET or GPIO_PIN_RESET)
 */
void My_HAL_GPIO_WritePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState)
{
    
    // write: BR = high, BS = low
    if(PinState == GPIO_PIN_SET)
    {
        // Set the pin high --> clear all pins and then apply mask
        GPIOx->BSRR = 0;
        GPIOx->BSRR = GPIO_Pin;  
    }
    else // Reset: BR = low, Bs = high
    {
        // clear pins --> shift mask to BS bits [31:16]
        GPIOx->BSRR = 0;
        GPIOx->BSRR = (uint32_t)GPIO_Pin << 16;
    }
}


/**
 * @brief  Toggle the output state of the specified GPIO pin(s).
 *         Flips pins from high to low or low to high.
 *         Typically called inside an infinite loop to continuously toggle LEDs or signals.
 * @param  GPIOx: Pointer to GPIO port (e.g., GPIOA, GPIOB, GPIOC)
 * @param  GPIO_Pin: Bitmask of pin(s) to toggle (e.g., GPIO_PIN_8 | GPIO_PIN_9)
 * @retval None
 */
void My_HAL_GPIO_TogglePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    // simply invert all the bits
    GPIOx->ODR ^= GPIO_Pin;
}

