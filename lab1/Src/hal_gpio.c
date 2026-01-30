#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>

/*
void My_HAL_GPIO_Init(GPIO_TypeDef  *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    // Clear MODER bits for pins 8 and 9 (2 bits per pin)
    GPIOx->MODER &= ~((0x3 << (8 * 2)) | (0x3 << (9 * 2)));

    // Set MODER to General Purpose Output (01)
    GPIOx->MODER |=  ((0x1 << (8 * 2)) | (0x1 << (9 * 2)));

    // Clear OTYPER bits for pins 8 and 9
    GPIOx->OTYPER &= ~((0x1 << 8) | (0x1 << 9));
    // Push-pull = 0, so nothing to set

    // Clear OSPEEDR bits for pins 8 and 9
    GPIOx->OSPEEDR &= ~((0x3 << (8 * 2)) | (0x3 << (9 * 2)));
    // Low speed = 00, so again nothing to set

}
*/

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

/*
void My_HAL_GPIO_WritePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState)
{
}
*/

/*
void My_HAL_GPIO_TogglePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
}
*/
