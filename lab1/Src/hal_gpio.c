#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>

/**
 * @brief  Initialize one or more GPIO pins based on the configuration struct.
 *         Configures pin mode (input, output, alternate function, analog),
 *         output type (push-pull or open-drain), speed, and internal pull-up/pull-down resistors.
 *         Can be used for LEDs, buttons, or other peripherals.
 * @param  GPIOx: Pointer to the GPIO port to configure (e.g., GPIOA, GPIOB, GPIOC)
 * @param  GPIO_Init: Pointer to a GPIO_InitTypeDef structure that specifies:
 *                    - Pin(s) to configure (bitmask)
 *                    - Mode (input/output/alternate/analog)
 *                    - Speed (low/medium/high/very high)
 *                    - Pull-up/Pull-down setting
 */
void My_HAL_GPIO_Init(GPIO_TypeDef  *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    for (int pin = 0; pin < 16; pin++)
    {
        /* NOTE: do note want to clear all the bits. only the bits int he pins that are being used */

        if (GPIO_Init->Pin & (1 << pin))  // check if this pin is included
        {
            GPIOx->MODER &= ~(0x3 << (pin*2));          // clear --> only that pin
            // Configure MODER --> (GPIO_Init->Mode & 0x3) ensures only lower two bits are used
            GPIOx->MODER |= ((GPIO_Init->Mode & 0x3) << (pin*2));  // set mode

            // Configure OSPEEDR
            GPIOx->OSPEEDR &= ~(0x3 << (pin*2));         // clear --> only that pin
            GPIOx->OSPEEDR |= ((GPIO_Init->Speed & 0x3) << (pin*2));

            // Configure PUPDR
            GPIOx->PUPDR &= ~(0x3 << (pin*2));           // clear --> only that pin
            GPIOx->PUPDR |= ((GPIO_Init->Pull & 0x3) << (pin*2));

            // Configure OTYPER (only relevant for outputs)
            if ((GPIO_Init->Mode == GPIO_MODE_OUTPUT_PP) || (GPIO_Init->Mode == GPIO_MODE_OUTPUT_OD))
            {
                if (GPIO_Init->Mode == GPIO_MODE_OUTPUT_OD)
                    GPIOx->OTYPER |= (1 << pin);  // open-drain
                else
                    GPIOx->OTYPER &= ~(1 << pin); // push-pull
            }
        }
    }
    
}

/*
void My_HAL_GPIO_DeInit(GPIO_TypeDef  *GPIOx, uint32_t GPIO_Pin)
{
}
*/


/**
 * @brief  Reads the current logic level of the specified GPIO pin.
 *         Uses the IDR register to get the physical state of the pin.
 * @param  GPIOx: Pointer to GPIO port (e.g., GPIOA, GPIOB)
 * @param  GPIO_Pin: Bitmask of the pin to read (e.g., GPIO_PIN_0)
 * @retval GPIO_PIN_SET if the pin is high, GPIO_PIN_RESET if low
 */
GPIO_PinState My_HAL_GPIO_ReadPin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    // Check it the IDR bit is (high) = input is high (set), (low) = input is low (reset)
    if(GPIOx->IDR & GPIO_Pin)
        return GPIO_PIN_SET;   // pin is high --> send set
    else
        return GPIO_PIN_RESET; // pin is low --> send reset
}



/**
 * @brief  Set or reset the specified GPIO pin(s).
 * @param  GPIOx: Pointer to GPIO port (e.g., GPIOA, GPIOB, GPIOC)
 * @param  GPIO_Pin: Bitmask of pin(s) to modify (e.g., GPIO_PIN_8 | GPIO_PIN_9)
 * @param  PinState: Desired state (GPIO_PIN_SET or GPIO_PIN_RESET)
 */
void My_HAL_GPIO_WritePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState)
{
    if (PinState == GPIO_PIN_SET)
    {
        // Set only the specified pin(s) high
        GPIOx->BSRR = GPIO_Pin;  // lower 16 bits set
    }
    else
    {
        // Set only the specified pin(s) low
        GPIOx->BSRR = ((uint32_t)GPIO_Pin << 16); // upper 16 bits reset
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
    // Atomic toggle without touching other pins
    uint32_t current = GPIOx->ODR & GPIO_Pin;         // get current state of selected pins
    GPIOx->BSRR = ((current & GPIO_Pin) << 16)        // reset pins that are currently high
                  | ((~current) & GPIO_Pin);         // set pins that are currently low
}


