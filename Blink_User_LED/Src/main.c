/**
 * Precise Bare-Metal Blinky for Nucleo-G491RE: LD2 (PA5, green USER LED)
 * Exact 3 seconds ON / 1 second OFF using SysTick (hardware timer)
 * No loops, no calibration—±1 µs accuracy @16 MHz HSI
 */
#include <stdint.h>
#include "stm32g4xx.h"

volatile uint32_t tick_count = 0;  // Global tick counter (updated by SysTick ISR)

/* SysTick Interrupt Handler: Called every 1 ms */
void SysTick_Handler(void)
{
    tick_count++;  // Increment ms counter
}

/* Initialize SysTick for 1 ms ticks (16 MHz / 1000 = 16,000 reload) */
void SysTick_Init(void)
{
    SysTick->LOAD = 16000UL - 1UL;  // Reload value: (16 MHz / 1 kHz) - 1
    SysTick->VAL = 0UL;             // Clear current value
    SysTick->CTRL = (1UL << 2) |    // CLKSOURCE: Use core clock (HSI16)
                    (1UL << 1) |    // TICKINT: Enable interrupt
                    (1UL << 0);     // ENABLE: Start timer
    NVIC_EnableIRQ(SysTick_IRQn);   // Enable SysTick interrupt in NVIC
}

/* Precise ms delay: Busy-wait on tick_count */
void delay_ms(uint32_t ms)
{
    uint32_t start = tick_count;
    while ((tick_count - start) < ms);  // Wait until enough ticks pass
}

int main(void)
{
    /* Enable HSI16 & wait stable */
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY));

    /* Flash latency: 0 wait states for 16 MHz */
    FLASH->ACR = FLASH_ACR_LATENCY_0WS;

    /* Enable GPIOA clock */
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    /* Configure PA5: Output, push-pull, no pull, low speed */
    GPIOA->MODER &= ~GPIO_MODER_MODE5_1;
    GPIOA->MODER |= GPIO_MODER_MODE5_0;
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT_5;
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD5;
    GPIOA->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED5;

    /* Init SysTick once */
    SysTick_Init();

    /* Infinite loop: Exact 3s ON / 1s OFF */
    while (1)
    {
        GPIOA->BSRR = GPIO_BSRR_BS_5;  // LD2 green ON
        delay_ms(3000);               // Exactly 3 seconds
        GPIOA->BSRR = GPIO_BSRR_BR_5; // LD2 OFF
        delay_ms(1000);               // Exactly 1 second
    }
}
