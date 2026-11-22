#include "stm32f4xx.h"
#include "user_button.h"

#define USER_BUTTON_PIN (1U << 0)

static volatile uint32_t pressed;

void user_button_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)RCC->APB2ENR;

    // STM32F411 Discovery user button B1 is PA0, active high.
    GPIOA->MODER &= ~(3U << 0);
    GPIOA->PUPDR &= ~(3U << 0);
    SYSCFG->EXTICR[0] &= ~(0xFU << 0);
    EXTI->IMR |= USER_BUTTON_PIN;
    EXTI->RTSR |= USER_BUTTON_PIN;
    EXTI->FTSR &= ~USER_BUTTON_PIN;
    EXTI->PR = USER_BUTTON_PIN;

    NVIC_SetPriority(EXTI0_IRQn, 5U);
    NVIC_EnableIRQ(EXTI0_IRQn);
}

uint32_t user_button_pressed(void)
{
    uint32_t event = pressed;
    pressed = 0U;
    return event;
}

void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & USER_BUTTON_PIN)
    {
        EXTI->PR = USER_BUTTON_PIN;
        pressed = 1U;
    }
}
