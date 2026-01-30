#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>

void My_HAL_GPIO_Init(GPIO_TypeDef  *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    // Clear MODER bits for pins 8 and 9
    GPIOx->MODER &= ~((0x3 << (8 * 2)) | (0x3 << (9 * 2)));

    // Set MODER to General Purpose Output (01)
    GPIOx->MODER |=  ((0x1 << (8 * 2)) | (0x1 << (9 * 2)));

    // Clear OTYPER bits for pins 8 and 9 (push-pull = 0)
    GPIOx->OTYPER &= ~((0x1 << 8) | (0x1 << 9));

    // Clear OSPEEDR bits for pins 8 and 9 (low speed = 00)
    GPIOx->OSPEEDR &= ~((0x3 << (8 * 2)) | (0x3 << (9 * 2)));

    // Clear PUPDR bits for pins 8 and 9 (no pull-up, no pull-down)
    GPIOx->PUPDR &= ~((0x3 << (8 * 2)) | (0x3 << (9 * 2)));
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


void My_HAL_GPIO_WritePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState)
{
    if(PinState == GPIO_PIN_SET)
    {
        // Set the pin high
        // Option 1: using BSRR
        GPIOx->BSRR = GPIO_Pin;  

        // Option 2: using ODR
        // GPIOx->ODR |= GPIO_Pin;
    }
    else
    {
        // Set the pin low
        // Option 1: using BSRR (upper 16 bits)
        GPIOx->BSRR = (uint32_t)GPIO_Pin << 16;

        // Option 2: using ODR
        // GPIOx->ODR &= ~GPIO_Pin;
    }
}


void My_HAL_GPIO_TogglePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    // Option 1: using ODR (read-modify-write)
    GPIOx->ODR ^= GPIO_Pin;

    // Option 2: using BSRR (atomic toggle)
    // This is a bit trickier with BSRR directly, because it can only set or reset pins.
    // You could read ODR then write BSRR:
    /*
    uint32_t current = GPIOx->ODR & GPIO_Pin;
    if(current)
        GPIOx->BSRR = (uint32_t)GPIO_Pin << 16; // reset
    else
        GPIOx->BSRR = GPIO_Pin;                  // set
    */
}

